// Everything you are likely to change is in this file.
#pragma once

// ---------------- What the card says (capital letters look best) ----------------
#define CARD_NAME   "SAIKRISH"
#define CARD_ROLE   "I BUILD GADGETS"
#define CARD_TITLE  "MAKER PASS"
#define CARD_NUMBER "NO. 001"
#define CARD_ISSUED "DEC 2026"
#define CARD_LINK_LABEL "GITHUB"
// After changing the link, run:  python tools/gen_qr.py
#define CARD_LINK   "https://github.com/Saigamer007pro"

// ---------------- Pins (GPIO numbers, the XIAO label is on the right) ----------------
#define PIN_TFT_SCLK 7    // D8
#define PIN_TFT_MOSI 9    // D10
#define PIN_TFT_CS   1    // D0
#define PIN_TFT_DC   2    // D1
#define PIN_TFT_RST  3    // D2
#define PIN_TFT_BL   4    // D3
#define PIN_I2C_SDA  5    // D4, the small screen and the tilt sensor share these two
#define PIN_I2C_SCL  6    // D5
#define PIN_BTN_PAGE 8    // D9, must be GPIO 0-21 so it can wake the card up
#define PIN_BTN_POKE 44   // D7

// ---------------- Hardware ----------------
#define TFT_SPI_FREQ 40000000
#define TFT_ROTATION 0        // 2 = upside down
#define TFT_OFFSET_Y 20       // 1.69" panels start 20 rows into the driver's memory
#define OLED_ADDR    0x3C
#define OLED_FLIP    0        // 1 = turn the small screen upside down
#define MPU_ADDR     0x68

// ---------------- Behaviour ----------------
#define NAP_AFTER_S    30     // Blob falls asleep when the card lies still this long
#define OFF_AFTER_S    180    // the card switches itself off after this long
#define BRIGHT_AWAKE   200    // 0-255
#define BRIGHT_ASLEEP  30
