#include "alerts.h"
#include "config.h"

enum class AlertState { Off, Blinking, Pending };

// State of the module, private to this file.
static AlertState     state        = AlertState::Off;
static uint32_t       alertStartMs = 0;
static DeviceSettings settings;    // database defaults until the first sync

// The blinking runs in its own task, so it goes on while loop() waits for the server.
// The state above is shared by both: every access takes this mutex first.
// Recursive: updateAlert() calls showPending(), which takes it again.
static SemaphoreHandle_t mutex = nullptr;
static const uint32_t ALERT_TASK_PERIOD_MS = 10;

struct Lock {
    Lock()  { xSemaphoreTakeRecursive(mutex, portMAX_DELAY); }
    ~Lock() { xSemaphoreGiveRecursive(mutex); }
};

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

static void updateAlert(); // defined below

static void alertTask(void *) {
    for (;;) {
        updateAlert();
        vTaskDelay(pdMS_TO_TICKS(ALERT_TASK_PERIOD_MS));
    }
}

void alertsBegin() {
    mutex = xSemaphoreCreateRecursiveMutex();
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
    // Priority 2, above loop() (1): the network work can't delay the blinking.
    if (xTaskCreate(alertTask, "alerts", 3072, nullptr, 2, nullptr) != pdPASS) {
        Serial.println("alerts: failed to start the blinking task");
    }
}

void applyAlertSettings(const DeviceSettings &newSettings) {
    Lock lock;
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
    Lock lock;
    state       = AlertState::Blinking;
    alertStartMs = millis();
    // First half-period is "on", no wait for updateAlert().
    setLed(true);
    setBuzzer(settings.vibrationDuration > 0);
}

// Called by the alert task: blinks the LED and moves to the pending phase when its time is up.
static void updateAlert() {
    Lock lock;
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
    Lock lock;
    state = AlertState::Pending;
    setLed(true);
    setBuzzer(false);
}

void stopAlert() {
    Lock lock;
    state = AlertState::Off;
    setLed(false);
    setBuzzer(false);
}

bool isAlerting() {
    Lock lock;
    return state == AlertState::Blinking;
}
