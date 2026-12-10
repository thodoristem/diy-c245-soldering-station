#include <Iron/Iron.h>
#include <Wire.h>
#include <at24c256.h>
#include <curveFitting.h>

Iron::Iron(
    uint8_t heaterOutputPin,
    uint8_t heaterTempPin,
    uint8_t beeperPin,
    bool invertedOutput)
{
    this->heaterOutputPin = heaterOutputPin;
    this->heaterTempPin = heaterTempPin;
    this->beeperPin = beeperPin;
    this->invertedOutput = invertedOutput;

    analogReadResolution(ADC_BITS);

    analogWriteFrequency(PWM_FREQ);
    analogWriteResolution(PWM_BITS);

    pinMode(this->heaterTempPin, PinMode::INPUT);
    pinMode(this->heaterOutputPin, PinMode::OUTPUT);
    pinMode(this->beeperPin, PinMode::OUTPUT);

    this->pid = new QuickPID(&this->heaterTemp, &this->heaterOutput, &this->targetTemp);
}

float Iron::readVoltage(uint8_t pin, int samples, int settleTimeUs, float vRef)
{
    delayMicroseconds(settleTimeUs);

    int total = 0;

    for (int i = 0; i < samples; i++)
    {
        delayMicroseconds(5);
        total += analogRead(pin);
    }

    return (float)(total / samples) * vRef / ADC_MAX;
}

void Iron::runPID()
{
    if (this->isStatus(Status::STATUS_FAULT) || this->isStatus(Status::STATUS_OFF) || this->getHeaterTemp() > this->getTargetTemp() + 1)
    {
        this->pid->Reset();
        this->heaterOutput = 0;
        this->heaterOutputOff();
        return;
    }

    if (this->pid->Compute())
    {
        this->heaterOutputUpdate();
    }
}

void Iron::heaterCheck()
{
    if (this->getHeaterTemp() > this->maxTemp + 100)
    {
        this->setStatus(Status::STATUS_FAULT);
        this->playTone(SoundEvent::SOUND_ERROR);
        return;
    }

    if (this->getHeaterOutput() < this->maxOutput * 0.25f)
    {
        this->heaterCheckActive = false;
        return;
    }

    if (!this->heaterCheckActive)
    {
        this->heaterCheckActive = true;
        this->heaterCheckStart = millis();
        this->heaterCheckTemp = this->getHeaterTemp();
        return;
    }

    if (millis() - this->heaterCheckStart >= HEATER_CHECK_INTERVAL_MS)
    {
        float tempDiff = this->getHeaterTemp() - this->heaterCheckTemp;

        if (tempDiff < HEATER_CHECK_MIN_TEMP_RIZE)
        {
            this->setStatus(Status::STATUS_FAULT);
            this->playTone(SoundEvent::SOUND_ERROR);
        }

        this->heaterCheckStart = millis();
        this->heaterCheckTemp = this->getHeaterTemp();
    }
}

void Iron::offTimerCheck()
{
    if (millis() >= this->offTimerMs && this->offTimerActive)
    {
        this->off();
        this->offTimerActive = false;
    }
}

bool Iron::calculateCoeffs()
{
    double mv[CAL_NPOINTS];
    double t[CAL_NPOINTS];

    for (int i = 0; i < CAL_NPOINTS; i++)
    {
        mv[i] = this->selectedTip.calPoints[i].mV;
        t[i] = this->selectedTip.calPoints[i].tempC;
    }

    if (fitCurve(CAL_ORDER, CAL_NPOINTS, mv, t, CAL_NCOEFFS, this->coeffs) != 0)
    {
        return false;
    }

    for (int i = 0; i < CAL_NCOEFFS; i++)
    {
        if (!isfinite(this->coeffs[i]))
        {
            return false;
        }
    }

    return true;
}

void Iron::init()
{
    this->init(true);
}

void Iron::init(bool loadSavedSettings)
{
    Wire.begin();
    this->eeprom = new AT24C256(AT24C_ADDRESS_0, Wire);

    if (loadSavedSettings)
    {
        this->loadSettings();
    }

    this->sleedActive = loadSavedSettings;

    this->applySettings();
    this->readTemp();
    this->off();

    this->playTone(SoundEvent::SOUND_INIT);
}

void Iron::initCal()
{
    this->minTemp = this->selectedTip.calPoints[0].tempC - 50;
    this->maxTemp = this->selectedTip.calPoints[CAL_NPOINTS - 1].tempC + 50;
    this->setSleepActive(false);
}

