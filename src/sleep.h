#pragma once

#include "api.h"

// Calculate optimal sleep duration based on departure data.
// Returns seconds to deep sleep before next update.
//
// Strategy (two states):
//   - Within COUNTDOWN_THRESHOLD_MIN of next departure: ACTIVE_UPDATE_SEC (30s)
//   - Otherwise: sleep until COUNTDOWN_THRESHOLD_MIN before next departure
//   - No departures at all: 30 min
int calculateSleepSeconds(const DepartureData& data);
