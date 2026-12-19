// Blob ID card for the XIAO ESP32-S3.
//
// This file only talks to the hardware: two screens, the tilt sensor, two
// buttons and sleep. What the card does and draws is in Card.cpp and Blob.cpp.
#include <Arduino.h>
#include <Wire.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include "Card.h"
#include "config.h"
#if __has_include("MyPhoto.h")  // made by tools/gen_photo.py
#include "MyPhoto.h"
#define HAS_PHOTO 1
#else
#define HAS_PHOTO 0
#endif

// ---------------- Big screen (ST7789) ----------------
class Screen : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 panel;
  lgfx::Bus_SPI bus;
  lgfx::Light_PWM light;

 public:
  Screen() {
    auto b = bus.config();
    b.spi_host = SPI2_HOST;
    b.freq_write = TFT_SPI_FREQ;
    b.pin_sclk = PIN_TFT_SCLK;
    b.pin_mosi = PIN_TFT_MOSI;
    b.pin_miso = -1;
    b.pin_dc = PIN_TFT_DC;
    bus.config(b);
    panel.setBus(&bus);
    auto p = panel.config();
    p.pin_cs = PIN_TFT_CS;
    p.pin_rst = PIN_TFT_RST;
    p.panel_width = Canvas::W * 2;
    p.panel_height = Canvas::H * 2;
    p.offset_y = TFT_OFFSET_Y;
    p.invert = true;
    p.readable = false;
    panel.config(p);
    auto l = light.config();
    l.pin_bl = PIN_TFT_BL;
    l.pwm_channel = 7;
    light.config(l);
    panel.setLight(&light);
    setPanel(&panel);
  }
  // Show the canvas with every pixel doubled.
  void show(const Canvas& c) {
    static uint16_t rows[Canvas::W * 2 * 2];
    startWrite();
    setAddrWindow(0, 0, Canvas::W * 2, Canvas::H * 2);
    for (int y = 0; y < Canvas::H; y++) {
      const uint16_t* s = &c.px[y * Canvas::W];
      for (int x = 0; x < Canvas::W; x++) rows[x * 2] = rows[x * 2 + 1] = s[x];
      memcpy(rows + Canvas::W * 2, rows, Canvas::W * 2 * sizeof(uint16_t));
      writePixels(rows, Canvas::W * 2 * 2, true);
    }
    endWrite();
  }
};

// ---------------- Small screen (SSD1306) ----------------
namespace oled {
static bool ok = false;

static void command(std::initializer_list<uint8_t> bytes) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);
  for (uint8_t b : bytes) Wire.write(b);
  Wire.endTransmission();
}

static void begin() {
  Wire.beginTransmission(OLED_ADDR);
  ok = Wire.endTransmission() == 0;
  if (!ok) return;
  command({0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x02});
  command({(uint8_t)(OLED_FLIP ? 0xA0 : 0xA1), (uint8_t)(OLED_FLIP ? 0xC0 : 0xC8)});
  command({0xDA, 0x12, 0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6});
}

// Sending the whole picture takes about 25 ms, so only one of its 8 strips is
// sent per frame. That keeps Blob smooth.
static void showStrip(const Mono& m, int n) {
  if (!ok) return;
  command({(uint8_t)(0xB0 | n), 0x00, 0x10});
  for (int x = 0; x < Mono::W; x += 32) {
    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x40);
    Wire.write(&m.page[n][x], 32);
    Wire.endTransmission();
  }
}

static void showAll(const Mono& m) {
  for (int i = 0; i < 8; i++) showStrip(m, i);
}

static void power(bool on) {
  if (ok) command({(uint8_t)(on ? 0xAF : 0xAE)});
}
}  // namespace oled

// ---------------- Tilt sensor (MPU6050) ----------------
namespace tilt {
static bool ok = false;
static float upX = 0, upY = 1;  // which way is up for the sensor, learned once

static bool write(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

static void begin() {
  ok = write(0x6B, 0x01);  // wake up
  if (!ok) return;
  delay(50);
  write(0x1A, 0x03);       // smooth out anything faster than 44 Hz
  write(0x1C, 0x08);       // range of +-4 g
}

static bool read(float& x, float& y, float& z) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write((uint8_t)0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(MPU_ADDR, 6) != 6) return false;
  int16_t v[3];
  for (auto& a : v) {
    uint8_t hi = Wire.read();
    a = (int16_t)(hi << 8 | Wire.read());
  }
  x = v[0] / 8192.0f;
  y = v[1] / 8192.0f;
  z = v[2] / 8192.0f;
  return true;
}

// The sensor lies flat on the back of the card with its chip facing away from
// you, so once we know "up" we also know "right". That means it can be soldered
// in any of the four directions.
static void toCard(float x, float y, float z, Input& in) {
  in.up = x * upX + y * upY;
  in.right = -x * upY + y * upX;
  in.out = -z;
}

static void sleep() {
  if (ok) write(0x6B, 0x40);
}
}  // namespace tilt

// ---------------- Buttons ----------------
class Button {
  uint8_t pin;
  bool down = false, longDone = false;
  uint32_t changedAt = 0;

 public:
  enum Event { None, Short, Long };
  explicit Button(uint8_t p) : pin(p) {}
  // A button that is already held at start doesn't count until it is let go.
  void begin() {
    pinMode(pin, INPUT_PULLUP);
    delay(2);
    down = longDone = pressed();
    changedAt = millis();
  }
  bool pressed() const { return digitalRead(pin) == LOW; }
  Event poll() {
    uint32_t now = millis();
    bool p = pressed();
    if (p != down && now - changedAt > 25) {
      bool wasLong = longDone;
      down = p;
      changedAt = now;
      longDone = false;
      if (!p && !wasLong) return Short;
    } else if (down && p && !longDone && now - changedAt > 800) {
      longDone = true;
      return Long;
    }
    return None;
  }
};