void Iron::run()
{
    this->readTemp();
    this->runPID();

    this->heaterCheck();
    this->offTimerCheck();
}

void Iron::heaterOutputUpdate()
{
    if (this->invertedOutput)
    {
        analogWrite(this->heaterOutputPin, (int)(PWM_MAX - this->heaterOutput));
    }
    else
    {
        analogWrite(this->heaterOutputPin, (int)this->heaterOutput);
    }
}

void Iron::heaterOutputOff()
{
    if (this->invertedOutput)
    {
        analogWrite(this->heaterOutputPin, PWM_MAX);
    }
    else
    {
        analogWrite(this->heaterOutputPin, 0);
    }
}

void Iron::calculateOffTimer()
{
    uint8_t minutes = (uint8_t)this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::STAND_BY_MIN_SET).value;
    this->offTimerMs = millis() + minutes * 60 * 1000;
    this->offTimerActive = true;
}

unsigned long Iron::getOffTimerDiffMs()
{
    return (this->offTimerActive) ? this->offTimerMs - millis() : 0;
}

char *Iron::getOffTimerDiffText()
{
    static char timer[5];
    unsigned long totalSec = this->getOffTimerDiffMs() / 1000;
    unsigned int m = totalSec / 60;
    unsigned int s = totalSec % 60;
    sprintf(timer, "%02u:%02u", m, s);
    return timer;
}

void Iron::setSleepActive(bool enabled)
{
    this->sleedActive = enabled;
}

bool Iron::isOffTimerActive()
{
    return this->offTimerActive;
}

void Iron::sleep()
{
    if (!this->sleedActive)
    {
        return;
    }

    if (!this->isStatus(Status::STATUS_SLEEP))
    {
        this->setTargetTemp(this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::SLEEP_TEMP_SET).value);
        this->setStatus(Status::STATUS_SLEEP);
        this->playTone(SoundEvent::SOUND_HEATER_OFF);
        this->calculateOffTimer();
    }
}

void Iron::wake()
{
    if (!this->sleedActive)
    {
        return;
    }

    if (this->isStatus(Status::STATUS_SLEEP))
    {
        this->on();
    }
}

void Iron::off()
{
    this->setTargetTemp(this->wakeTemp);
    this->setStatus(Status::STATUS_OFF);
    this->playTone(SoundEvent::SOUND_HEATER_OFF);
    this->offTimerActive = false;
}

void Iron::on()
{
    this->setTargetTemp(this->wakeTemp);
    this->setStatus(Status::STATUS_HEATING);
    this->playTone(SoundEvent::SOUND_HEATER_ON);
    this->offTimerActive = false;
}

void Iron::setSelectedTip(uint8_t tipIndex)
{
    this->selectedTip = this->getConfig().tips[tipIndex];
}

Iron::Tip Iron::getSelectedTip()
{
    return this->selectedTip;
}

void Iron::setOutputRange(float minPct, float maxPct)
{
    if (minPct > maxPct)
    {
        minPct = 0;
        maxPct = MAX_OUTPUT_PCT;
    }
    else
    {
        if (minPct < 0)
        {
            minPct = 0;
        }

        if (maxPct > MAX_OUTPUT_PCT)
        {
            maxPct = MAX_OUTPUT_PCT;
        }
    }

    this->minOutput = PWM_MAX / 100.0f * minPct;
    this->maxOutput = PWM_MAX / 100.0f * maxPct;
    this->pid->SetOutputLimits(this->minOutput, this->maxOutput);
}

void Iron::playTone(SoundEvent event)
{
    if (this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::BEEPER_SET).value == 0)
    {
        return;
    }
    switch (event)
    {
    case SOUND_INIT:
        tone(this->beeperPin, 800, 100);
        delay(150);
        tone(this->beeperPin, 1200, 100);
        delay(150);
        tone(this->beeperPin, 1600, 150);
        break;
    case SOUND_TEMP_CHANGE:
        tone(this->beeperPin, 2200, 70);
        break;
    case SOUND_TEMP_REACHED:
        tone(this->beeperPin, 1200, 100);
        delay(150);
        tone(this->beeperPin, 1800, 180);
        break;
    case SOUND_ERROR:
        for (uint8_t i = 0; i < 3; i++)
        {
            tone(this->beeperPin, 500, 180);
            delay(260);
        }
        break;
    case SOUND_HEATER_ON:
        tone(this->beeperPin, 1600, 70);
        break;
    case SOUND_HEATER_OFF:
        tone(this->beeperPin, 1000, 100);
        break;
    case SOUND_NONE:
    default:
        noTone(this->beeperPin);
        break;
    }
}

