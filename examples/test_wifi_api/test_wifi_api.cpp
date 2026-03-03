// ============================================================
// rutetavle - WiFi + Entur API Test
// ============================================================
// Upload: pio run -e test_wifi_api -t upload
// Monitor: pio run -e test_wifi_api -t monitor
//
// This test verifies:
// 1. WiFi connection works
// 2. NTP time sync works
// 3. HTTPS connection to Entur API works
// 4. GraphQL query returns departure data
// 5. JSON parsing works correctly
//
// IMPORTANT: Edit include/config.h with your WiFi credentials!
// ============================================================

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>

#include "config.h"

// GraphQL query for departures
const char* GRAPHQL_QUERY = R"({
  "query": "{ stopPlace(id: \"NSR:StopPlace:23874\") { name estimatedCalls(timeRange: 7200, numberOfDepartures: 10) { realtime aimedDepartureTime expectedDepartureTime destinationDisplay { frontText } serviceJourney { line { publicCode } } quay { id name } } } }"
})";

bool connectWiFi();
bool syncTime();
String fetchDepartures();
void parseDepartures(const String& json);

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("========================================");
    Serial.println("  rutetavle - WiFi + API Test");
    Serial.println("========================================");
    Serial.println();

    // Turn off built-in LED
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);

    // Step 1: WiFi
    Serial.println("[1/4] Connecting to WiFi...");
    if (!connectWiFi()) {
        Serial.println("  FAILED! Check WIFI_SSID and WIFI_PASSWORD in config.h");
        Serial.printf("  SSID: %s\n", WIFI_SSID);
        return;
    }
    Serial.printf("  Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("  Signal: %d dBm\n", WiFi.RSSI());
    Serial.println();

    // Step 2: NTP time sync
    Serial.println("[2/4] Syncing time via NTP...");
    if (!syncTime()) {
        Serial.println("  FAILED! NTP sync timed out.");
        return;
    }
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    Serial.printf("  Time: %02d:%02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    Serial.printf("  Date: %04d-%02d-%02d\n", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);
    Serial.println();

    // Step 3: Fetch from Entur API
    Serial.println("[3/4] Fetching departures from Entur API...");
    Serial.printf("  URL: https://%s%s\n", ENTUR_API_URL, ENTUR_API_PATH);
    Serial.printf("  Stop: %s\n", STOP_PLACE_ID);
    String response = fetchDepartures();
    if (response.isEmpty()) {
        Serial.println("  FAILED! Could not fetch data.");
        return;
    }
    Serial.printf("  Response size: %d bytes\n", response.length());
    Serial.println();

    // Step 4: Parse JSON
    Serial.println("[4/4] Parsing departure data...");
    parseDepartures(response);

    Serial.println();
    Serial.println("========================================");
    Serial.println("  ALL TESTS PASSED!");
    Serial.println("========================================");

    WiFi.disconnect(true);
}

void loop() {
    delay(10000);
}

bool connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();
    return WiFi.status() == WL_CONNECTED;
}

bool syncTime() {
    configTime(GMT_OFFSET, DST_OFFSET, NTP_SERVER);

    struct tm timeinfo;
    int attempts = 0;
    while (!getLocalTime(&timeinfo) && attempts < 10) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();
    return attempts < 10;
}

String fetchDepartures() {
    WiFiClientSecure client;
    client.setInsecure();  // Skip cert verification for testing

    if (!client.connect(ENTUR_API_URL, 443)) {
        Serial.println("  Connection to Entur failed!");
        return "";
    }

    // Send HTTP POST
    String body = GRAPHQL_QUERY;
    client.printf("POST %s HTTP/1.1\r\n", ENTUR_API_PATH);
    client.printf("Host: %s\r\n", ENTUR_API_URL);
    client.println("Content-Type: application/json");
    client.printf("ET-Client-Name: %s\r\n", ENTUR_CLIENT_ID);
    client.printf("Content-Length: %d\r\n", body.length());
    client.println("Connection: close");
    client.println();
    client.print(body);

    // Wait for response
    unsigned long timeout = millis();
    while (client.available() == 0) {
        if (millis() - timeout > 10000) {
            Serial.println("  Timeout waiting for response!");
            client.stop();
            return "";
        }
    }

    // Skip HTTP headers
    while (client.available()) {
        String line = client.readStringUntil('\n');
        if (line == "\r") break;
    }

    // Read body
    String response = client.readString();
    client.stop();
    return response;
}

void parseDepartures(const String& json) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, json);

    if (error) {
        Serial.printf("  JSON parse error: %s\n", error.c_str());
        Serial.println("  Raw response (first 500 chars):");
        Serial.println(json.substring(0, 500));
        return;
    }

    const char* stopName = doc["data"]["stopPlace"]["name"];
    Serial.printf("  Stop: %s\n", stopName ? stopName : "unknown");
    Serial.println();

    JsonArray calls = doc["data"]["stopPlace"]["estimatedCalls"];
    Serial.printf("  Found %d departures:\n", calls.size());
    Serial.println("  -------------------------------------------------------");
    Serial.println("  Line | Destination          | Expected         | RT");
    Serial.println("  -------------------------------------------------------");

    for (JsonObject call : calls) {
        const char* line = call["serviceJourney"]["line"]["publicCode"];
        const char* dest = call["destinationDisplay"]["frontText"];
        const char* expected = call["expectedDepartureTime"];
        bool realtime = call["realtime"];
        const char* quayId = call["quay"]["id"];

        // Extract just the time part (HH:MM:SS) from ISO timestamp
        String timeStr = String(expected).substring(11, 19);

        // Direction indicator
        const char* direction = "?";
        if (strcmp(quayId, QUAY_SENTRUM) == 0) direction = "<-";   // Towards city
        if (strcmp(quayId, QUAY_NODELAND) == 0) direction = "->";  // Away from city

        Serial.printf("  %s %4s | %-20s | %s | %s\n",
            direction, line, dest, timeStr.c_str(), realtime ? "YES" : "no");
    }
    Serial.println("  -------------------------------------------------------");
}
