#include "sync_client.h"
#include <new>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "config.h"
#include "root_ca.h"
#include "secrets.h"

// Where the secret and the pairing code are kept in flash (NVS). They survive reboots
// and re-flashing the firmware, but not a full flash erase (pio run -t erase).
static const char *NVS_NAMESPACE = "device";
static const char *NVS_SECRET    = "secret";
static const char *NVS_PAIRING   = "pairing";
static const size_t SECRET_BYTES = 32;
static const uint32_t PAIRING_CODE_RANGE = 1000000; // 6 digits: 000000 to 999999

static String deviceSecret;
static char pairingCode[7]; // 6 digits + '\0'

void syncBegin() {
    WiFi.mode(WIFI_MODE); // radio on: esp_random() needs it to be truly random

    Preferences prefs;
    prefs.begin(NVS_NAMESPACE, false);
    deviceSecret = prefs.getString(NVS_SECRET, "");

    if (deviceSecret.isEmpty()) {
        char hex[SECRET_BYTES * 2 + 1];
        for (size_t i = 0; i < SECRET_BYTES; ++i) {
            snprintf(hex + 2 * i, 3, "%02x", (uint8_t)esp_random());
        }
        deviceSecret = hex;
        prefs.putString(NVS_SECRET, deviceSecret);
        Serial.println("New device secret generated");
    }

    String savedCode = prefs.getString(NVS_PAIRING, "");
    if (savedCode.length() == sizeof(pairingCode) - 1) {
        strlcpy(pairingCode, savedCode.c_str(), sizeof(pairingCode));
    } else {
        // The modulo bias (2^32 is not a multiple of 10^6) is negligible here.
        snprintf(pairingCode, sizeof(pairingCode), "%06lu",
                 (unsigned long)(esp_random() % PAIRING_CODE_RANGE));
        prefs.putString(NVS_PAIRING, pairingCode);
        Serial.println("New pairing code generated");
    }
    prefs.end();

    Serial.print("Device serial: ");
    Serial.println(WiFi.macAddress());
    Serial.print("Pairing code: ");
    Serial.println(pairingCode);
}

const char *getPairingCode() {
    return pairingCode;
}

// Kept between requests, so the connection stays open: opening a new HTTPS one costs
// far more time than the request itself.
// client is declared before http: it must live as long as http uses it.
static WiFiClientSecure client;
static HTTPClient http;

// One request on the shared connection (see deviceRequest).
static int sendOnce(const char *path, bool post, String *body) {
    client.setCACert(ROOT_CA); // checks the server's certificate (see root_ca.h)
    http.setReuse(true);
    http.setTimeout(HTTP_TIMEOUT_MS);
    String url = String(SUPABASE_URL) + path;
    if (!http.begin(client, url)) {
        Serial.printf("%s: invalid URL\n", path);
        return HTTPC_ERROR_CONNECTION_REFUSED;
    }

    http.addHeader("apikey", SUPABASE_PUBLISHABLE_KEY);
    http.addHeader("x-device-serial", WiFi.macAddress());
    http.addHeader("x-device-secret", deviceSecret);
    http.addHeader("x-device-pairing-code", pairingCode);

    int code = post ? http.POST("") : http.GET();
    if (code == HTTP_CODE_OK) {
        if (body != nullptr) {
            *body = http.getString();
        }
    } else if (code < 0) {
        // Connection problem: no answer from the server
        Serial.printf("%s failed: %s\n", path, http.errorToString(code).c_str());
    } else {
        // The server answered with an error (401, 409, 500...): print its message
        Serial.printf("%s failed: HTTP %d %s\n", path, code, http.getString().c_str());
    }

    http.end(); // the connection itself stays open (setReuse)
    if (code < 0) {
        client.stop(); // broken connection: the next request opens a new one
    }
    return code;
}

