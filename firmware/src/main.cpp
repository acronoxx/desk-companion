#include <Arduino.h>
#include <HTTPClient.h> // HTTP_CODE_OK, HTTP_CODE_UNAUTHORIZED
#include "alerts.h"
#include "reminders.h"
#include "sync_client.h"
#include "wifi_connection.h"
#include "secrets.h"
#include "config.h"

bool isPaired = false;
bool hasAskedPairing = false;
uint32_t lastPairingTime = 0;
bool hasSynced = false;
uint32_t lastUpdateTime = 0;
uint32_t lastTimeSyncTime = 0;
char alertingId[sizeof(Reminder::id)] = ""; // id of the reminder the running alert is for

void setup() {
    Serial.begin(115200);
    delay(1000); // Wait for serial to initialize

    alertsBegin(); // LED and motor off from the start

    // Before the Wi-Fi: the setup portal shows the pairing code.
    syncBegin();

    bool isConnected = connectWifi(getPairingCode());
    while (!isConnected) {
        Serial.println("Wi-Fi setup portal timed out, retrying...");
        isConnected = connectWifi(getPairingCode());
    }
    Serial.println("Connected to Wi-Fi");

    bool isSynced = syncTime(NTP_TIMEOUT_MS);
    while(!isSynced) {
        Serial.println("Syncing time with NTP server...");
        delay(1000);
        isSynced = syncTime(NTP_TIMEOUT_MS);
    }
    Serial.println("Time synced with NTP server");
    lastTimeSyncTime = millis();
}

void loop() {
    pairingPortalLoop();

    // Until a user pairs the device: ask device-register every PAIRING_POLL_MS
    // (right away the first time). Meanwhile the access point stays open,
    // so the user can read the pairing code on its page.
    // If the Wi-Fi dropped, it reconnects by itself (setAutoReconnect): just wait.
    if (!isPaired && isWifiConnected() &&
        (!hasAskedPairing || millis() - lastPairingTime >= PAIRING_POLL_MS)) {
        hasAskedPairing = true;
        lastPairingTime = millis();

        bool paired = false;
        if (registerDevice(paired)) {
            if (paired) {
                isPaired = true;
                stopPairingPortal();
                Serial.println("Device paired");
            } else {
                startPairingPortal(getPairingCode());
            }
        } else {
            Serial.println("Failed to register device");
        }
    }

    // Once paired: every SYNC_INTERVAL_MS (and right away the first time),
    // every ALERT_SYNC_INTERVAL_MS while an alert runs.
    uint32_t syncInterval = isAlerting() ? ALERT_SYNC_INTERVAL_MS : SYNC_INTERVAL_MS;
    if (isPaired && isWifiConnected() &&
        (!hasSynced || millis() - lastUpdateTime >= syncInterval)) {
        hasSynced = true;
        lastUpdateTime = millis();

        // Sync time with NTP server, only every TIME_SYNC_INTERVAL_MS (it can block).
        if (millis() - lastTimeSyncTime >= TIME_SYNC_INTERVAL_MS) {
            lastTimeSyncTime = millis();
            bool isSynced = syncTime(NTP_TIMEOUT_MS);
            if (isSynced) {
                Serial.println("Time synced with NTP server");
            } else {
                Serial.println("Failed to sync time with NTP server");
            }
        }

        String body;
        int status = fetchSyncJson(body);
        if (status == HTTP_CODE_OK) {
            // Settings from the app (brightness, vibration...)
            DeviceSettings settings;
            if (parseSettings(body, settings)) {
                applyAlertSettings(settings);
            }

            // Update reminders
            if (updateReminders(body)) {
                Serial.println("Reminders updated");
                printReminders();

                // Tasks done in the app: they are gone from the list,
                // or moved to their next occurrence (recurring).
                time_t now = time(nullptr);
                if (!hasDueReminder(now)) {
                    stopAlert(); // nothing left to do: LED off
                } else if (isAlerting() && !isReminderDue(alertingId, now)) {
                    showPending(); // this one is done, others still wait: LED steady on
                    Serial.printf("Reminder %s done\n", alertingId);
                }
            } else {
                Serial.println("Failed to update reminders");
            }
        } else if (status == HTTP_CODE_UNAUTHORIZED) {
            // The device was deleted in the app: back to pairing. The next
            // device-register creates its row again and opens the pairing portal.
            Serial.println("Device unknown to the server, pairing again");
            isPaired        = false;
            hasAskedPairing = false;
            hasSynced       = false;
            clearReminders();
            stopAlert();
        } else {
            Serial.println("Failed to sync");
        }
    }

    // Alerts: one at a time. When it ends, the next due reminder (if any) starts.
    updateAlert();
    if (!isAlerting()) {
        const Reminder *due = getDueReminder(time(nullptr));
        if (due != nullptr) {
            // Copy the id: the list (and *due) is freed at the next updateReminders().
            strlcpy(alertingId, due->id, sizeof(alertingId));
            markAlerted(alertingId);
            startAlert();
            Serial.printf("Alert started: reminder %s\n", alertingId);
        }
    }
}
