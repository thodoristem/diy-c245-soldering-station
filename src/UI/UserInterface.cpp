#include <UI/UserInterface.h>

UserInterface::UserInterface(Iron *iron, U8G2 *lcd)
{
    this->iron = iron;
    this->lcd = lcd;
}

void UserInterface::init()
{
    this->lcd->begin();
    this->lcd->clear();
    this->selectView(View::DASHBOARD);

    this->showIntroMsg();
}

void UserInterface::run()
{
    this->lcdEndMS = millis();

    if (this->lcdEndMS - this->lcdStartMS >= LCD_INTERVAL_MS)
    {
        this->lcdStartMS = this->lcdEndMS;

        this->lcd->clearBuffer();

        switch (this->selectedView)
        {
        case View::DASHBOARD:
            this->showDashboard();
            break;
        case View::MENU:
            this->showSettingsMenu();
            break;
        case View::PAGE_GENERAL:
            this->showGeneralSettingsPage();
            break;
        case View::PAGE_PID:
            this->showPIDSettingsPage();
            break;
        case View::PAGE_OPAMP:
            this->showOpAmpSettingsPage();
            break;
        case View::PAGE_CAL_POINTS:
            this->showCalPointsSettingsPage();
            break;
        case View::PAGE_EXIT:
            this->showExitSettingsPage();
            break;
        }

        this->lcd->sendBuffer();
    }
}

void UserInterface::onPrev()
{
    switch (this->selectedLevel)
    {
    case SelectLevel::OPTION_EDIT:
        switch (this->selectedView)
        {
        case View::DASHBOARD:
            switch (this->selectedOption)
            {
            case 1:
                this->iron->decTargetTemp();
                break;
            case 2:
                this->iron->decSetting(Iron::SettingType::GENERAL_SETTINGS, Iron::GeneralSettings::TIP_SET);
                break;
            default:
                break;
            }
            break;
        case View::PAGE_GENERAL:
            this->iron->decSetting(Iron::SettingType::GENERAL_SETTINGS, this->selectedOption - 1);
            break;
        case View::PAGE_PID:
            this->iron->decSetting(Iron::SettingType::PID_SETTINGS, this->selectedOption - 1);
            break;
        case View::PAGE_OPAMP:
            this->iron->decSetting(Iron::SettingType::OPAMP_SETTINGS, this->selectedOption - 1);
            break;
        case View::PAGE_CAL_POINTS:
            this->iron->decTargetTemp(1);
            break;
        default:
            break;
        }
        break;
    default:
        this->prevSelection();
        break;
    }
}

void UserInterface::onNext()
{
    switch (this->selectedLevel)
    {
    case SelectLevel::OPTION_EDIT:
        switch (this->selectedView)
        {
        case View::DASHBOARD:
            switch (this->selectedOption)
            {
            case 1:
                this->iron->incTargetTemp();
                break;
            case 2:
                this->iron->incSetting(Iron::SettingType::GENERAL_SETTINGS, Iron::GeneralSettings::TIP_SET);
                break;
            default:
                break;
            }
            break;
        case View::PAGE_GENERAL:
            this->iron->incSetting(Iron::SettingType::GENERAL_SETTINGS, this->selectedOption - 1);
            break;
        case View::PAGE_PID:
            this->iron->incSetting(Iron::SettingType::PID_SETTINGS, this->selectedOption - 1);
            break;
        case View::PAGE_OPAMP:
            this->iron->incSetting(Iron::SettingType::OPAMP_SETTINGS, this->selectedOption - 1);
            break;
        case View::PAGE_CAL_POINTS:
            this->iron->incTargetTemp(1);
            break;
        default:
            break;
        }
        break;
    default:
        this->nextSelection();
        break;
    }
}

