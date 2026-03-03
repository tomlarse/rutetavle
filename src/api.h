#pragma once

#include <Arduino.h>
#include <vector>

struct Departure {
    String expectedTime;    // "14:55" (HH:MM)
    String aimedTime;       // "14:50" (if different = delayed)
    int minutesLeft;        // minutes until departure
    String lineNumber;      // "45"
    String destination;     // "Kristiansand"
    String quayId;          // "NSR:Quay:41462"
    bool realtime;          // live tracking available
};

struct DepartureData {
    String stopName;
    std::vector<Departure> sentrumDepartures;   // Quay 41462: towards city
    std::vector<Departure> nodelandDepartures;  // Quay 105240: away from city
    bool success;
};

// Fetch departures from Entur API and split by quay/direction
DepartureData fetchDepartures();
