#pragma once

// ============================================================
// rutetavle - Configuration
// ============================================================

// --- WiFi ---
// Credentials are in secrets.h (git-ignored). Copy secrets.example.h to secrets.h.
#include "secrets.h"

// --- Entur API ---
#define ENTUR_API_URL    "api.entur.io"
#define ENTUR_API_PATH   "/journey-planner/v3/graphql"
#define ENTUR_CLIENT_ID  "tominge-rutetavle"
#define STOP_PLACE_ID    "NSR:StopPlace:23874"  // Løvollvegen, Kristiansand

// Quay IDs for direction grouping
#define QUAY_SENTRUM     "NSR:Quay:41462"   // Kristiansand / Høllen
#define QUAY_NODELAND    "NSR:Quay:105240"  // Nodelandsheia / Hortemo

// --- E-ink Display Pin Mapping ---
// Waveshare Universal e-Paper ESP32 Driver Board (hardwired)
#define EPD_BUSY  25
#define EPD_RST   26
#define EPD_DC    27
#define EPD_CS    15
#define EPD_CLK   13
#define EPD_DIN   14

// --- Display Dimensions ---
#define DISPLAY_WIDTH   800
#define DISPLAY_HEIGHT  480

// --- Sleep Strategy ---
// Two states: active tracking (within threshold) or long sleep (until threshold)
#define ACTIVE_UPDATE_SEC        30    // Update interval when within COUNTDOWN_THRESHOLD_MIN

// --- Display Settings ---
#define MAX_DEPARTURES_PER_COL   7     // Max rows per column
#define COUNTDOWN_THRESHOLD_MIN  15    // Switch from clock to "X min" display
#define MIN_FULL_REFRESH_SEC     180   // Long sleep threshold: full refresh before sleep >= this

// --- NTP ---
#define NTP_SERVER    "pool.ntp.org"
#define GMT_OFFSET    3600        // CET = UTC+1 (seconds)
#define DST_OFFSET    3600        // CEST = UTC+2 in summer (seconds)
