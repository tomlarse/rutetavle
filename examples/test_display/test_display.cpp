// ============================================================
// rutetavle - Display Hardware Test
// ============================================================
// Upload: pio run -e test_display -t upload
// Monitor: pio run -e test_display -t monitor
//
// This test verifies:
// 1. ESP32 boots and serial works
// 2. SPI communication with the e-ink display
// 3. Display can render text, shapes, and colors (black + red)
// 4. Full screen refresh works
//
// Expected result: Display shows a test pattern with text,
// lines, rectangles in both black and red.
// ============================================================

#include <Arduino.h>
#include <SPI.h>

// GxEPD2 includes
#define ENABLE_GxEPD2_GFX 1
#include <GxEPD2_3C.h>
#include <gdey3c/GxEPD2_750c_GDEY075Z08.h>

// Fonts
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#include "config.h"

// SPI on Waveshare ESP32 Driver Board uses non-default pins
SPIClass epd_spi(HSPI);

// Display: 7.5" tri-color (black/white/red), 800x480
// Page buffer: HEIGHT/4 = 120 lines per page (saves RAM)
GxEPD2_3C<GxEPD2_750c_GDEY075Z08, GxEPD2_750c_GDEY075Z08::HEIGHT / 4> display(
    GxEPD2_750c_GDEY075Z08(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

void drawTestPattern();

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("========================================");
    Serial.println("  rutetavle - Display Hardware Test");
    Serial.println("========================================");
    Serial.println();

    // Turn off built-in LED to save power
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);

    // Initialize SPI with Waveshare ESP32 Driver Board pins
    Serial.println("[1/3] Initializing SPI...");
    epd_spi.begin(EPD_CLK, -1, EPD_DIN, EPD_CS);  // CLK, MISO (unused), MOSI, CS

    // Initialize display
    Serial.println("[2/3] Initializing e-ink display...");
    display.epd2.selectSPI(epd_spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
    display.init(115200, true, 2, false);  // serial_diag_bitrate, initial, reset_duration, pulldown_rst
    display.setRotation(0);  // Landscape

    Serial.printf("  Display size: %d x %d\n", display.width(), display.height());
    Serial.printf("  Has color: yes (3-color: black/white/red)\n");
    Serial.println();

    // Draw test pattern
    Serial.println("[3/3] Drawing test pattern...");
    Serial.println("  (tri-color refresh takes ~15 seconds)");
    drawTestPattern();

    Serial.println();
    Serial.println("========================================");
    Serial.println("  TEST COMPLETE!");
    Serial.println("  Check the display for the pattern.");
    Serial.println("========================================");
    Serial.println();
    Serial.println("If you see the test pattern: hardware OK!");
    Serial.println("If display is blank: check SPI connections.");
    Serial.println("If garbled: check display driver class");
    Serial.println("  in GxEPD2 library (gdey3c/ folder).");
}

void loop() {
    // Nothing to do - test is one-shot
    delay(10000);
}

void drawTestPattern() {
    display.setFullWindow();

    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);

        // --- Header ---
        display.setFont(&FreeSansBold24pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(20, 50);
        display.print("RUTETAVLE TEST");

        // Clock position (right side)
        display.setCursor(580, 50);
        display.print("12:34");

        // Header line
        display.drawFastHLine(0, 65, 800, GxEPD_BLACK);

        // --- Column titles ---
        display.setFont(&FreeSansBold12pt7b);

        // Column A title
        display.setCursor(20, 100);
        display.print("SENTRUM / HOLLEN");

        // Column divider
        display.drawFastVLine(400, 65, 415, GxEPD_BLACK);

        // Column B title
        display.setCursor(420, 100);
        display.print("NODELANDSHEIA");

        display.drawFastHLine(0, 110, 800, GxEPD_BLACK);

        // --- Test: Black text ---
        display.setFont(&FreeSansBold18pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(20, 160);
        display.print("14:55");
        display.setCursor(160, 160);
        display.print("32 min");

        // --- Test: Red elements ---
        // Line number badge (red box with white text)
        display.fillRect(310, 130, 50, 40, GxEPD_RED);
        display.setFont(&FreeSansBold18pt7b);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(320, 162);
        display.print("45");

        // Another red badge
        display.fillRect(310, 190, 50, 40, GxEPD_RED);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(320, 222);
        display.print("48");

        // Second departure in black
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(20, 220);
        display.print("15:10");
        display.setCursor(160, 220);
        display.print("47 min");

        // --- Column B test ---
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(420, 160);
        display.print("15:03");

        display.setTextColor(GxEPD_RED);
        display.setCursor(560, 160);
        display.print("40 min");

        display.fillRect(710, 130, 50, 40, GxEPD_RED);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(720, 162);
        display.print("45");

        // --- Test rectangles at bottom ---
        display.setFont(&FreeSans9pt7b);
        display.setTextColor(GxEPD_BLACK);

        // Black rectangle
        display.drawRect(20, 300, 160, 50, GxEPD_BLACK);
        display.setCursor(35, 332);
        display.print("BLACK OK");

        // Red rectangle
        display.drawRect(200, 300, 160, 50, GxEPD_RED);
        display.setTextColor(GxEPD_RED);
        display.setCursor(215, 332);
        display.print("RED OK");

        // Filled black rectangle
        display.fillRect(20, 370, 160, 50, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(30, 402);
        display.print("FILL BLACK");

        // Filled red rectangle
        display.fillRect(200, 370, 160, 50, GxEPD_RED);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(210, 402);
        display.print("FILL RED");

        // --- Info text ---
        display.setFont(&FreeSans9pt7b);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(420, 320);
        display.print("Waveshare 7.5\" 800x480 3C");
        display.setCursor(420, 345);
        display.print("ESP32 Driver Board");
        display.setCursor(420, 370);
        display.printf("SPI: CLK=%d DIN=%d CS=%d", EPD_CLK, EPD_DIN, EPD_CS);
        display.setCursor(420, 395);
        display.printf("DC=%d RST=%d BUSY=%d", EPD_DC, EPD_RST, EPD_BUSY);
        display.setCursor(420, 430);
        display.print("If you see this: HW OK!");

    } while (display.nextPage());

    Serial.println("  Display refresh complete.");
}
