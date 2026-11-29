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
        case DASHBOARD:
            this->showDashboard();
            break;
        case MENU:
            this->showSettingsMenu();
            break;
        case PAGE_GENERAL:
            this->showGeneralSettingsPage();
            break;
        case PAGE_PID:
            this->showPIDSettingsPage();
            break;
        case PAGE_OPAMP:
            this->showOpAmpSettingsPage();
            break;
        case PAGE_CAL_POINTS:
            this->showCalPointsSettingsPage();
            break;
        case PAGE_EXIT:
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
    case OPTION_EDIT:
        switch (this->selectedView)
        {
        case DASHBOARD:
            switch (this->selectedOption)
            {
            case 0:
                this->iron->decTargetTemp();
                break;
            default:
                break;
            }
            break;
        case PAGE_GENERAL:
            this->iron->decSetting(Iron::SettingType::GENERAL_SETTINGS, this->selectedOption - 1);
            break;
        case PAGE_PID:
            this->iron->decSetting(Iron::SettingType::PID_SETTINGS, this->selectedOption - 1);
            break;
        case PAGE_OPAMP:
            this->iron->decSetting(Iron::SettingType::OPAMP_SETTINGS, this->selectedOption - 1);
            break;
        case PAGE_CAL_POINTS:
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
    case OPTION_EDIT:
        switch (this->selectedView)
        {
        case DASHBOARD:
            switch (this->selectedOption)
            {
            case 0:
                this->iron->incTargetTemp();
                break;
            default:
                break;
            }
            break;
        case PAGE_GENERAL:
            this->iron->incSetting(Iron::SettingType::GENERAL_SETTINGS, this->selectedOption - 1);
            break;
        case PAGE_PID:
            this->iron->incSetting(Iron::SettingType::PID_SETTINGS, this->selectedOption - 1);
            break;
        case PAGE_OPAMP:
            this->iron->incSetting(Iron::SettingType::OPAMP_SETTINGS, this->selectedOption - 1);
            break;
        case PAGE_CAL_POINTS:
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
    case OPTION_SELECT:
        if (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD && this->selectedOption == 0)
        {
            this->selectView(View::MENU);
            this->iron->init(false);
        }
        else
        {
            switch (this->selectedView)
            {
            case DASHBOARD:
                switch (this->selectedOption)
                {
                case 0:
                    this->iron->on();
                    break;
                default:
                    this->iron->useTargetTempPreset(this->selectedOption - 1);
                    break;
                }
                this->selectedLevel = SelectLevel::OPTION_EDIT;
                break;
            case MENU:
                switch (this->selectedOption)
                {
                case 0:
                    this->selectView(PAGE_GENERAL);
                    break;
                case 1:
                    this->selectView(PAGE_PID);
                    break;
                case 2:
                    this->selectView(PAGE_OPAMP);
                    break;
                case 3:
                    this->selectView(PAGE_CAL_POINTS);
                    break;
                case 4:
                    this->selectView(PAGE_EXIT);
                    break;
                }
                break;
            case PAGE_CAL_POINTS:
                this->iron->initCal();
                this->iron->setTargetTemp(this->iron->getCalPoint(this->selectedOption - 1).tempC);
                this->iron->setStatus(Iron::Status::STATUS_HEATING);
                this->selectedLevel = SelectLevel::OPTION_EDIT;
                break;
            case PAGE_EXIT:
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
        case OPTION_EDIT:
            switch (this->selectedView)
            {
            case PAGE_CAL_POINTS:
                this->iron->setCalPointMv(this->selectedOption - 1, this->iron->getHeaterTempMV());
                this->iron->init(false);
                this->selectedLevel = SelectLevel::OPTION_SELECT;
                break;
            default:
                this->selectedLevel = SelectLevel::OPTION_SELECT;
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
        this->selectView(View::MENU);
        this->iron->off();
        this->iron->dontSleep(true);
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
    String label;
    const uint8_t yOffset = (this->lcd->getHeight() - 13 * 4) / 2;

    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosTop();
    this->lcd->setDrawColor(1);

    this->lcd->clearBuffer();

    this->lcd->drawRFrame(0, 0, this->lcd->getWidth(), this->lcd->getHeight(), 8);

    label = String("DIY");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(label.c_str()) / 2, yOffset, label.c_str());
    label = String("C245/T12");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(label.c_str()) / 2, 13 + yOffset, label.c_str());
    label = String("SOLDERING STATION");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(label.c_str()) / 2, 13 * 2 + yOffset, label.c_str());
    label = String("By T.Temourtzidis");
    this->lcd->drawStr(this->lcd->getWidth() / 2 - this->lcd->getStrWidth(label.c_str()) / 2, 13 * 3 + yOffset, label.c_str());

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
        this->maxOptionCount = 4;
        this->viewInit = false;
    }

    this->lcd->setDrawColor(1);

    char ironTemp[4];
    char ironOutput[10];

    if (this->iron->getStatus() == Iron::Status::STATUS_FAULT)
    {
        sprintf(ironTemp, "---");
    }
    else
    {
        sprintf(ironTemp, "%03d", (int)this->iron->getHeaterTemp());
    }

    sprintf(ironOutput, "%3d%%", (int)this->iron->getHeaterOutputPct());

    this->drawLoadingBar(0, 0, 7, this->lcd->getHeight(), this->iron->getTargetTempPct());
    this->drawLoadingBar(6, 0, 7, this->lcd->getHeight(), this->iron->getHeaterTempPct());
    this->drawLoadingBar(
        this->lcd->getWidth() - 13, 0,
        13, this->lcd->getHeight(),
        this->iron->getHeaterOutputPct());

    // Selected Iron Temp Target
    this->drawOption(
        String((int)this->iron->getTargetTemp()) + "C",
        u8g2_font_spleen6x12_mf,
        15, 8, 12, 1, this->selectedOption == 0);

    // Temp Presets
    for (uint8_t preset = 1; preset <= this->maxOptionCount; preset++)
    {
        this->drawOption(
            String((int)this->iron->getTargetTempPreset(preset - 1)),
            u8g2_font_spleen6x12_mf,
            18 + 3 * 8 * (preset - 1), this->lcd->getHeight() - 8, 12, 1, this->selectedOption == preset);
    }

    // Current Iron Output %
    this->lcd->setFontPosTop();
    this->lcd->drawUTF8(
        this->lcd->getWidth() - this->lcd->getStrWidth(ironOutput) - 15,
        2,
        ironOutput);

    // Current Iron Temp
    this->lcd->setFont(u8g2_font_spleen16x32_mn);
    this->lcd->setFontPosCenter();
    this->lcd->drawUTF8(
        (this->lcd->getWidth() - this->lcd->getStrWidth(ironTemp)) / 2,
        this->lcd->getHeight() / 2,
        ironTemp);
    this->lcd->setFontPosTop();
    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->drawUTF8(
        this->lcd->getWidth() / 2 + 23,
        this->lcd->getHeight() / 2 - 10,
        "\u00B0C");

    // Iron Status
    String status;
    switch (this->iron->getStatus())
    {
    case Iron::Status::STATUS_HEATING:
        status = "HEATING";
        break;
    case Iron::Status::STATUS_FAULT:
        status = "NO TIP";
        break;
    case Iron::Status::STATUS_OFF:
        status = "OFF";
        break;
    case Iron::Status::STATUS_SLEEP:
        status = "SLEEP";
        break;
    }
    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosTop();
    this->lcd->drawUTF8(
        50,
        2,
        status.c_str());
}