bool Iron::isStatus(Status status)
{
    return this->status == status;
}

Iron::Status Iron::getStatus()
{
    return this->status;
}

void Iron::setStatus(Status status)
{
    this->status = status;
}

// #####################################################################################################################
// ## TIP TEMPERATURE ##################################################################################################
// #####################################################################################################################

void Iron::readTemp()
{
    if (!this->tempMeasureActive)
    {
        this->tempMeasureActive = true;
        this->tempMeasureStart = millis();
        return;
    }

    if (millis() - this->tempMeasureStart >= TEMP_MEASURE_TIME_MS)
    {
        this->heaterOutputOff();

        float volts = Iron::readVoltage(
            this->heaterTempPin,
            TEMP_MEASURE_SAMPLES,
            TEMP_MEASURE_SETTLE_TIME_US,
            this->vRef);

        this->heaterOutputUpdate();

        this->heaterTempMV = (volts - this->opAmpZeroOutputV) * 1000.0f / this->opAmpGain;

        this->heaterTemp = 0.0f;
        for (uint8_t i = 0; i < CAL_NCOEFFS; i++)
        {
            this->heaterTemp += this->coeffs[i] * pow(this->heaterTempMV, CAL_ORDER - i);
        }

        this->tempMeasureActive = false;
    }
}

float Iron::getTargetTempPreset(uint8_t preset)
{
    switch (preset)
    {
    case 0:
        return this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::TEMP_PRESET_1_SET).value;
    case 1:
        return this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::TEMP_PRESET_2_SET).value;
    case 2:
        return this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::TEMP_PRESET_3_SET).value;
    default:
        return this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::INITIAL_TEMP_SET).value;
    }
}

void Iron::useTargetTempPreset(uint8_t preset)
{
    switch (this->status)
    {
    case Status::STATUS_SLEEP:
        this->setWakeTemp(this->getTargetTempPreset(preset));
        break;
    default:
        this->setTargetTemp(this->getTargetTempPreset(preset));
        this->setWakeTemp(this->getTargetTempPreset(preset));
        break;
    }
}

float Iron::getTargetTemp()
{
    return this->targetTemp;
}

float Iron::getTargetTempPct()
{
    return this->targetTemp / this->maxTemp * 100.0f;
}

void Iron::setTargetTemp(float temp)
{
    if (temp <= this->minTemp)
    {
        this->targetTemp = this->minTemp;
    }
    else if (temp >= this->maxTemp)
    {
        this->targetTemp = this->maxTemp;
    }
    else
    {
        this->targetTemp = temp;
    }
}

void Iron::incTargetTemp()
{
    this->incTargetTemp(this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::TEMP_SELECT_STEP_SET).value);
}

void Iron::incTargetTemp(float step)
{
    if (this->status == Status::STATUS_SLEEP)
    {
        return;
    }

    if (this->targetTemp < this->maxTemp)
    {
        this->targetTemp += step;
    }
    else
    {
        this->targetTemp = this->maxTemp;
    }

    if (this->sleedActive)
    {
        this->wakeTemp = this->targetTemp;
    }

    this->playTone(SoundEvent::SOUND_TEMP_CHANGE);
}

void Iron::decTargetTemp()
{
    this->decTargetTemp(this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::TEMP_SELECT_STEP_SET).value);
}

void Iron::decTargetTemp(float step)
{
    if (this->status == Status::STATUS_SLEEP)
    {
        return;
    }

    if (this->targetTemp > this->minTemp)
    {
        this->targetTemp -= step;
    }
    else
    {
        this->targetTemp = this->minTemp;
    }

    if (this->sleedActive)
    {
        this->wakeTemp = this->targetTemp;
    }

    this->playTone(SoundEvent::SOUND_TEMP_CHANGE);
}

bool Iron::isCold()
{
    return this->getHeaterTemp() < this->getCalPoint(0).tempC + 2;
}

float Iron::getHeaterTemp()
{
    return this->heaterTemp;
}

float Iron::getHeaterTempMV()
{
    return this->heaterTempMV;
}

float Iron::getHeaterTempPct()
{
    return this->heaterTemp / this->maxTemp * 100.0f;
}

