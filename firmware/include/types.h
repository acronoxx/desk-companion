#pragma once
#include <Arduino.h>

// A reminder as the device sees it: only what it needs to alert.
struct Reminder {
    char   id[37];      // Unique identifier (uuid: 36 chars + '\0'), copied into the struct
    time_t remindAt;    // When the reminder should alert (UTC, seconds since 1970)
    bool   alerted;     // Whether the reminder has already been alerted
};

// The settings edited in the app (devices.settings, sent by device-sync).
// The initial values are the database defaults (database/schema.sql), used until
// the first sync. led_color is not here: the LEDs have a single color for now.
// The "vibration" settings drive the passive buzzer (intensity = volume).
struct DeviceSettings {
    bool    vibrationEnabled   = true;
    uint8_t vibrationIntensity = 50;  // %, 0 to 100
    uint8_t vibrationDuration  = 2;   // seconds the buzzer beeps when an alert starts
    bool    ledEnabled         = true;
    uint8_t ledBrightness      = 70;  // %, 0 to 100
};
