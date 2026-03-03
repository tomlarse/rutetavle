#include "sleep.h"
#include "config.h"

int calculateSleepSeconds(const DepartureData& data) {
    if (!data.success || (data.sentrumDepartures.empty() && data.nodelandDepartures.empty())) {
        Serial.println("[SLEEP] No data/departures -> 30 min sleep");
        return 30 * 60;
    }

    // Find closest departure across both directions
    int closestMin = 9999;
    for (const auto& d : data.sentrumDepartures) {
        if (d.minutesLeft >= 0 && d.minutesLeft < closestMin)
            closestMin = d.minutesLeft;
    }
    for (const auto& d : data.nodelandDepartures) {
        if (d.minutesLeft >= 0 && d.minutesLeft < closestMin)
            closestMin = d.minutesLeft;
    }

    if (closestMin == 9999) {
        Serial.println("[SLEEP] No upcoming departures -> 30 min sleep");
        return 30 * 60;
    }

    // Active tracking: departure is within countdown threshold
    if (closestMin <= COUNTDOWN_THRESHOLD_MIN) {
        Serial.printf("[SLEEP] Active tracking (%d min left) -> %ds\n",
            closestMin, ACTIVE_UPDATE_SEC);
        return ACTIVE_UPDATE_SEC;
    }

    // Long sleep: wake up when countdown threshold is reached
    int sleepSec = (closestMin - COUNTDOWN_THRESHOLD_MIN) * 60;
    Serial.printf("[SLEEP] Next departure in %d min -> sleep %ds (%d min, until %d min before)\n",
        closestMin, sleepSec, sleepSec / 60, COUNTDOWN_THRESHOLD_MIN);
    return sleepSec;
}