char *Iron::getHeaterTempText()
{
    static char temp[3];
    if (this->isStatus(Status::STATUS_FAULT))
    {
        sprintf(temp, "---");
    }
    else if (this->isCold())
    {
        sprintf(temp, "***");
    }
    else
    {
        sprintf(temp, "%03d", (int)this->getHeaterTemp());
    }
    return temp;
}

void Iron::setWakeTemp(float temp)
{
    this->wakeTemp = temp;
}

// #####################################################################################################################
// ## HEATER OUTPUT ####################################################################################################
// #####################################################################################################################

float Iron::getHeaterOutput()
{
    return this->heaterOutput;
}

float Iron::getHeaterOutputPct()
{
    return this->heaterOutput / this->maxOutput * 100.0f;
}

// #####################################################################################################################
// ## SETTINGS #########################################################################################################
// #####################################################################################################################

void Iron::applySettings()
{
    this->selectedTip = this->getConfig().tips[(uint8_t)this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::TIP_SET).value];
    this->vRef = this->getSetting(SettingType::OPAMP_SETTINGS, OpAmpSettings::VREF_SET).value;
    this->opAmpGain = this->getSetting(SettingType::OPAMP_SETTINGS, OpAmpSettings::OPAMP_GAIN_SET).value;
    this->opAmpZeroOutputV = this->getSetting(SettingType::OPAMP_SETTINGS, OpAmpSettings::OPAMP_ZERO_OUTPUT_V_SET).value;
    this->minTemp = this->getCalPoint(2).tempC;
    this->maxTemp = this->getCalPoint(CAL_NPOINTS - 1).tempC;
    this->setOutputRange(0.0f, this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::MAX_OUTPUT_PCT_SET).value);
    this->setTargetTemp(this->getSetting(SettingType::GENERAL_SETTINGS, GeneralSettings::INITIAL_TEMP_SET).value);
    this->wakeTemp = this->targetTemp;
    this->pid->SetTunings(
        this->getSetting(SettingType::PID_SETTINGS, PidSettings::PID_KP_SET).value,
        this->getSetting(SettingType::PID_SETTINGS, PidSettings::PID_KI_SET).value,
        this->getSetting(SettingType::PID_SETTINGS, PidSettings::PID_KD_SET).value);
    this->pid->SetProportionalMode((QuickPID::pMode)this->getSetting(SettingType::PID_SETTINGS, PidSettings::P_MODE_SET).value);
    this->pid->SetDerivativeMode((QuickPID::dMode)this->getSetting(SettingType::PID_SETTINGS, PidSettings::D_MODE_SET).value);
    this->pid->SetAntiWindupMode((QuickPID::iAwMode)this->getSetting(SettingType::PID_SETTINGS, PidSettings::I_AW_MODE_SET).value);
    this->pid->SetControllerDirection(QuickPID::Action::direct);
    this->pid->SetMode(QuickPID::Control::automatic);
    this->pid->SetSampleTimeUs(PID_SAMPLES_TIME_US);
    this->calculateCoeffs();
}

bool Iron::saveSettings()
{
    if (!this->configuration.changed)
    {
        return false;
    }

    for (uint8_t typeIndex = 0; typeIndex < EEPROM_DATA_TYPE_COUNT; typeIndex++)
    {
        for (uint8_t settingIndex = 0; settingIndex < Iron::getSettingsCountForType((SettingType)typeIndex); settingIndex++)
        {
            switch (typeIndex)
            {
            case SettingType::GENERAL_SETTINGS:
                this->storedData.data[typeIndex][settingIndex] = (float)this->configuration.generalSettings[settingIndex].value;
                break;
            case SettingType::PID_SETTINGS:
                this->storedData.data[typeIndex][settingIndex] = (float)this->configuration.pidSettings[settingIndex].value;
                break;
            case SettingType::OPAMP_SETTINGS:
                this->storedData.data[typeIndex][settingIndex] = (float)this->configuration.opAmpSettings[settingIndex].value;
                break;
            case SettingType::CAL_SETTINGS:
                for (uint8_t tipIndex = 0; tipIndex < TIP_COUNT; tipIndex++)
                {
                    this->storedData.data[typeIndex + tipIndex][settingIndex] = (float)this->configuration.tips[tipIndex].calPoints[settingIndex].mV;
                }
                break;
            }
        }
    }

    this->storedData.saveCount++;
    this->storedData.magic = EEPROM_MAGIC;

    this->eeprom->put(0, this->storedData);

    this->configuration.changed = false;

    return true;
}

