#include "display.h"
#include "config.h"

#include <SPI.h>

#define ENABLE_GxEPD2_GFX 1
#include <GxEPD2_3C.h>
#include <gdey3c/GxEPD2_750c_GDEY075Z08.h>

// Fonts
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>

#include <time.h>

// SPI instance for the Waveshare ESP32 Driver Board
static SPIClass epd_spi(HSPI);

// Display instance (paged rendering, HEIGHT/4 per page)
static GxEPD2_3C<GxEPD2_750c_GDEY075Z08, GxEPD2_750c_GDEY075Z08::HEIGHT / 4> display(
    GxEPD2_750c_GDEY075Z08(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// Layout constants
static const int HEADER_HEIGHT = 60;
static const int COL_TITLE_HEIGHT = 30;
static const int TABLE_HEADER_HEIGHT = 25;
static const int ROW_HEIGHT = 52;
static const int COL_WIDTH = 398;
static const int COL_A_X = 0;
static const int COL_B_X = 402;
static const int DIVIDER_X = 400;

// Column layout: | pad | time | minutes | badge | destination |
static const int PAD = 8;
static const int TIME_W = 75;
static const int MIN_W = 80;
static const int BADGE_W = 45;
static const int DEST_W = 180;

static String getCurrentTimeStr() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) return "??:??";
    char buf[6];
    sprintf(buf, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
    return String(buf);
}

static void drawColumn(int colX, int startY, const std::vector<Departure>& deps, const char* title) {
    int y = startY;

    // Column title
    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(colX + PAD, y + 20);
    display.print(title);
    y += COL_TITLE_HEIGHT;

    // Separator under title
    display.drawFastHLine(colX, y, COL_WIDTH, GxEPD_BLACK);
    y += 3;

    // Table header
    display.setFont(&FreeSansBold9pt7b);
    display.setTextColor(GxEPD_BLACK);
    int hdrY = y + 15;
    display.setCursor(colX + PAD, hdrY);
    display.print("TID");
    display.setCursor(colX + PAD + TIME_W, hdrY);
    display.print("OM");
    display.setCursor(colX + PAD + TIME_W + MIN_W, hdrY);
    display.print("NR");
    display.setCursor(colX + PAD + TIME_W + MIN_W + BADGE_W, hdrY);
    display.print("DESTINASJON");
    y += TABLE_HEADER_HEIGHT;
    display.drawFastHLine(colX, y, COL_WIDTH, GxEPD_BLACK);
    y += 2;

    // Departure rows
    for (size_t i = 0; i < deps.size() && i < MAX_DEPARTURES_PER_COL; i++) {
        const Departure& dep = deps[i];
        int rowY = y + 35;  // text baseline within row

        // Expected time (large)
        display.setFont(&FreeSansBold18pt7b);
        bool isCritical = dep.minutesLeft <= 6;
        display.setTextColor(isCritical ? GxEPD_RED : GxEPD_BLACK);
        display.setCursor(colX + PAD, rowY);
        display.print(dep.expectedTime);

        // Aimed time with strikethrough if delayed
        if (dep.expectedTime != dep.aimedTime) {
            display.setFont(&FreeSans9pt7b);
            display.setTextColor(GxEPD_BLACK);
            int delayY = rowY + 14;
            display.setCursor(colX + PAD, delayY);
            display.print(dep.aimedTime);
            // Strikethrough line
            int16_t x1, y1;
            uint16_t w, h;
            display.getTextBounds(dep.aimedTime, colX + PAD, delayY, &x1, &y1, &w, &h);
            display.drawFastHLine(x1, delayY - 4, w, GxEPD_BLACK);
        }

        // Minutes left
        display.setFont(&FreeSansBold18pt7b);
        display.setCursor(colX + PAD + TIME_W, rowY);
        if (dep.minutesLeft <= 0) {
            display.setTextColor(GxEPD_RED);
            display.print("Na");  // "Nå" - using ASCII for font compat
        } else if (dep.minutesLeft <= COUNTDOWN_THRESHOLD_MIN) {
            display.setTextColor(isCritical ? GxEPD_RED : GxEPD_BLACK);
            display.printf("%d m", dep.minutesLeft);
        } else {
            display.setTextColor(GxEPD_BLACK);
            // Show as hours+minutes if > 60
            if (dep.minutesLeft >= 60) {
                display.setFont(&FreeSans12pt7b);
                display.printf("%dh%dm", dep.minutesLeft / 60, dep.minutesLeft % 60);
            }
            // Don't show "om" column for > 15 min (time is enough)
        }

        // Line number badge (red box, white text)
        int badgeX = colX + PAD + TIME_W + MIN_W;
        int badgeY = y + 8;
        display.fillRoundRect(badgeX, badgeY, 40, 36, 4, GxEPD_RED);
        display.setFont(&FreeSansBold12pt7b);
        display.setTextColor(GxEPD_WHITE);
        // Center the number in the badge
        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(dep.lineNumber, 0, 0, &x1, &y1, &tw, &th);
        display.setCursor(badgeX + (40 - tw) / 2, badgeY + 26);
        display.print(dep.lineNumber);

        // Destination
        display.setFont(&FreeSans12pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(colX + PAD + TIME_W + MIN_W + BADGE_W + 5, rowY);
        // Truncate if too long
        String dest = dep.destination;
        display.getTextBounds(dest, 0, 0, &x1, &y1, &tw, &th);
        if (tw > DEST_W) {
            while (dest.length() > 3) {
                dest = dest.substring(0, dest.length() - 1);
                display.getTextBounds(dest + "..", 0, 0, &x1, &y1, &tw, &th);
                if (tw <= DEST_W) { dest += ".."; break; }
            }
        }
        display.print(dest);

        y += ROW_HEIGHT;

        // Row separator (light)
        if (i < deps.size() - 1) {
            display.drawFastHLine(colX + PAD, y, COL_WIDTH - PAD * 2, GxEPD_BLACK);
        }
    }

    // "No departures" message
    if (deps.empty()) {
        display.setFont(&FreeSans12pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(colX + PAD + 20, y + 40);
        display.print("Ingen avganger");
    }
}

void displayInit() {
    epd_spi.begin(EPD_CLK, -1, EPD_DIN, EPD_CS);
    display.epd2.selectSPI(epd_spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
    display.init(115200, true, 2, false);
    display.setRotation(0);
    Serial.printf("[DISPLAY] Init OK (%dx%d)\n", display.width(), display.height());
}

void displayRender(const DepartureData& data) {
    display.setFullWindow();

    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);

        // === HEADER ===
        // Light gray background for header
        display.fillRect(0, 0, 800, HEADER_HEIGHT, GxEPD_WHITE);

        display.setFont(&FreeSansBold24pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(15, 45);
        display.print(data.stopName.length() > 0 ? data.stopName : "LOVOLLVEGEN");

        // Current time (right-aligned)
        String timeStr = getCurrentTimeStr();
        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(timeStr, 0, 0, &x1, &y1, &tw, &th);
        display.setCursor(800 - tw - 15, 45);
        display.print(timeStr);

        // Header separator
        display.drawFastHLine(0, HEADER_HEIGHT, 800, GxEPD_BLACK);
        display.drawFastHLine(0, HEADER_HEIGHT + 1, 800, GxEPD_BLACK);

        // Column divider
        display.drawFastVLine(DIVIDER_X, HEADER_HEIGHT, 480 - HEADER_HEIGHT, GxEPD_BLACK);
        display.drawFastVLine(DIVIDER_X + 1, HEADER_HEIGHT, 480 - HEADER_HEIGHT, GxEPD_BLACK);

        // === COLUMN A: Sentrum / Høllen ===
        drawColumn(COL_A_X, HEADER_HEIGHT + 4, data.sentrumDepartures, "SENTRUM / HOLLEN");

        // === COLUMN B: Nodelandsheia / Hortemo ===
        drawColumn(COL_B_X, HEADER_HEIGHT + 4, data.nodelandDepartures, "NODELANDSHEIA");

    } while (display.nextPage());

    Serial.println("[DISPLAY] Render complete");
}

void displayShowMessage(const char* title, const char* message) {
    display.setFullWindow();

    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);

        display.setFont(&FreeSansBold24pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(20, 200);
        display.print(title);

        display.setFont(&FreeSans12pt7b);
        display.setCursor(20, 260);
        display.print(message);
    } while (display.nextPage());
}
