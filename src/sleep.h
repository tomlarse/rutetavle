#pragma once

#include "api.h"

// Calculate optimal sleep duration based on departure data.
// Returns seconds to deep sleep before next update.
//
// Strategy:
//   - Realtime + close (< 15 min): 30s (countdown mode)
//   - Realtime + medium (15-60 min): 5 min
//   - Realtime + far (> 60 min): sleep until 15 min before
//   - No realtime + close (< 45 min): 5 min
//   - No realtime + far (> 45 min): sleep until 15 min before
//   - Delay detected: 2 min (track changes)
//   - No departures at all: 30 min
int calculateSleepSeconds(const DepartureData& data);