// Sends a request to an Edge Function with the device headers.
// Returns the HTTP status (negative = connection error, see HTTPClient.h).
// If body is not null and the status is 200, fills it with the response.
static int deviceRequest(const char *path, bool post, String *body) {
    if (WiFi.status() != WL_CONNECTED) {
        return HTTPC_ERROR_NOT_CONNECTED;
    }

    bool reused = client.connected();
    int code = sendOnce(path, post, body);
    // The server closes idle connections: try once more on a new one.
    // Safe to repeat: register and sync give the same result twice.
    if (code < 0 && reused) {
        code = sendOnce(path, post, body);
    }
    return code;
}

bool registerDevice(bool &paired) {
    String body;
    if (deviceRequest(REGISTER_PATH, true, &body) != HTTP_CODE_OK) {
        return false;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);
    if (err) {
        Serial.printf("device-register: invalid JSON (%s)\n", err.c_str());
        return false;
    }
    paired = doc["paired"] | false;
    return true;
}

int fetchSyncJson(String &body) {
    return deviceRequest(SYNC_PATH, false, &body);
}

// Clamps a JSON number to 0..max, keeps `current` if the key is missing or not a number.
static uint8_t readClamped(JsonVariantConst value, uint8_t current, uint8_t max) {
    if (!value.is<int>()) {
        return current;
    }
    return (uint8_t)constrain(value.as<int>(), 0, (int)max);
}

bool parseSettings(const String &json, DeviceSettings &settings) {
    JsonDocument filter;
    filter["settings"] = true;

    JsonDocument doc;
    DeserializationError err =
        deserializeJson(doc, json, DeserializationOption::Filter(filter));
    if (err) {
        Serial.printf("device-sync: invalid JSON (%s)\n", err.c_str());
        return false;
    }

    JsonObjectConst s = doc["settings"];
    if (s.isNull()) {
        Serial.println("device-sync: no \"settings\" field");
        return false;
    }

    settings.vibrationEnabled   = s["vibration_enabled"] | settings.vibrationEnabled;
    settings.vibrationIntensity = readClamped(s["vibration_intensity"], settings.vibrationIntensity, 100);
    // Can't vibrate longer than the blinking phase it belongs to.
    settings.vibrationDuration  = readClamped(s["vibration_duration"], settings.vibrationDuration,
                                              ALERT_DURATION_MS / 1000);
    settings.ledEnabled         = s["led_enabled"] | settings.ledEnabled;
    settings.ledBrightness      = readClamped(s["led_brightness"], settings.ledBrightness, 100);
    return true;
}

Reminder *parseReminders(const String &json) {
    // Only keep the fields the device needs
    JsonDocument filter;
    filter["reminders"][0]["id"]        = true;
    filter["reminders"][0]["remind_at"] = true;

    JsonDocument doc;
    DeserializationError err =
        deserializeJson(doc, json, DeserializationOption::Filter(filter));
    if (err) {
        Serial.printf("device-sync: invalid JSON (%s)\n", err.c_str());
        return nullptr;
    }

    JsonArray arr = doc["reminders"];
    if (arr.isNull()) {
        Serial.println("device-sync: no \"reminders\" field");
        return nullptr;
    }

    size_t count = arr.size();
    if (count > MAX_REMINDERS) {
        count = MAX_REMINDERS;
    }

    // +1 for the terminator. nothrow: returns nullptr instead of crashing if RAM is full.
    Reminder *list = new (std::nothrow) Reminder[count + 1];
    if (list == nullptr) {
        return nullptr;
    }

    size_t i = 0;
    for (JsonObject item : arr) {
        if (i >= count) {
            break;
        }
        const char *id = item["id"] | "";
        if (id[0] == '\0') {
            continue; // skip an entry without id
        }
        strlcpy(list[i].id, id, sizeof(list[i].id));
        list[i].remindAt = item["remind_at"].as<time_t>();
        list[i].alerted  = false;
        ++i;
    }
    list[i].id[0] = '\0';

    return list;
}
