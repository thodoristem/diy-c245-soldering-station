#include <Arduino.h>
#include <Iron/Iron.h>
#include <UI/UserInterface.h>
#include <RotaryEncoder.h>
#include <OneButton.h>

#define HEATER_OUPUT_PIN PA8
#define HEATER_TEMP_PIN PB1
#define BEEPER_PIN PA1

#define ENC_BUTTON_PIN PA0
#define ENC_A_PIN PA3
#define ENC_B_PIN PA2
#define ENC_BTN_DEBOUNCE_MS 0
#define ENC_BTN_CLICK_MS 0
#define ENC_BTN_PRESS_MS 0

#define SLEEP_SENSE_PIN PB15
// #define SLEEP_SENSE_PIN PB13
#define SLEEP_DEBOUNCE_MS 50
#define SLEEP_PRESS_MS 1

Iron iron(
    HEATER_OUPUT_PIN,
    HEATER_TEMP_PIN,
    BEEPER_PIN,
    false);

// Creality 12864 OEM LCD Screen + Encoder + Beeper
U8G2_ST7920_128X64_F_SW_SPI lcd(
    U8G2_R0,
    PA5, // Clock / SCLK
    PA7, // Data / SID
    PA4, // Chip select / RS
    U8X8_PIN_NONE);

RotaryEncoder encoder(ENC_A_PIN, ENC_B_PIN, RotaryEncoder::LatchMode::FOUR3);
OneButton encoderButton;
OneButton sleepSense;

UserInterface ui(&iron, &lcd);

void encoderISR()
{
    encoder.tick();
}

void onEncoderPress()
{
    ui.onPress();
}

void onSleepSense()
{
    iron.sleep();
}

void onWakeSense()
{
    iron.wake();
}

void setup()
{
    encoderButton.setup(ENC_BUTTON_PIN, PinMode::INPUT_PULLUP, true);
    encoderButton.setDebounceMs(ENC_BTN_DEBOUNCE_MS);
    encoderButton.setPressMs(ENC_BTN_PRESS_MS);
    encoderButton.setClickMs(ENC_BTN_CLICK_MS);
    encoderButton.attachPress(onEncoderPress);
    attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), encoderISR, PinStatus::CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_B_PIN), encoderISR, PinStatus::CHANGE);

    sleepSense.setup(SLEEP_SENSE_PIN, PinMode::INPUT, true);
    sleepSense.setDebounceMs(SLEEP_DEBOUNCE_MS);
    sleepSense.setPressMs(SLEEP_PRESS_MS);
    sleepSense.attachLongPressStart(onSleepSense);
    sleepSense.attachLongPressStop(onWakeSense);

    ui.init();
    iron.init();
}

void loop()
{
    encoderButton.tick();
    sleepSense.tick();

    switch (encoder.getDirection())
    {
    case RotaryEncoder::Direction::CLOCKWISE:
        ui.onPrev();
        break;
    case RotaryEncoder::Direction::COUNTERCLOCKWISE:
        ui.onNext();
        break;
    case RotaryEncoder::Direction::NOROTATION:
        break;
    }

    ui.run();
    iron.run();
}