void UserInterface::showSettingsMenu()
{
    if (this->viewInit)
    {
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
    this->drawSelect(Iron::SettingType::GENERAL_SETTINGS, GENERAL_SETTINGS_COUNT, this->maxOptionsVisible, 2, 22);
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
    this->drawSelect(Iron::SettingType::PID_SETTINGS, PID_SETTINGS_COUNT, this->maxOptionsVisible, 2, 22);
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
    this->drawSelect(Iron::SettingType::OPAMP_SETTINGS, OPAMP_SETTINGS_COUNT, this->maxOptionsVisible, 2, 22);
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
    String label;
    uint8_t index = 0;
    int xOffset = 2;
    int yOffset = 22;

    for (uint8_t i = this->optionOffset + 1; i <= CAL_NPOINTS; i++)
    {
        index = i - 1;
        selected = (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD) && this->selectedOption == i;

        label = String((int)this->iron->getCalPoint(index).tempC) + "C:";

        if (this->selectedOption == i && this->selectedLevel == OPTION_EDIT)
        {
            label += String((int)(this->iron->getTargetTemp() - this->iron->getCalPoint(index).tempC));
        }
        else
        {
            label += String(this->iron->getCalPoint(index).mV, 3) + "mV";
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

    yOffset = (this->lcd->getHeight() - 12 * 3 + 12) / 2;

    this->lcd->drawRFrame(this->lcd->getWidth() - 7 * 5 - 5, yOffset, 7 * 5 + 2, 12 * 3, 4);

    label = String((int)this->iron->getHeaterTemp()) + "C";
    this->lcd->drawStr(this->lcd->getWidth() - this->lcd->getStrWidth(label.c_str()) - 6, yOffset + 3, label.c_str());

    label = String(this->iron->getHeaterTempMV(), (this->iron->getHeaterTempMV() > 10) ? 2 : 3);
    this->lcd->drawStr(this->lcd->getWidth() - this->lcd->getStrWidth(label.c_str()) - 6, yOffset + 13, label.c_str());

    label = String((int)this->iron->getHeaterOutputPct()) + "%";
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

    this->drawTitle("Exit Settings");

    this->lcd->setFont(u8g2_font_spleen6x12_mf);
    this->lcd->setFontPosCenter();

    String label = "Save & Exit";
    this->drawOption(
        label, u8g2_font_spleen6x12_mf,
        2,
        22, 12, 2, this->selectedOption == 1);

    label = "Just Exit";
    this->drawOption(
        label, u8g2_font_spleen6x12_mf,
        2,
        22 + 16, 12, 2, this->selectedOption == 2);

    label = "Factory Reset";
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

    if (this->selectedView != View::MENU && this->selectedView != View::DASHBOARD)
    {
        this->drawOption(
            "X",
            u8g2_font_spleen5x8_mf,
            this->lcd->getWidth() - 9,
            height / 2 + 1,
            8,
            1,
            this->selectedOption == 0);
        this->lcd->drawFrame(0, 0, this->lcd->getWidth(), this->lcd->getHeight());
    }

    this->lcd->drawBox(1, 1, this->lcd->getWidth() - 2, height - 1);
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

void UserInterface::drawSelect(Iron::SettingType settingType, uint8_t maxOptions, uint8_t maxOptionsVisible, uint8_t xOffset, uint8_t yOffset)
{
    bool selected = false;
    String label;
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
        label = String(this->iron->getSetting(settingType, index).label) + String(":");
        unit = String(this->iron->getSetting(settingType, index).unit);

        if (strcmp(unit.c_str(), "tip") == 0)
        {
            label += "TIP-" + String((int)(value + 1));
        }
        else if (strcmp(unit.c_str(), "bool") == 0)
        {
            label += String((value == 1) ? "ON" : "OFF");
        }
        else if (strcmp(unit.c_str(), "pmode") == 0)
        {
            switch ((QuickPID::pMode)value)
            {
            case QuickPID::pMode::pOnError:
                label += "ON ERROR";
                break;
            case QuickPID::pMode::pOnMeas:
                label += "ON MEAS";
                break;
            case QuickPID::pMode::pOnErrorMeas:
                label += "ON ERROR+MEAS";
                break;
            }
        }
        else if (strcmp(unit.c_str(), "dmode") == 0)
        {
            switch ((QuickPID::dMode)value)
            {
            case QuickPID::dMode::dOnError:
                label += "ON ERROR";
                break;
            case QuickPID::dMode::dOnMeas:
                label += "ON MEAS";
                break;
            }
        }
        else if (strcmp(unit.c_str(), "imode") == 0)
        {
            switch ((QuickPID::iAwMode)value)
            {
            case QuickPID::iAwMode::iAwCondition:
                label += "CONDITION";
                break;
            case QuickPID::iAwMode::iAwClamp:
                label += "CLAMP";
                break;
            case QuickPID::iAwMode::iAwOff:
                label += "OFF";
                break;
            }
        }
        else if (decPlaces == 0)
        {
            label += String((int)(value)) + unit;
        }
        else
        {
            label += String(value, decPlaces) + unit;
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

void UserInterface::drawLoadingBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percentage)
{
    this->lcd->drawFrame(x, y, width, height);
    uint8_t fillHeight = (height - 4) * percentage / 100;
    this->lcd->drawBox(x + 2, y + height - 2 - fillHeight, width - 4, fillHeight);
}