void UserInterface::onPress()
{
    switch (this->selectedLevel)
    {
    case SelectLevel::OPTION_SELECT:
        if (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD && this->selectedOption == 0)
        {
            this->selectView(View::MENU);
            this->iron->init(false);
        }
        else
        {
            switch (this->selectedView)
            {
            case View::DASHBOARD:
                this->selectedLevel = SelectLevel::OPTION_EDIT;
                switch (this->selectedOption)
                {
                case 0:
                    this->selectView(View::MENU);
                    this->iron->off();
                    this->iron->setSleepActive(false);
                    break;
                case 1:
                    this->iron->on();
                    break;
                case 2:
                    break;
                default:
                    this->iron->useTargetTempPreset(this->selectedOption - 3);
                    break;
                }
                break;
            case View::MENU:
                this->prevSelectedOption = this->selectedOption;
                switch (this->selectedOption)
                {
                case 0:
                    this->selectView(View::PAGE_GENERAL);
                    break;
                case 1:
                    this->selectView(View::PAGE_PID);
                    break;
                case 2:
                    this->selectView(View::PAGE_OPAMP);
                    break;
                case 3:
                    this->selectView(View::PAGE_CAL_POINTS);
                    break;
                case 4:
                    this->selectView(View::PAGE_EXIT);
                    break;
                }
                break;
            case View::PAGE_CAL_POINTS:
                this->selectedLevel = SelectLevel::OPTION_EDIT;
                this->iron->initCal();
                this->iron->setTargetTemp(this->iron->getCalPoint(this->selectedOption - 1).tempC);
                this->iron->setStatus(Iron::Status::STATUS_HEATING);
                break;
            case View::PAGE_EXIT:
                switch (this->selectedOption)
                {
                case 1:
                    if (this->iron->saveSettings())
                    {
                        this->showMsg("Settings Saved!");
                    }
                    else
                    {
                        this->showMsg("No changes!");
                    }
                    this->iron->init();
                    break;
                case 2:
                    this->iron->init();
                    break;
                case 3:
                    this->iron->resetSettings();
                    this->showMsg("Reset successful!");
                    break;
                }
                this->selectView(View::DASHBOARD);
                break;
            default:
                this->selectedLevel = SelectLevel::OPTION_EDIT;
                break;
            }
            break;
        case SelectLevel::OPTION_EDIT:
            this->selectedLevel = SelectLevel::OPTION_SELECT;
            switch (this->selectedView)
            {
            case View::DASHBOARD:
                if (this->selectedOption == 2) // Tip select
                {
                    this->iron->off();
                    this->iron->applySettings();
                    this->iron->sleep();
                }
                break;
            case View::PAGE_CAL_POINTS:
                this->iron->off();
                this->iron->setCalPointMv(this->selectedOption - 1, this->iron->getHeaterTempMV());
                this->iron->applySettings();
                break;
            default:
                break;
            }
            break;
        }
    }
}

void UserInterface::onLongPress()
{
    switch (this->selectedView)
    {
    case DASHBOARD:
        // this->selectView(View::MENU);
        // this->iron->off();
        // this->iron->setSleepEnabled(false);
        this->iron->toggle();
        break;
    default:
        this->selectView(View::DASHBOARD);
        if (this->iron->saveSettings())
        {
            this->showMsg("Settings Saved!");
        }
        else
        {
            this->showMsg("No changes!");
        }
        this->iron->init();
        break;
    }
}

void UserInterface::prevSelection()
{
    if (this->selectedOption > this->minOptionCount)
    {
        this->selectedOption--;
    }
    else
    {
        this->selectedOption = this->minOptionCount;
    }
}

void UserInterface::nextSelection()
{
    if (this->selectedOption < this->maxOptionCount)
    {
        this->selectedOption++;
    }
    else
    {
        this->selectedOption = this->maxOptionCount;
    }
}

void UserInterface::selectView(View view)
{
    this->viewInit = true;
    this->selectedView = view;
    this->selectedLevel = SelectLevel::OPTION_SELECT;
    this->optionOffset = 0;
    this->minOptionCount = 0;
    this->selectedOption = 0;
}

void UserInterface::decOptionOffset()
{
    if (this->optionOffset > 0)
    {
        this->optionOffset--;
    }
    else
    {
        this->optionOffset = 0;
    }
}

void UserInterface::incOptionOffset(uint8_t max)
{
    if (this->optionOffset < max)
    {
        this->optionOffset++;
    }
    else
    {
        this->optionOffset = max;
    }
}

