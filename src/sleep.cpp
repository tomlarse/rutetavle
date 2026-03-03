#include "sleep.h"
#include "config.h"

static int findClosestDeparture(const std::vector<Departure>& deps) {
    int closest = 9999;
    for (const auto& d : deps) {
        if (d.minutesLeft >= 0 && d.minutesLeft < closest) {
            closest = d.minutesLeft;
        }
    }
    return closest;
}

static bool hasDelays(const std::vector<Departure>& deps) {
    for (const auto& d : deps) {
        if (d.expectedTime != d.aimedTime) return true;
    }
    return false;
}

static bool hasRealtime(const std::vector<Departure>& deps) {
    for (const auto& d : deps) {
        if (d.realtime) return true;
    }
    return false;
}

int calculateSleepSeconds(const DepartureData& data) {
    if (!data.success || (data.sentrumDepartures.empty() && data.nodelandDepartures.empty())) {
        Serial.println("[SLEEP] No data/departures -> 30 min sleep");
        return 30 * 60;
    }

    int closestA = findClosestDeparture(data.sentrumDepartures);
    int closestB = findClosestDeparture(data.nodelandDepartures);
    int closest = min(closestA, closestB);

    bool delays = hasDelays(data.sentrumDepartures) || hasDelays(data.nodelandDepartures);
    bool realtime = hasRealtime(data.sentrumDepartures) || hasRealtime(data.nodelandDepartures);

    // Delay detected: update more frequently to track changes
    if (delays) {
        Serial.printf("[SLEEP] Delay detected -> %ds\n", UPDATE_DELAY_DETECTED);
        return UPDATE_DELAY_DETECTED;
    }

    if (realtime) {
        if (closest <= COUNTDOWN_THRESHOLD_MIN) {
            Serial.printf("[SLEEP] RT + close (%d min) -> %ds\n", closest, UPDATE_REALTIME_CLOSE);
            return UPDATE_REALTIME_CLOSE;
        } else if (closest < 60) {
            Serial.printf("[SLEEP] RT + medium (%d min) -> %ds\n", closest, UPDATE_REALTIME_MEDIUM);
            return UPDATE_REALTIME_MEDIUM;
        } else {
            int sleepUntil = (closest - 15) * 60;
            Serial.printf("[SLEEP] RT + far (%d min) -> %ds (until 15 min before)\n", closest, sleepUntil);
            return sleepUntil;
        }
    } else {
        if (closest < 45) {
            Serial.printf("[SLEEP] Planned + close (%d min) -> %ds\n", closest, UPDATE_PLANNED_CLOSE);
            return UPDATE_PLANNED_CLOSE;
        } else {
            int sleepUntil = (closest - 15) * 60;
            Serial.printf("[SLEEP] Planned + far (%d min) -> %ds (until 15 min before)\n", closest, sleepUntil);
            return sleepUntil;
        }
    }
}
