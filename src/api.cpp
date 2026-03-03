#include "api.h"
#include "config.h"

#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>

static const char* GRAPHQL_QUERY = R"({
  "query": "{ stopPlace(id: \"NSR:StopPlace:23874\") { name estimatedCalls(timeRange: 21600, numberOfDepartures: 20) { realtime aimedDepartureTime expectedDepartureTime destinationDisplay { frontText } serviceJourney { line { publicCode } } quay { id name } } } }"
})";

// Parse ISO 8601 timestamp to "HH:MM" string
static String extractTime(const char* isoTime) {
    // Format: "2026-02-23T08:55:00+01:00"
    if (!isoTime || strlen(isoTime) < 16) return "??:??";
    char buf[6];
    buf[0] = isoTime[11];
    buf[1] = isoTime[12];
    buf[2] = ':';
    buf[3] = isoTime[14];
    buf[4] = isoTime[15];
    buf[5] = '\0';
    return String(buf);
}

// Calculate minutes from now until ISO timestamp
static int minutesUntil(const char* isoTime) {
    if (!isoTime || strlen(isoTime) < 19) return -1;

    struct tm departure = {};
    // Parse "2026-02-23T08:55:00+01:00"
    sscanf(isoTime, "%d-%d-%dT%d:%d:%d",
        &departure.tm_year, &departure.tm_mon, &departure.tm_mday,
        &departure.tm_hour, &departure.tm_min, &departure.tm_sec);
    departure.tm_year -= 1900;
    departure.tm_mon -= 1;

    time_t depTime = mktime(&departure);
    time_t now;
    time(&now);

    // mktime interprets as local time, which matches our NTP+timezone config
    double diff = difftime(depTime, now);
    return (int)(diff / 60.0);
}

DepartureData fetchDepartures() {
    DepartureData data;
    data.success = false;

    WiFiClientSecure client;
    client.setInsecure();  // TODO: Add Entur root CA cert for production

    if (!client.connect(ENTUR_API_URL, 443)) {
        Serial.println("[API] Connection failed");
        return data;
    }

    // Send POST request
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
            Serial.println("[API] Timeout");
            client.stop();
            return data;
        }
    }

    // Skip HTTP headers
    while (client.available()) {
        String line = client.readStringUntil('\n');
        if (line == "\r") break;
    }

    // Read response body
    String response = client.readString();
    client.stop();

    // Parse JSON
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, response);
    if (error) {
        Serial.printf("[API] JSON error: %s\n", error.c_str());
        return data;
    }

    const char* stopName = doc["data"]["stopPlace"]["name"];
    data.stopName = stopName ? stopName : "Løvollvegen";

    JsonArray calls = doc["data"]["stopPlace"]["estimatedCalls"];
    Serial.printf("[API] Got %d departures\n", calls.size());

    for (JsonObject call : calls) {
        Departure dep;
        dep.lineNumber = (const char*)call["serviceJourney"]["line"]["publicCode"];
        dep.destination = (const char*)call["destinationDisplay"]["frontText"];
        dep.quayId = (const char*)call["quay"]["id"];
        dep.realtime = call["realtime"];

        const char* expected = call["expectedDepartureTime"];
        const char* aimed = call["aimedDepartureTime"];

        dep.expectedTime = extractTime(expected);
        dep.aimedTime = extractTime(aimed);
        dep.minutesLeft = minutesUntil(expected);

        // Skip departures that have already left
        if (dep.minutesLeft < 0) continue;

        // Route to correct column based on quay
        if (dep.quayId == QUAY_SENTRUM) {
            if (data.sentrumDepartures.size() < MAX_DEPARTURES_PER_COL) {
                data.sentrumDepartures.push_back(dep);
            }
        } else if (dep.quayId == QUAY_NODELAND) {
            if (data.nodelandDepartures.size() < MAX_DEPARTURES_PER_COL) {
                data.nodelandDepartures.push_back(dep);
            }
        }
    }

    data.success = true;
    Serial.printf("[API] Sentrum: %d, Nodeland: %d departures\n",
        data.sentrumDepartures.size(), data.nodelandDepartures.size());
    return data;
}