void UserInterface::showIntroMsg()
{
    const uint8_t yOffset = (this->lcd->getHeight() - 13 * 4) / 2;

    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosTop();
    this->lcd->setDrawColor(1);

    this->lcd->clearBuffer();

    this->lcd->drawRFrame(0, 0, this->lcd->getWidth(), this->lcd->getHeight(), 8);

    this->label = String("DIY C245/T12");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(this->label.c_str()) / 2, yOffset, this->label.c_str());
    this->label = String("SOLDERING STATION");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(this->label.c_str()) / 2, 13 + yOffset, this->label.c_str());
    this->label = String("By T.Temourtzidis");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(this->label.c_str()) / 2, 13 * 2 + yOffset, this->label.c_str());
    this->label = String(FIRMWARE_VERSION);
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(this->label.c_str()) / 2, 13 * 3 + yOffset, this->label.c_str());

    this->lcd->sendBuffer();

    delay(3000);
}

void UserInterface::showMsg(String msg)
{
    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosCenter();
    this->lcd->setDrawColor(1);
    this->lcd->clearBuffer();
    this->lcd->drawRFrame(0, 0, this->lcd->getWidth(), this->lcd->getHeight(), 8);
    this->lcd->drawStr(
        this->lcd->getWidth() / 2 - this->lcd->getStrWidth(msg.c_str()) / 2,
        this->lcd->getHeight() / 2,
        msg.c_str());
    this->lcd->sendBuffer();
    delay(3000);
}

void UserInterface::showDashboard()
{
    if (this->viewInit)
    {
        this->selectedLevel = SelectLevel::OPTION_EDIT;
        this->maxOptionCount = 5;
        this->selectedOption = 1;
        this->prevSelectedOption = 0;
        this->viewInit = false;
    }

    this->lcd->setDrawColor(1);

    // Iron target temp pregress bar
    this->drawProgressBar(0, 15, 6, this->lcd->getHeight() - 15, this->iron->getTargetTempPct());

    // Iron current temp pregress bar
    this->drawProgressBar(5, 15, 6, this->lcd->getHeight() - 15, this->iron->getHeaterTempPct());

    // Iron Status
    static String status;
    switch (this->iron->getStatus())
    {
    case Iron::Status::STATUS_HEATING:
        status = "HEATER ON";
        break;
    case Iron::Status::STATUS_OFF:
        status = "HEATER OFF";
        break;
    case Iron::Status::STATUS_SLEEP:
        status = "SLEEP";
        break;
    case Iron::Status::STATUS_FAULT:
        status = "NO TIP";
        break;
    }
    this->drawLabel(
        status,
        u8g2_font_spleen6x12_mf,
        0, 7, 10, 2, false);

    // Current Iron Output %
    static char ironOutput[5];
    sprintf(ironOutput, "%3d%%", (int)this->iron->getHeaterOutputPct());
    this->drawLabel(
        String(ironOutput),
        u8g2_font_spleen6x12_mf,
        this->lcd->getWidth() - this->lcd->getUTF8Width(ironOutput) - 5, 7, 10, 2, false);

    // Open settings menu
    this->drawOption(
        String("M"),
        u8g2_font_spleen6x12_mf,
        this->lcd->getWidth() - this->lcd->getUTF8Width(ironOutput) - 10 - 7, 7, 10, 2, this->selectedOption == 0);

    // Show off timer
    if (this->iron->isOffTimerActive())
    {
        this->drawLabel(
            String(this->iron->getOffTimerDiffText()),
            u8g2_font_spleen6x12_mf,
            (this->lcd->getWidth() - 6 * 5) / 2 - 2, 7, 10, 2, false);
    }

    // Top Line
    this->lcd->drawHLine(11, 15, this->lcd->getWidth() - 23);

    // Temp target option
    static char ironTargetTemp[7];
    sprintf(ironTargetTemp, "%3d\u00B0C", (int)this->iron->getTargetTemp());
    this->drawOption(
        String(ironTargetTemp),
        u8g2_font_spleen6x12_mf,
        12, this->lcd->getHeight() / 2 - 8,
        12, 1, this->selectedOption == 1);

    // Tip select
    static char ironTip[7];
    sprintf(ironTip, "TIP-%d", (int)(this->iron->getSetting(Iron::SettingType::GENERAL_SETTINGS, Iron::GeneralSettings::TIP_SET).value + 1));
    this->drawOption(
        String(ironTip),
        u8g2_font_spleen6x12_mf,
        12, this->lcd->getHeight() / 2 + 6,
        12, 1, this->selectedOption == 2);

    // Current Iron Temp
    static char ironTemp[4];
    if (this->iron->getStatus() == Iron::Status::STATUS_FAULT)
    {
        sprintf(ironTemp, "---");
    }
    else
    {
        sprintf(ironTemp, "%03d", (int)this->iron->getHeaterTemp());
    }
    this->lcd->setFont(u8g2_font_spleen16x32_mn);
    uint8_t ironTempWidth = this->lcd->getUTF8Width(ironTemp);
    this->lcd->setFontPosCenter();
    this->lcd->drawUTF8(this->lcd->getWidth() - ironTempWidth - 26, this->lcd->getHeight() / 2, ironTemp);
    this->lcd->setFontPosTop();
    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->drawUTF8(this->lcd->getWidth() - 28, this->lcd->getHeight() / 2 - 10, "\u00B0C");

    // this->lcd->drawVLine(this->lcd->getWidth() - ironTempWidth - 28, 16, 30);
    this->lcd->drawHLine(11, 14 + 32, this->lcd->getWidth() - 23);

    // Temp Presets
    static char tempPreset[6];
    for (uint8_t preset = 0; preset < 3; preset++)
    {
        sprintf(tempPreset, "%03dC", (int)this->iron->getTargetTempPreset(preset));
        this->drawOption(
            String(tempPreset),
            u8g2_font_spleen6x12_mf,
            (this->lcd->getWidth() - this->lcd->getUTF8Width(tempPreset) - 1) / 2 - (this->lcd->getUTF8Width(tempPreset) + 13) * (1 - preset) - 2,
            this->lcd->getHeight() - 9,
            10, 2, this->selectedOption == preset + 3);
    }

    // Top Line
    this->lcd->drawHLine(11, this->lcd->getHeight() - 1, this->lcd->getWidth() - 23);

    // Iron pwm output pregress bar
    this->drawProgressBar(this->lcd->getWidth() - 12, 15, 12, this->lcd->getHeight() - 15, this->iron->getHeaterOutputPct());
}

