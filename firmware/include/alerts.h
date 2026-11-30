#pragma once
#include <Arduino.h>
#include "types.h"

// LEDs + optional passive buzzer. Never blocking: a task of its own animates them,
// so they keep blinking while loop() waits for the server.
//
// An alert has two phases:
//   blinking : the LEDs blink for ALERT_DURATION_MS, the buzzer beeps with them
//              during the first vibrationDuration seconds (if enabled);
//   pending  : then the LED stays on, until the reminder is done in the app
//              (main.cpp calls stopAlert() after the sync that shows it).
// So even with the sound off, a missed alert stays visible.

// Sets up the pins (PWM), turns everything off and starts the blinking task.
// Call once in setup(), before any other function of this module.
void alertsBegin();

// Uses the settings from the app (brightness, intensity...). Applied right away,
// also to an alert that is running.
void applyAlertSettings(const DeviceSettings &settings);

// Starts an alert: blinking phase, then pending phase by itself.
void startAlert();

// Ends the blinking phase now: LEDs steady on, buzzer off.
// Used when the blinking reminder was done but another one is still pending.
void showPending();

// Stops the alert now (LEDs and buzzer off).
void stopAlert();

// True during the blinking phase only (not while the LED is just steady on).
bool isAlerting();
