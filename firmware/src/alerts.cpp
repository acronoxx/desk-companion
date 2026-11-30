#include "alerts.h"
#include "config.h"

enum class AlertState { Off, Blinking, Pending };

// State of the module, private to this file.
static AlertState     state        = AlertState::Off;
static uint32_t       alertStartMs = 0;
static DeviceSettings settings;    // database defaults until the first sync

// Highest PWM duty for PWM_RESOLUTION bits (255 for 8 bits): fully on.
static const uint32_t DUTY_MAX = (1UL << PWM_RESOLUTION) - 1;

static uint32_t percentToDuty(uint8_t percent) {
    return (uint32_t)percent * DUTY_MAX / 100;
}

static void setLed(bool on) {
    bool lit = on && settings.ledEnabled;
    uint32_t duty = lit ? percentToDuty(settings.ledBrightness) : 0;
    for (uint8_t pin : PIN_LEDS) {
        ledcWrite(pin, duty);
    }
}

// The passive buzzer is loudest with a 50 % square wave (half of DUTY_MAX):
// the intensity setting scales the duty from 0 to 50 %, so it sets the volume.
static void setBuzzer(bool on) {
    if (!BUZZER_ENABLED) {
        return; // no buzzer wired: the pin is not attached
    }
    bool beeping = on && settings.vibrationEnabled;
    ledcWrite(PIN_BUZZER, beeping ? percentToDuty(settings.vibrationIntensity) / 2 : 0);
}

void alertsBegin() {
    for (uint8_t pin : PIN_LEDS) {
        if (!ledcAttach(pin, PWM_FREQUENCY_HZ, PWM_RESOLUTION)) {
            Serial.printf("alerts: failed to attach the LED on GPIO %u to PWM\n", pin);
        }
    }
    // Its own frequency: the LEDs' 5 kHz would be a shrill whistle.
    if (BUZZER_ENABLED &&
        !ledcAttach(PIN_BUZZER, BUZZER_FREQUENCY_HZ, PWM_RESOLUTION)) {
        Serial.println("alerts: failed to attach the buzzer to PWM");
    }
    stopAlert();
}

void applyAlertSettings(const DeviceSettings &newSettings) {
    settings = newSettings;
    // Blinking: the next updateAlert() uses them. Steady or off: apply them now.
    if (state == AlertState::Pending) {
        setLed(true);
    } else if (state == AlertState::Off) {
        setLed(false);
        setBuzzer(false);
    }
}

void startAlert() {
    state        = AlertState::Blinking;
    alertStartMs = millis();
    // First half-period is "on", no wait for updateAlert().
    setLed(true);
    setBuzzer(settings.vibrationDuration > 0);
}

void updateAlert() {
    if (state != AlertState::Blinking) {
        return;
    }

    // Unsigned subtraction: still correct when millis() wraps around (~49 days).
    uint32_t elapsed = millis() - alertStartMs;
    if (elapsed >= ALERT_DURATION_MS) {
        showPending();
        return;
    }

    // Even half-periods on, odd ones off. The buzzer beeps with the LED,
    // only during the first vibrationDuration seconds.
    bool on = (elapsed / ALERT_BLINK_MS) % 2 == 0;
    setLed(on);
    setBuzzer(on && elapsed < settings.vibrationDuration * 1000UL);
}

void showPending() {
    state = AlertState::Pending;
    setLed(true);
    setBuzzer(false);
}

void stopAlert() {
    state = AlertState::Off;
    setLed(false);
    setBuzzer(false);
}

bool isAlerting() {
    return state == AlertState::Blinking;
}