void UserInterface::showSettingsMenu()
{
    if (this->viewInit)
    {
        this->selectedOption = this->prevSelectedOption;
        this->maxOptionCount = 4;
        this->viewInit = false;
    }

    switch (this->selectedOption)
    {
    case 0:
        this->showGeneralSettingsPage();
        break;
    case 1:
        this->showPIDSettingsPage();
        break;
    case 2:
        this->showOpAmpSettingsPage();
        break;
    case 3:
        this->showCalPointsSettingsPage();
        break;
    case 4:
        this->showExitSettingsPage();
        break;
    }
}

void UserInterface::showGeneralSettingsPage()
{
    if (this->viewInit)
    {
        this->maxOptionsVisible = 3;
        this->maxOptionCount = GENERAL_SETTINGS_COUNT;
        this->selectedOption = 1;
        this->viewInit = false;
    }

    this->drawTitle("GENERAL");
    this->drawSelectList(Iron::SettingType::GENERAL_SETTINGS, GENERAL_SETTINGS_COUNT, this->maxOptionsVisible, 2, 22);
}

void UserInterface::showPIDSettingsPage()
{
    if (this->viewInit)
    {
        this->maxOptionsVisible = 3;
        this->maxOptionCount = PID_SETTINGS_COUNT;
        this->selectedOption = 1;
        this->viewInit = false;
    }

    this->drawTitle("PID TUNING");
    this->drawSelectList(Iron::SettingType::PID_SETTINGS, PID_SETTINGS_COUNT, this->maxOptionsVisible, 2, 22);
}

void UserInterface::showOpAmpSettingsPage()
{
    if (this->viewInit)
    {
        this->maxOptionsVisible = 3;
        this->maxOptionCount = OPAMP_SETTINGS_COUNT;
        this->selectedOption = 1;
        this->viewInit = false;
    }

    this->drawTitle("OP-AMP");
    this->drawSelectList(Iron::SettingType::OPAMP_SETTINGS, OPAMP_SETTINGS_COUNT, this->maxOptionsVisible, 2, 22);
}