static Screen tft;
static Canvas canvas;
static Mono mono;
static Card card;
static Preferences prefs;
static Button btnNext(PIN_BTN_NEXT), btnPush(PIN_BTN_PUSH);

// Both screens off, then deep sleep until NEXT is pressed.
static void switchOff() {
  oled::power(false);
  tilt::sleep();
  tft.setBrightness(0);
  tft.sleep();
  while (btnNext.pressed()) delay(10);
  delay(50);
  pinMode(PIN_TFT_BL, OUTPUT);  // keep the backlight off while asleep
  digitalWrite(PIN_TFT_BL, LOW);
  gpio_hold_en((gpio_num_t)PIN_TFT_BL);
  gpio_deep_sleep_hold_en();
  rtc_gpio_pullup_en((gpio_num_t)PIN_BTN_NEXT);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_BTN_NEXT);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BTN_NEXT, 0);
  esp_deep_sleep_start();
}

static void showPhoto() {
#if HAS_PHOTO
  tft.startWrite();
  tft.setAddrWindow(0, 0, Canvas::W * 2, Canvas::H * 2);
  tft.writePixels(MY_PHOTO, Canvas::W * 2 * Canvas::H * 2, true);
  tft.endWrite();
#endif
}

static void message(const char* a, const char* b) {
  canvas.rect(0, 0, Canvas::W, Canvas::H, 0x000000);
  canvas.centred(a, Canvas::W / 2, 58, 0xE9ECEF);
  canvas.centred(b, Canvas::W / 2, 72, 0x5EE6B0);
  tft.show(canvas);
}

// Find out which way up the sensor was soldered: hold the card upright for a
// moment. Gives up after a minute and asks again next time.
static void learnUp() {
  message("HOLD ME UPRIGHT", "AND KEEP STILL");
  uint32_t start = millis(), goodSince = start;
  float sx = 0, sy = 0, lx = 9, ly = 9;
  int n = 0;
  while (millis() - start < 60000) {
    float x, y, z;
    delay(20);
    if (!tilt::read(x, y, z)) continue;
    float g = hypotf(x, y);
    bool good = g > 0.85f && g < 1.15f && hypotf(x - lx, y - ly) < 0.06f;
    lx = x;
    ly = y;
    if (!good) {
      goodSince = millis();
      sx = sy = 0;
      n = 0;
      continue;
    }
    sx += x;
    sy += y;
    if (++n > 20 && millis() - goodSince > 1500) {
      float d = hypotf(sx, sy);
      prefs.putFloat("upX", sx / d);
      prefs.putFloat("upY", sy / d);
      return;
    }
  }
}

void setup() {
  Serial.begin(115200);
  rtc_gpio_deinit((gpio_num_t)PIN_BTN_NEXT);  // give the pins back after deep sleep
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)PIN_TFT_BL);
  btnNext.begin();
  btnPush.begin();

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  Wire.setTimeOut(20);
  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(0);
  tft.setBrightness(BRIGHT_AWAKE);
  oled::begin();
  tilt::begin();
  Serial.printf("small screen: %s, tilt sensor: %s\n", oled::ok ? "ok" : "NOT FOUND", tilt::ok ? "ok" : "NOT FOUND");

  prefs.begin("idcard", false);
  if (tilt::ok) {
    // Hold PUSH while switching on to do this again.
    if (!prefs.isKey("upX") || btnPush.pressed()) learnUp();
    tilt::upX = prefs.getFloat("upX", 0);
    tilt::upY = prefs.getFloat("upY", 1);
  } else {
    message("NO TILT SENSOR", "CHECK SDA + SCL");
    delay(2000);
  }
  card.begin(prefs.getInt("theme", 0));
  card.drawOled(mono);
  oled::showAll(mono);
  oled::power(true);
}

void loop() {
  static uint32_t last = micros();
  static Input in;
  static int strip = 0, bright = BRIGHT_AWAKE, savedTheme = card.theme();
  uint32_t now = micros();
  float dt = (now - last) * 1e-6f;
  last = now;

  float x, y, z;
  if (!tilt::ok) in.right = 0.12f * sinf(millis() * 0.0035f);  // no sensor: a gentle breeze
  else if (tilt::read(x, y, z)) tilt::toCard(x, y, z, in);     // on a bad read keep the last one

  Button::Event page = btnNext.poll(), poke = btnPush.poll();
  if (page == Button::Long) switchOff();
  in.pagePressed = page == Button::Short;
  in.pokePressed = poke == Button::Short;
  in.pokeHeld = poke == Button::Long;

  card.update(dt, in);
  if (card.theme() != savedTheme) prefs.putInt("theme", savedTheme = card.theme());
  if (card.stillFor() > OFF_AFTER_S) switchOff();

  static bool photoUp = false;
  if (HAS_PHOTO && card.page() == Page::Photo) {
    // The photo uses every pixel of the screen and only has to be sent once.
    if (!photoUp) showPhoto();
    photoUp = true;
    delay(10);
  } else {
    photoUp = false;
    card.draw(canvas);
    tft.show(canvas);
  }
  if (strip == 0) card.drawOled(mono);
  oled::showStrip(mono, strip);
  strip = (strip + 1) % 8;

  int want = card.mood() == Mood::Asleep ? BRIGHT_ASLEEP : BRIGHT_AWAKE;
  if (want != bright) {
    bright += want > bright ? 8 : -2;
    if (abs(want - bright) < 8) bright = want;
    tft.setBrightness(bright);
  }
}