void Iron::loadSettings()
{
    StoredData tempStoredData;

    this->eeprom->get(0, tempStoredData);

    if (tempStoredData.magic != EEPROM_MAGIC || this->resetEEPROM)
    {
        Configuration config;
        this->configuration = config;
        this->configuration.changed = true;
        this->saveSettings();
        return;
    }

    this->storedData = tempStoredData;

    for (uint8_t typeIndex = 0; typeIndex < EEPROM_DATA_TYPE_COUNT; typeIndex++)
    {
        for (uint8_t settingIndex = 0; settingIndex < Iron::getSettingsCountForType((SettingType)typeIndex); settingIndex++)
        {
            switch (typeIndex)
            {
            case SettingType::GENERAL_SETTINGS:
                this->configuration.generalSettings[settingIndex].value = this->storedData.data[typeIndex][settingIndex];
                break;
            case SettingType::PID_SETTINGS:
                this->configuration.pidSettings[settingIndex].value = this->storedData.data[typeIndex][settingIndex];
                break;
            case SettingType::OPAMP_SETTINGS:
                this->configuration.opAmpSettings[settingIndex].value = this->storedData.data[typeIndex][settingIndex];
                break;
            case SettingType::CAL_SETTINGS:
                for (uint8_t tipIndex = 0; tipIndex < TIP_COUNT; tipIndex++)
                {
                    this->configuration.tips[tipIndex].calPoints[settingIndex].mV = this->storedData.data[typeIndex + tipIndex][settingIndex];
                }
                break;
            }
        }
    }
}

void Iron::resetSettings()
{
    this->resetEEPROM = true;
    this->init();
    this->resetEEPROM = false;
}

Iron::Setting Iron::getSetting(Iron::SettingType type, uint8_t key)
{
    switch (type)
    {
    case SettingType::GENERAL_SETTINGS:
        return this->configuration.generalSettings[key];
    case SettingType::PID_SETTINGS:
        return this->configuration.pidSettings[key];
    case SettingType::OPAMP_SETTINGS:
        return this->configuration.opAmpSettings[key];
    default:
        return this->configuration.generalSettings[key];
    }
}

void Iron::setSetting(Iron::SettingType type, uint8_t key, float value)
{
    this->configuration.changed = true;

    switch (type)
    {
    case SettingType::GENERAL_SETTINGS:
        this->configuration.generalSettings[key].value = value;
        break;
    case SettingType::PID_SETTINGS:
        this->configuration.pidSettings[key].value = value;
        break;
    case SettingType::OPAMP_SETTINGS:
        this->configuration.opAmpSettings[key].value = value;
        break;
    default:
        return;
    }
}

void Iron::incSetting(Iron::SettingType type, uint8_t key)
{
    float value = this->getSetting(type, key).value;
    float step = this->getSetting(type, key).step;
    float max = this->getSetting(type, key).max;

    if (value < max)
    {
        value += step;
    }
    else
    {
        value = max;
    }

    this->setSetting(type, key, value);
}

void Iron::decSetting(Iron::SettingType type, uint8_t key)
{
    float value = this->getSetting(type, key).value;
    float step = this->getSetting(type, key).step;
    float min = this->getSetting(type, key).min;

    if (value > min)
    {
        value -= step;
    }
    else
    {
        value = min;
    }

    this->setSetting(type, key, value);
}

Iron::CalPoint Iron::getCalPoint(uint8_t index)
{
    return this->selectedTip.calPoints[index];
}

void Iron::setCalPointMv(uint8_t index, float mV)
{
    this->configuration.changed = true;
    this->selectedTip.calPoints[index].mV = mV;
}

Iron::Configuration Iron::getConfig()
{
    return this->configuration;
}

Iron::StoredData Iron::getStoredData()
{
    return this->storedData;
}

uint8_t Iron::getSettingsCountForType(SettingType type)
{
    switch (type)
    {
    case SettingType::GENERAL_SETTINGS:
        return GENERAL_SETTINGS_COUNT;
    case SettingType::PID_SETTINGS:
        return PID_SETTINGS_COUNT;
    case SettingType::OPAMP_SETTINGS:
        return OPAMP_SETTINGS_COUNT;
    case SettingType::CAL_SETTINGS:
        return CAL_NPOINTS;
    default:
        return 0;
    }
}
