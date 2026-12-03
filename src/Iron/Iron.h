#ifndef Iron_H
#define Iron_H

#include <Arduino.h>
#include <at24c256.h>
#include <QuickPID.h>

#define ADC_BITS 12
#define ADC_MAX 4095

#define PWM_FREQ 21000
#define PWM_BITS 10
#define PWM_MAX 1023

#define MAX_OUTPUT_PCT 90

#define TEMP_MEASURE_SAMPLES_PER_SECOND 40
#define TEMP_MEASURE_SAMPLES_TIME_MS 1000 / TEMP_MEASURE_SAMPLES_PER_SECOND
#define TEMP_MEASURE_SAMPLES 30
#define TEMP_MEASURE_SETTLE_TIME_US 600

#define PID_SAMPLES_TIME_US TEMP_MEASURE_SAMPLES_TIME_MS * 1000UL

#define HEATER_CHECK_INTERVAL_MS 2000
#define HEATER_CHECK_MIN_TEMP_RIZE 2.0f

#define GENERAL_SETTINGS_COUNT 10
#define PID_SETTINGS_COUNT 6
#define OPAMP_SETTINGS_COUNT 3

#define TIP_COUNT 10

#define CAL_NPOINTS 7
#define CAL_ORDER 3
#define CAL_NCOEFFS CAL_ORDER + 1

#define EEPROM_MAGIC 0xC245A000UL
#define EEPROM_DATA_TYPE_COUNT 6
#define EEPROM_DATA_SETTINGS_COUNT 10

class Iron
{
public:
    enum Status : uint8_t
    {
        STATUS_OFF,
        STATUS_HEATING,
        STATUS_FAULT,
        STATUS_SLEEP
    };

    enum SoundEvent : uint8_t
    {
        SOUND_NONE,
        SOUND_INIT,
        SOUND_TEMP_CHANGE,
        SOUND_TEMP_REACHED,
        SOUND_ERROR,
        SOUND_HEATER_ON,
        SOUND_HEATER_OFF
    };

    enum SettingType : uint8_t
    {
        GENERAL_SETTINGS,
        PID_SETTINGS,
        OPAMP_SETTINGS,
        CAL_SETTINGS
    };

    enum GeneralSettings : uint8_t
    {
        TIP_SET,
        TEMP_PRESET_1_SET,
        TEMP_PRESET_2_SET,
        TEMP_PRESET_3_SET,
        TEMP_SELECT_STEP_SET,
        MAX_OUTPUT_PCT_SET,
        INITIAL_TEMP_SET,
        SLEEP_TEMP_SET,
        STAND_BY_MIN_SET,
        BEEPER_SET
    };

    enum PidSettings : uint8_t
    {
        PID_KP_SET,
        PID_KI_SET,
        PID_KD_SET,
        P_MODE_SET,
        D_MODE_SET,
        I_AW_MODE_SET
    };

    enum OpAmpSettings : uint8_t
    {
        VREF_SET,
        OPAMP_GAIN_SET,
        OPAMP_ZERO_OUTPUT_V_SET
    };

private:
    AT24C256 *eeprom;
    QuickPID *pid;

    uint8_t heaterOutputPin;
    uint8_t heaterTempPin;
    uint8_t beeperPin;

    struct CalPoint
    {
        float mV;
        float tempC;
    };

    struct Setting
    {
        char label[20];
        float min;
        float max;
        float value;
        float step;
        uint8_t decPlaces;
        char unit[10];
    };

    struct StoredData
    {
        uint32_t magic = EEPROM_MAGIC;
        uint32_t saveCount = 0;
        float data[EEPROM_DATA_TYPE_COUNT + TIP_COUNT][EEPROM_DATA_SETTINGS_COUNT];
    };

    struct Configuration
    {
        bool changed = false;

        Iron::Setting generalSettings[GENERAL_SETTINGS_COUNT] = {
            {"Tip Preset", 0, TIP_COUNT - 1, 0, 1, 0, "tip"},
            {"Temp Preset 1", 200.0f, 400.0f, 250.0f, 5.0f, 0, "\u00B0C"},
            {"Temp Preset 2", 200.0f, 400.0f, 300.0f, 5.0f, 0, "\u00B0C"},
            {"Temp Preset 3", 200.0f, 400.0f, 330.0f, 5.0f, 0, "\u00B0C"},
            {"Temp Step", 1.0f, 50.0f, 10.0f, 1.0f, 0, "\u00B0C"},
            {"Max Output", 10.0f, 90.0f, 90.0f, 1.0f, 0, "%"},
            {"Initial Temp", 150.0f, 400.0f, 300.0f, 5.0f, 0, "\u00B0C"},
            {"Sleep Temp", 100.0f, 250.0f, 150.0f, 5.0f, 0, "\u00B0C"},
            {"Turn off after", 1, 30, 5, 1, 0, "'"},
            {"Beeper", 0, 1, 0, 1, 0, "bool"},
        };

