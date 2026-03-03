// ============================================================
// rutetavle - E-ink Departure Board
// ============================================================
// Løvollvegen, Kristiansand - Real-time bus departures
// ESP32 + Waveshare 7.5" tri-color e-ink
//
// Flow: Boot -> WiFi -> NTP -> Entur API -> Render -> Deep Sleep
// ============================================================

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include "config.h"
#include "api.h"
#include "display.h"
#include "sleep.h"

// Track boot count across deep sleep cycles (stored in RTC memory)
RTC_DATA_ATTR int bootCount = 0;

bool connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        attempts++;
    }
    return WiFi.status() == WL_CONNECTED;
}

bool syncTime() {
    configTime(GMT_OFFSET, DST_OFFSET, NTP_SERVER);
    struct tm timeinfo;
    int attempts = 0;
    while (!getLocalTime(&timeinfo) && attempts < 10) {
        delay(500);
        attempts++;
    }
    return attempts < 10;
}

void enterDeepSleep(int seconds) {
    // Clamp to reasonable range: 10 seconds to 8 hours
    seconds = max(10, min(seconds, 8 * 3600));

    Serial.printf("[MAIN] Deep sleep for %d seconds (%d min)\n", seconds, seconds / 60);
    Serial.flush();

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
    esp_deep_sleep_start();
}

void setup() {
    Serial.begin(115200);
    bootCount++;

    // Turn off LED
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);

    Serial.printf("\n[MAIN] Boot #%d (wake reason: %d)\n", bootCount, esp_sleep_get_wakeup_cause());

    // Initialize display — skip initial full clear on deep sleep wakeup
    // (first boot does full clear to reset pigment state)
    displayInit(bootCount <= 1);

    // Connect WiFi
    Serial.println("[MAIN] Connecting WiFi...");
    if (!connectWiFi()) {
        Serial.println("[MAIN] WiFi failed!");
        displayShowMessage("WiFi feil", "Kunne ikke koble til. Prover igjen om 2 min.");
        enterDeepSleep(120);
        return;
    }
    Serial.printf("[MAIN] WiFi OK (IP: %s, RSSI: %d)\n",
        WiFi.localIP().toString().c_str(), WiFi.RSSI());

    // Sync time
    if (!syncTime()) {
        Serial.println("[MAIN] NTP sync failed!");
        displayShowMessage("Tidsfeil", "Kunne ikke synke klokke. Prover igjen om 2 min.");
        enterDeepSleep(120);
        return;
    }

    struct tm timeinfo;
    getLocalTime(&timeinfo);
    Serial.printf("[MAIN] Time: %02d:%02d:%02d\n",
        timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);

    // Fetch departures
    Serial.println("[MAIN] Fetching departures...");
    DepartureData data = fetchDepartures();

    if (!data.success) {
        displayShowMessage("API-feil", "Kunne ikke hente avganger. Prover igjen om 2 min.");
        enterDeepSleep(120);
        return;
    }

    // Render to display
    Serial.println("[MAIN] Rendering...");
    displayRender(data);

    // Calculate sleep time and go to deep sleep
    int sleepSeconds = calculateSleepSeconds(data);
    enterDeepSleep(sleepSeconds);
}

void loop() {
    // Never reached - ESP32 reboots from deep sleep
}
