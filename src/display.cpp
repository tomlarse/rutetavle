#include "display.h"
#include "config.h"

#include <SPI.h>

#define ENABLE_GxEPD2_GFX 1
#include <GxEPD2_3C.h>
#include <gdey3c/GxEPD2_750c_GDEY075Z08.h>
#include <U8g2_for_Adafruit_GFX.h>

// Adafruit GFX font for badge numbers (cleaner white-on-red than U8g2 bitmap fonts)
#include <Fonts/FreeSansBold12pt7b.h>

#include <time.h>

// SPI instance for the Waveshare ESP32 Driver Board
static SPIClass epd_spi(HSPI);

// Display instance (paged rendering, HEIGHT/4 per page)
static GxEPD2_3C<GxEPD2_750c_GDEY075Z08, GxEPD2_750c_GDEY075Z08::HEIGHT / 4> display(
    GxEPD2_750c_GDEY075Z08(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// U8g2 font renderer (UTF-8 / Norwegian character support)
static U8G2_FOR_ADAFRUIT_GFX u8g2;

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
static const int MIN_W = 65;
static const int BADGE_W = 45;
static const int DEST_W = 195;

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
    u8g2.setFont(u8g2_font_helvB14_te);
    u8g2.setForegroundColor(GxEPD_BLACK);
    u8g2.setCursor(colX + PAD, y + 20);
    u8g2.print(title);
    y += COL_TITLE_HEIGHT;

    // Separator under title
    display.drawFastHLine(colX, y, COL_WIDTH, GxEPD_BLACK);
    y += 3;

    // Table header
    u8g2.setFont(u8g2_font_helvB10_te);
    u8g2.setForegroundColor(GxEPD_BLACK);
    int hdrY = y + 15;
    u8g2.setCursor(colX + PAD, hdrY);
    u8g2.print("TID");
    u8g2.setCursor(colX + PAD + TIME_W, hdrY);
    u8g2.print("OM");
    u8g2.setCursor(colX + PAD + TIME_W + MIN_W, hdrY);
    u8g2.print("NR");
    u8g2.setCursor(colX + PAD + TIME_W + MIN_W + BADGE_W, hdrY);
    u8g2.print("DESTINASJON");
    y += TABLE_HEADER_HEIGHT;
    display.drawFastHLine(colX, y, COL_WIDTH, GxEPD_BLACK);
    y += 2;

    // Departure rows
    for (size_t i = 0; i < deps.size() && i < MAX_DEPARTURES_PER_COL; i++) {
        const Departure& dep = deps[i];
        int rowY = y + 33;  // text baseline within row

        // Expected time
        u8g2.setFont(u8g2_font_helvB18_te);
        bool isCritical = dep.minutesLeft <= 6;
        u8g2.setForegroundColor(isCritical ? GxEPD_RED : GxEPD_BLACK);
        u8g2.setCursor(colX + PAD, rowY);
        u8g2.print(dep.expectedTime);

        // Aimed time with strikethrough if delayed
        if (dep.expectedTime != dep.aimedTime) {
            u8g2.setFont(u8g2_font_helvR08_te);
            u8g2.setForegroundColor(GxEPD_BLACK);
            int delayY = rowY + 12;
            u8g2.setCursor(colX + PAD, delayY);
            u8g2.print(dep.aimedTime);
            // Strikethrough line
            int tw = u8g2.getUTF8Width(dep.aimedTime.c_str());
            display.drawFastHLine(colX + PAD, delayY - 3, tw, GxEPD_BLACK);
        }

        // Minutes left — only show for <= COUNTDOWN_THRESHOLD_MIN (15 min)
        if (dep.minutesLeft <= 0) {
            u8g2.setFont(u8g2_font_helvB14_te);
            u8g2.setForegroundColor(GxEPD_RED);
            u8g2.setCursor(colX + PAD + TIME_W, rowY);
            u8g2.print("N\xc3\xa5");  // "Nå" in UTF-8
        } else if (dep.minutesLeft <= COUNTDOWN_THRESHOLD_MIN) {
            u8g2.setFont(u8g2_font_helvB14_te);
            u8g2.setForegroundColor(isCritical ? GxEPD_RED : GxEPD_BLACK);
            u8g2.setCursor(colX + PAD + TIME_W, rowY);
            char buf[8];
            snprintf(buf, sizeof(buf), "%d min", dep.minutesLeft);
            u8g2.print(buf);
        }
        // > 15 min: OM column stays empty (time alone is sufficient)

        // Line number badge (red rounded rect, white text)
        // Uses Adafruit GFX font here — badge numbers are ASCII digits,
        // and the outline font renders much cleaner white-on-red than U8g2 bitmaps
        int badgeX = colX + PAD + TIME_W + MIN_W;
        int badgeY = y + 8;
        display.fillRoundRect(badgeX, badgeY, 40, 36, 4, GxEPD_RED);
        display.setFont(&FreeSansBold12pt7b);
        display.setTextColor(GxEPD_WHITE);
        int16_t bx1, by1;
        uint16_t btw, bth;
        display.getTextBounds(dep.lineNumber, 0, 0, &bx1, &by1, &btw, &bth);
        display.setCursor(badgeX + (40 - btw) / 2, badgeY + 26);
        display.print(dep.lineNumber);

        // Destination (UTF-8 safe truncation)
        u8g2.setFont(u8g2_font_helvR14_te);
        u8g2.setForegroundColor(GxEPD_BLACK);
        int destX = colX + PAD + TIME_W + MIN_W + BADGE_W + 5;
        String dest = dep.destination;
        if (u8g2.getUTF8Width(dest.c_str()) > DEST_W) {
            for (int cut = dest.length() - 1; cut > 0; cut--) {
                // Skip UTF-8 continuation bytes (10xxxxxx)
                if ((dest.charAt(cut) & 0xC0) == 0x80) continue;
                String trial = dest.substring(0, cut) + "..";
                if (u8g2.getUTF8Width(trial.c_str()) <= DEST_W) {
                    dest = trial;
                    break;
                }
            }
        }
        u8g2.setCursor(destX, rowY);
        u8g2.print(dest);

        y += ROW_HEIGHT;

        // Row separator
        if (i < deps.size() - 1) {
            display.drawFastHLine(colX + PAD, y, COL_WIDTH - PAD * 2, GxEPD_BLACK);
        }
    }

    // "No departures" message
    if (deps.empty()) {
        u8g2.setFont(u8g2_font_helvR14_te);
        u8g2.setForegroundColor(GxEPD_BLACK);
        u8g2.setCursor(colX + PAD + 20, y + 40);
        u8g2.print("Ingen avganger");
    }
}

void displayInit(bool initial) {
    epd_spi.begin(EPD_CLK, -1, EPD_DIN, EPD_CS);
    display.epd2.selectSPI(epd_spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
    display.init(115200, initial, 2, false);
    display.setRotation(0);
    u8g2.begin(display);
    u8g2.setFontMode(1);                    // transparent: only draw foreground pixels
    u8g2.setBackgroundColor(GxEPD_WHITE);   // fallback if solid mode ever used
    Serial.printf("[DISPLAY] Init OK (%dx%d, initial=%d)\n", display.width(), display.height(), initial);
}

void displayRender(const DepartureData& data) {
    display.setFullWindow();

    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);

        // === HEADER ===
        u8g2.setFont(u8g2_font_helvB24_te);
        u8g2.setForegroundColor(GxEPD_BLACK);
        u8g2.setCursor(15, 42);
        u8g2.print(data.stopName.length() > 0 ? data.stopName : "L\xc3\xb8vollvegen");

        // Current time (right-aligned)
        String timeStr = getCurrentTimeStr();
        int tw = u8g2.getUTF8Width(timeStr.c_str());
        u8g2.setCursor(800 - tw - 15, 42);
        u8g2.print(timeStr);

        // Header separator (double line)
        display.drawFastHLine(0, HEADER_HEIGHT, 800, GxEPD_BLACK);
        display.drawFastHLine(0, HEADER_HEIGHT + 1, 800, GxEPD_BLACK);

        // Column divider (double line)
        display.drawFastVLine(DIVIDER_X, HEADER_HEIGHT, 480 - HEADER_HEIGHT, GxEPD_BLACK);
        display.drawFastVLine(DIVIDER_X + 1, HEADER_HEIGHT, 480 - HEADER_HEIGHT, GxEPD_BLACK);

        // === COLUMN A: Sentrum / Høllen ===
        drawColumn(COL_A_X, HEADER_HEIGHT + 4, data.sentrumDepartures, "SENTRUM / H\xc3\x98LLEN");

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

        u8g2.setFont(u8g2_font_helvB24_te);
        u8g2.setForegroundColor(GxEPD_BLACK);
        u8g2.setCursor(20, 200);
        u8g2.print(title);

        u8g2.setFont(u8g2_font_helvR14_te);
        u8g2.setCursor(20, 240);
        u8g2.print(message);
    } while (display.nextPage());
}
