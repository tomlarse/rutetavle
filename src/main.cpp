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

// Persistent state across deep sleep cycles (stored in RTC memory)
RTC_DATA_ATTR int bootCount = 0;
RTC_DATA_ATTR char prevFirstA[6] = "";  // aimed time of first departure, col A
RTC_DATA_ATTR char prevFirstB[6] = "";  // aimed time of first departure, col B
RTC_DATA_ATTR bool prevBootWasError = false;  // force full refresh after error screen
RTC_DATA_ATTR bool prevWasFullRefresh = true; // reserved for future use
RTC_DATA_ATTR bool hasRenderedContent = false; // true after first successful render (this power cycle)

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
        if (hasRenderedContent) {
            displayShowErrorOverlay("WiFi-feil");
        } else {
            displayShowMessage("WiFi feil", "Kunne ikke koble til. Prover igjen om 2 min.");
        }
        prevBootWasError = true;
        enterDeepSleep(120);
        return;
    }
    Serial.printf("[MAIN] WiFi OK (IP: %s, RSSI: %d)\n",
        WiFi.localIP().toString().c_str(), WiFi.RSSI());

    // Sync time
    if (!syncTime()) {
        Serial.println("[MAIN] NTP sync failed!");
        if (hasRenderedContent) {
            displayShowErrorOverlay("Tidsfeil");
        } else {
            displayShowMessage("Tidsfeil", "Kunne ikke synke klokke. Prover igjen om 2 min.");
        }
        prevBootWasError = true;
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
        if (hasRenderedContent) {
            displayShowErrorOverlay("API-feil");
        } else {
            displayShowMessage("API-feil", "Kunne ikke hente avganger. Prover igjen om 2 min.");
        }
        prevBootWasError = true;
        enterDeepSleep(120);
        return;
    }

    // Calculate sleep time first — needed to decide refresh mode
    int sleepSeconds = calculateSleepSeconds(data);

    // Detect if departure list shifted (bus departed → red badge ghosts need clearing)
    const char* firstA = data.sentrumDepartures.empty() ? "" : data.sentrumDepartures[0].aimedTime.c_str();
    const char* firstB = data.nodelandDepartures.empty() ? "" : data.nodelandDepartures[0].aimedTime.c_str();
    bool listChanged = (strcmp(firstA, prevFirstA) != 0) || (strcmp(firstB, prevFirstB) != 0);
    strncpy(prevFirstA, firstA, sizeof(prevFirstA) - 1);
    strncpy(prevFirstB, firstB, sizeof(prevFirstB) - 1);

    // Render to display — two refresh modes:
    //
    // FULL TRI-COLOR (~22s): Red badges, drives all three pigment types via OTP
    //   waveform. Clears red ghosts from old badge positions. Use on first boot,
    //   before long sleep, after errors, and when list changes (badge positions shift).
    //   After the tri-color refresh, displayRender() seeds DTM2 with BW content
    //   so the next BW differential has a correct comparison baseline.
    //
    // FAST BW DIFFERENTIAL (~2.8s): Custom LUT refresh, only drives changed pixels.
    //   Badges drawn black; red pigment from the last tri-color persists underneath
    //   (dark reddish-black appearance). refresh_bw compares DTM1 (new) vs DTM2
    //   (previous frame from Phase 2 of the last nextPageBW cycle).
    bool longSleep = (sleepSeconds >= MIN_FULL_REFRESH_SEC);
    bool fullRefresh = (bootCount <= 1) || longSleep || listChanged || prevBootWasError;
    prevBootWasError = false;

    if (fullRefresh) {
        Serial.printf("[MAIN] Rendering (FULL TRI-COLOR, sleep: %ds%s)...\n",
            sleepSeconds, listChanged ? ", list changed" : "");
        displayRender(data, ACCENT_RED);
    } else {
        Serial.printf("[MAIN] Rendering (BW DIFF, sleep: %ds)...\n", sleepSeconds);
        displayRenderBW(data);
    }

    hasRenderedContent = true;
    enterDeepSleep(sleepSeconds);
}

void loop() {
    // Never reached - ESP32 reboots from deep sleep
}
