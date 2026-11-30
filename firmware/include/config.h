#pragma once
#include <Arduino.h>
#include <WiFi.h>  // for WiFiMode / WIFI_STA

// Network configuration
constexpr wifi_mode_t WIFI_MODE = WIFI_STA;

// Wi-Fi setup portal (WiFiManager)
constexpr const char *AP_NAME_PREFIX   = "DeskCompanion-";
constexpr uint16_t    PORTAL_TIMEOUT_S = 180;

// Max time to wait for the Wi-Fi connection, in milliseconds.
constexpr uint32_t WIFI_TIMEOUT_MS = 20000;

// Max time to wait for the NTP server to answer, in milliseconds.
constexpr uint32_t NTP_TIMEOUT_MS = 30000;

// Any Unix time before this means the clock hasn't been set by NTP yet
// (the ESP32 starts at 0 = 1970 on every boot). 1788220800 = 2026-09-01 00:00 UTC.
constexpr time_t MIN_VALID_TIME = 1788220800;

constexpr const char *NTP_SERVER_1 = "162.159.200.1";
constexpr const char *NTP_SERVER_2 = "time.nist.gov";

// Alerts configuration
// The LEDs all do the same thing (blink together, same brightness). Add or remove pins here.
// GPIO 2 is also the built-in LED on most ESP32 DevKits.
constexpr uint8_t  PIN_LEDS[]        = {2, 4};
// Passive buzzer: it has no oscillator of its own, the ESP32 makes the sound with a square
// wave at BUZZER_FREQUENCY_HZ. Driven by the "vibration" settings of the app
// (on/off, intensity = volume, duration = how long it beeps).
constexpr uint8_t  PIN_BUZZER          = 5;
constexpr bool     BUZZER_ENABLED      = false; // false if no buzzer is wired (pin left alone)
// The note it plays. Most small passive buzzers are loudest around 2-4 kHz.
constexpr uint32_t BUZZER_FREQUENCY_HZ = 2700;
constexpr uint32_t ALERT_DURATION_MS   = 30000; // blinking phase of an alert, then the LED stays on
constexpr uint32_t ALERT_BLINK_MS      = 300;   // LED on/off half-period during an alert (and beeps)
constexpr uint32_t PWM_FREQUENCY_HZ    = 5000;  // LEDs: fast enough to see no flicker
constexpr uint8_t  PWM_RESOLUTION      = 8;     // bits: duty from 0 to 255

// Sync configuration
// Short for a quick reaction to the app. The price: battery, and Edge Function calls
// (every 5 s, about 520 000 per month for one device that stays on: watch the Supabase quota).
constexpr uint32_t SYNC_INTERVAL_MS = 5000;  // how often the device asks for its reminders
// Faster sync while an alert runs, so a reminder marked as done in the app stops it
// almost at once. Set it to SYNC_INTERVAL_MS to turn it off.
constexpr uint32_t ALERT_SYNC_INTERVAL_MS = 2000;
// How often the clock is set again from NTP. The ESP32 clock drifts slowly:
// once an hour is plenty, and an NTP request can block up to NTP_TIMEOUT_MS.
constexpr uint32_t TIME_SYNC_INTERVAL_MS  = 3600000; // 1 hour
constexpr uint32_t PAIRING_POLL_MS  = 2000;  // how often an unpaired device asks if it was paired
constexpr uint16_t HTTP_TIMEOUT_MS  = 5000;  // max wait for the server's answer
constexpr size_t   MAX_REMINDERS    = 20;    // reminders kept in RAM

// Edge Function paths
constexpr const char *REGISTER_PATH = "/functions/v1/device-register";
constexpr const char *SYNC_PATH     = "/functions/v1/device-sync";