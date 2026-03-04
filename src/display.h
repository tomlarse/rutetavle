#pragma once

#include <stdint.h>
#include "api.h"

// Accent color constants for displayRender (avoid exposing GxEPD2 types to main)
static const uint16_t ACCENT_RED   = 0xF800;  // GxEPD_RED
static const uint16_t ACCENT_BLACK = 0x0000;  // GxEPD_BLACK

// Initialize the e-ink display hardware
// initial=true does a full clear (first boot), false skips it (deep sleep wakeup)
void displayInit(bool initial = true);

// Render the departure board — full refresh using tri-color OTP waveform (~22s).
// The OTP waveform drives all three pigment types (white, black, red), so it can
// properly clear red residue from a previous tri-color refresh.
//
// accentColor=GxEPD_RED:  Show red badges (pretty idle display before long sleep)
// accentColor=GxEPD_BLACK: All-black content, but the tri-color waveform still runs,
//   physically clearing any red pigment on the panel.  Use as transition from
//   tri-color → BW to establish a clean state for subsequent fast BW updates.
void displayRender(const DepartureData& data, uint16_t accentColor);

// Render the departure board — B/W two-pass differential refresh (~2.8s)
// Uses GxEPD2's custom LUTs (refresh_bw) for fast BW-only updates.
// Phase 1 writes new content to DTM1 and refreshes.
// Phase 2 copies content to both DTM1 and DTM2 for next differential.
// Only call after the display is in a clean BW state (no red residue).
void displayRenderBW(const DepartureData& data);

// Show an error/status message on the display (full screen)
void displayShowMessage(const char* title, const char* message);

// Show a compact error badge in the top-right corner (partial BW update).
// Preserves existing screen content — only updates the badge area.
void displayShowErrorOverlay(const char* errorText);