        Iron::Setting pidSettings[PID_SETTINGS_COUNT] = {
            {"Kp", 0.0f, 20.0f, 12.0f, 0.1f, 1, ""},
            {"Ki", 0.0f, 20.0f, 10.0f, 0.1f, 1, ""},
            {"Kd", 0.0f, 20.0f, 0.5f, 0.1f, 1, ""},
            {"PMode", 0, 2, 0, 1, 0, "pmode"},
            {"DMode", 0, 1, 1, 1, 0, "dmode"},
            {"IMode", 0, 2, 1, 1, 0, "imode"},
        };

        Iron::Setting opAmpSettings[OPAMP_SETTINGS_COUNT] = {
            {"Vref", 0.0f, 3.3f, 3.285, 0.001f, 3, "V"},
            {"Gain", 100.0f, 300.0f, 214.0f, 0.1f, 1, ""},
            {"ZeroV", 0.0f, 2.0f, 0.001f, 0.001f, 3, "V"},
        };

        Iron::CalPoint calPoints[TIP_COUNT][CAL_NPOINTS] = {
            {
                {1.675f, 100.0f},
                {3.100f, 150.0f},
                {4.250f, 200.0f},
                {5.678f, 250.0f},
                {7.155f, 300.0f},
                {8.535f, 350.0f},
                {9.925f, 400.0f},
            },
            {
                {1.682f, 100.0f},
                {2.994f, 150.0f},
                {4.093f, 200.0f},
                {5.562f, 250.0f},
                {6.923f, 300.0f},
                {8.242f, 350.0f},
                {9.715f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
            {
                {1.400f, 100.0f},
                {1.700f, 150.0f},
                {2.600f, 200.0f},
                {3.600f, 250.0f},
                {4.800f, 300.0f},
                {6.100f, 350.0f},
                {7.700f, 400.0f},
            },
        };
    };

    double coeffs[CAL_NCOEFFS];

    float vRef = 3.3f;
    float opAmpGain = 200.0f;
    float opAmpZeroOutputV = 0.0f;

    uint8_t tip = 0;

    bool invertedOutput = true;
    float heaterOutput = 0.0f;
    float minOutput = 0.0f;
    float maxOutput;

    float targetTemp = 0.0f;
    float wakeTemp = 0.0f;
    bool sleedActive = true;
    bool offTimerActive = false;
    unsigned long offTimerMs = 0;

    bool tempMeasureActive = false;
    unsigned long tempMeasureStart = 0;
    float heaterTemp = 0.0f;
    float heaterTempMV = 0.0f;
    float minTemp;
    float maxTemp;

    bool heaterCheckActive = false;
    unsigned long heaterCheckStart = 0;
    float heaterCheckTemp = 0;

    Status status = STATUS_OFF;
    Configuration configuration;
    StoredData storedData;

    bool resetEEPROM = false;

    void runPID();
    void readTemp();
    void heaterCheck();
    void offTimerCheck();
    void heaterOutputUpdate();
    void heaterOutputOff();
    void calculateOffTimer();
    bool calculateCoeffs();

public:
    Iron(
        uint8_t heaterOutputPin,
        uint8_t heaterTempPin,
        uint8_t beeperPin,
        bool outputReversed);

    static float readVoltage(uint8_t pin, int samples, int settleTimeUs, float vRef);

    void init();
    void init(bool loadSavedSettings);
    void initCal();
    void run();

    void toggle();
    void sleep();
    void wake();
    void off();
    void on();

    void setTip(uint8_t tip);
    uint8_t getTip();

    void setOutputRange(float min, float max);

    Status getStatus();
    void setStatus(Status status);

    void playTone(SoundEvent event);

    unsigned long getOffTimerDiffMs();
    char *getOffTimerDiffText();
    void setSleepActive(bool active);
    bool isOffTimerActive();

    float getHeaterOutput();
    float getHeaterOutputPct();

    float getHeaterTemp();
    float getHeaterTempMV();
    float getHeaterTempPct();

    float getTargetTempPreset(uint8_t preset);
    float getTargetTemp();
    float getTargetTempPct();
    void useTargetTempPreset(uint8_t preset);
    void setTargetTemp(float temp);
    void incTargetTemp();
    void incTargetTemp(float step);
    void decTargetTemp();
    void decTargetTemp(float step);
    void setWakeTemp(float temp);

    void applySettings();
    bool saveSettings();
    void loadSettings();
    void resetSettings();
    Setting getSetting(Iron::SettingType type, uint8_t key);
    void setSetting(Iron::SettingType type, uint8_t key, float value);
    void incSetting(Iron::SettingType type, uint8_t key);
    void decSetting(Iron::SettingType type, uint8_t key);
    CalPoint getCalPoint(uint8_t index);
    void setCalPointMv(uint8_t index, float mv);
    Configuration getConfig();
    StoredData getStoredData();
    static uint8_t getSettingsCountForType(SettingType type);
};
#endif