void UserInterface::showCalPointsSettingsPage()
{
    if (this->viewInit)
    {
        this->maxOptionsVisible = 3;
        this->maxOptionCount = CAL_NPOINTS;
        this->selectedOption = 1;
        this->viewInit = false;
    }

    if (this->iron->getStatus() == Iron::Status::STATUS_FAULT && this->selectedLevel == OPTION_EDIT)
    {
        this->selectedLevel = OPTION_SELECT;
    }

    this->drawTitle("TIP-" + String(this->iron->getTip() + 1) + " CALIB.");
    bool selected = false;
    uint8_t index = 0;
    int xOffset = 2;
    int yOffset = 22;

    for (uint8_t i = this->optionOffset + 1; i <= CAL_NPOINTS; i++)
    {
        index = i - 1;
        selected = (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD) && this->selectedOption == i;

        this->label = String((int)this->iron->getCalPoint(index).tempC) + "C:";

        if (this->selectedOption == i && this->selectedLevel == OPTION_EDIT)
        {
            this->label += String((int)(this->iron->getTargetTemp() - this->iron->getCalPoint(index).tempC));
        }
        else
        {
            this->label += String(this->iron->getCalPoint(index).mV, 3) + "mV";
        }

        if (selected)
        {
            if (this->selectedOption > this->optionOffset + maxOptionsVisible)
            {
                this->incOptionOffset(CAL_NPOINTS - 1);
            }
            else if (this->selectedOption < this->optionOffset + maxOptionsVisible - 1)
            {
                this->decOptionOffset();
            }
        }

        this->drawOption(label, u8g2_font_spleen6x12_mf, xOffset, yOffset, 12, 2, selected);

        yOffset += 16;
    }

    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosTop();

    yOffset = (this->lcd->getHeight() - 36 + 12) / 2;

    this->lcd->drawRFrame(this->lcd->getWidth() - 35 - 5, yOffset, 35 + 2, 36, 4);

    this->label = String((int)this->iron->getHeaterTemp()) + "C";
    this->lcd->drawStr(this->lcd->getWidth() - this->lcd->getStrWidth(label.c_str()) - 6, yOffset + 3, label.c_str());

    this->label = String(this->iron->getHeaterTempMV(), (this->iron->getHeaterTempMV() > 10) ? 2 : 3);
    this->lcd->drawStr(this->lcd->getWidth() - this->lcd->getStrWidth(label.c_str()) - 6, yOffset + 13, label.c_str());

    this->label = String((int)this->iron->getHeaterOutputPct()) + "%";
    this->lcd->drawStr(this->lcd->getWidth() - this->lcd->getStrWidth(label.c_str()) - 6, yOffset + 23, label.c_str());
}

void UserInterface::showExitSettingsPage()
{
    if (this->viewInit)
    {
        this->maxOptionCount = 3;
        this->selectedOption = 1;
        this->viewInit = false;
    }

    this->drawTitle("EXIT");

    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosCenter();

    this->label = "Save & Exit";
    this->drawOption(
        label, u8g2_font_spleen6x12_mf,
        2,
        22, 12, 2, this->selectedOption == 1);

    this->label = "Just Exit";
    this->drawOption(
        label, u8g2_font_spleen6x12_mf,
        2,
        22 + 16, 12, 2, this->selectedOption == 2);

    this->label = "Factory Reset";
    this->drawOption(
        label, u8g2_font_spleen6x12_mf,
        2,
        22 + 16 * 2, 12, 2, this->selectedOption == 3);
}

void UserInterface::drawTitle(String title)
{
    uint8_t height = 13;

    this->lcd->setDrawColor(2);
    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosCenter();
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(title.c_str()) / 2, height / 2 + 2, title.c_str());

    String options = String(this->selectedOption + 1) + "/" + String(this->maxOptionCount + 1);
    this->lcd->drawStr(3, height / 2 + 2, options.c_str());
    this->lcd->drawFrame(0, 0, this->lcd->getWidth(), this->lcd->getHeight());

    if (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD)
    {
        this->drawOption(
            "X",
            u8g2_font_spleen5x8_mf,
            this->lcd->getWidth() - 9, height / 2 + 1, 8, 1,
            this->selectedOption == 0);
    }

    this->lcd->drawBox(1, 1, this->lcd->getWidth() - 2, height - 1);
}

void UserInterface::drawLabel(String label, const uint8_t *font, uint8_t x, uint8_t y, uint8_t h, uint8_t p, bool inverted)
{
    this->lcd->setDrawColor(2);
    this->lcd->setFont(font);
    this->lcd->setFontPosCenter();

    uint8_t w = this->lcd->getUTF8Width(label.c_str());
    w = w + p * 2 + 1;

    uint8_t height = h + p * 2;

    this->lcd->drawUTF8(x + p + 1, y + 1, label.c_str());

    if (inverted)
    {
        this->lcd->drawRBox(x, y - height / 2, w, height, 0);
    }
    else
    {
        this->lcd->drawRFrame(x, y - height / 2, w, height, 0);
    }
}

