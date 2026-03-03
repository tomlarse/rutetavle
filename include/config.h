#pragma once

// ============================================================
// rutetavle - Configuration
// ============================================================

// --- WiFi ---
// TODO: Change these to your network credentials
#define WIFI_SSID     "your-wifi-ssid"
#define WIFI_PASSWORD "your-wifi-password"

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

// --- Update Intervals (seconds) ---
// Smart sleep: update frequency based on time to next departure
#define UPDATE_REALTIME_CLOSE    30    // < 15 min, realtime available
#define UPDATE_REALTIME_MEDIUM   300   // 15-60 min, realtime available
#define UPDATE_PLANNED_CLOSE     300   // < 45 min, no realtime
#define UPDATE_DELAY_DETECTED    120   // delay detected (aimed != expected)

// --- Display Settings ---
#define MAX_DEPARTURES_PER_COL   7     // Max rows per column
#define COUNTDOWN_THRESHOLD_MIN  15    // Switch from clock to "X min" display

// --- NTP ---
#define NTP_SERVER    "pool.ntp.org"
#define GMT_OFFSET    3600        // CET = UTC+1 (seconds)
#define DST_OFFSET    3600        // CEST = UTC+2 in summer (seconds)