void UserInterface::drawOption(String label, const uint8_t *font, uint8_t x, uint8_t y, uint8_t h, uint8_t p, bool selected)
{
    this->lcd->setDrawColor(2);
    this->lcd->setFont(font);
    this->lcd->setFontPosCenter();

    uint8_t w = this->lcd->getUTF8Width(label.c_str());
    w = w + p * 2 + 1;

    uint8_t height = h + p * 2;

    this->lcd->drawUTF8(x + p + 1, y + 1, label.c_str());

    if (selected)
    {
        if (this->selectedLevel == OPTION_EDIT)
        {
            this->lcd->drawRBox(x, y - height / 2, w, height, 0);
        }
        else
        {
            this->lcd->drawRFrame(x, y - height / 2, w, height, 0);
        }
    }
}

void UserInterface::drawSelectList(Iron::SettingType settingType, uint8_t maxOptions, uint8_t maxOptionsVisible, uint8_t xOffset, uint8_t yOffset)
{
    bool selected = false;
    uint8_t index = 0;
    uint8_t decPlaces = 0;
    float value = 0.0f;
    String unit;

    for (uint8_t i = this->optionOffset + 1; i <= maxOptions; i++)
    {
        index = i - 1;
        selected = (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD) && this->selectedOption == i;
        decPlaces = this->iron->getSetting(settingType, index).decPlaces;
        value = this->iron->getSetting(settingType, index).value;
        this->label = String(this->iron->getSetting(settingType, index).label) + String(":");
        unit = String(this->iron->getSetting(settingType, index).unit);

        if (strcmp(unit.c_str(), "tip") == 0)
        {
            this->label += "TIP-" + String((int)(value + 1));
        }
        else if (strcmp(unit.c_str(), "bool") == 0)
        {
            this->label += String((value == 1) ? "ON" : "OFF");
        }
        else if (strcmp(unit.c_str(), "pmode") == 0)
        {
            switch ((QuickPID::pMode)value)
            {
            case QuickPID::pMode::pOnError:
                this->label += "ON ERROR";
                break;
            case QuickPID::pMode::pOnMeas:
                this->label += "ON MEAS";
                break;
            case QuickPID::pMode::pOnErrorMeas:
                this->label += "ON ERROR+MEAS";
                break;
            }
        }
        else if (strcmp(unit.c_str(), "dmode") == 0)
        {
            switch ((QuickPID::dMode)value)
            {
            case QuickPID::dMode::dOnError:
                this->label += "ON ERROR";
                break;
            case QuickPID::dMode::dOnMeas:
                this->label += "ON MEAS";
                break;
            }
        }
        else if (strcmp(unit.c_str(), "imode") == 0)
        {
            switch ((QuickPID::iAwMode)value)
            {
            case QuickPID::iAwMode::iAwCondition:
                this->label += "CONDITION";
                break;
            case QuickPID::iAwMode::iAwClamp:
                this->label += "CLAMP";
                break;
            case QuickPID::iAwMode::iAwOff:
                this->label += "OFF";
                break;
            }
        }
        else if (decPlaces == 0)
        {
            this->label += String((int)(value)) + unit;
        }
        else
        {
            this->label += String(value, decPlaces) + unit;
        }

        if (selected)
        {
            if (this->selectedOption > this->optionOffset + maxOptionsVisible)
            {
                this->incOptionOffset(maxOptions);
            }
            else if (this->selectedOption < this->optionOffset + maxOptionsVisible - 1)
            {
                this->decOptionOffset();
            }
        }

        this->drawOption(label, u8g2_font_spleen6x12_mf, xOffset, yOffset, 12, 2, selected);

        yOffset += 16;
    }
}

void UserInterface::drawProgressBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percentage)
{
    if (percentage >= 100)
    {
        percentage = 100;
    }
    this->lcd->drawFrame(x, y, width, height);
    uint8_t fillHeight = (height - 4) * percentage / 100;
    this->lcd->drawBox(x + 2, y + height - 2 - fillHeight, width - 4, fillHeight);
}