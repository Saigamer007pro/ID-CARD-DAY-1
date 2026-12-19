// Two small drawing surfaces that share the same shapes and text.
//   Canvas: 120x140 in colour, every pixel becomes 2x2 on the 240x280 screen
//   Mono:   128x64 black and white, laid out the way the OLED wants it
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "PixelFont.h"

constexpr uint16_t rgb(uint32_t h) {
  return (uint16_t)(((h >> 8) & 0xF800) | ((h >> 5) & 0x07E0) | ((h >> 3) & 0x001F));
}

template <class Self, int WIDTH, int HEIGHT>
class Surface {
  Self& me() { return *static_cast<Self*>(this); }
  static int glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    return (c < 32 || c > 126) ? '?' - 32 : c - 32;
  }

 public:
  static constexpr int W = WIDTH, H = HEIGHT;

  void rect(int x, int y, int w, int h, uint32_t c) {
    for (int j = y; j < y + h; j++)
      for (int i = x; i < x + w; i++) me().dot(i, j, c);
  }
  void disc(int cx, int cy, int r, uint32_t c) {
    for (int y = -r; y <= r; y++)
      for (int x = -r; x <= r; x++)
        if (x * x + y * y <= r * r + r) me().dot(cx + x, cy + y, c);
  }
  void line(float x0, float y0, float x1, float y1, int thick, uint32_t c) {
    int n = (int)ceilf(fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)));
    for (int i = 0; i <= n; i++) {
      float u = n ? (float)i / n : 0;
      rect((int)lroundf(x0 + (x1 - x0) * u) - thick / 2, (int)lroundf(y0 + (y1 - y0) * u) - thick / 2, thick, thick, c);
    }
  }
  static int textWidth(const char* s, const PixelFont& f = FONT_BIG, int scale = 1) {
    int w = 0;
    for (; *s; s++) w += (f.widths[glyph(*s)] + 1) * scale;
    return w ? w - scale : 0;
  }
  void text(const char* s, int x, int y, uint32_t c, const PixelFont& f = FONT_BIG, int scale = 1) {
    for (; *s; s++) {
      int g = glyph(*s), w = f.widths[g];
      for (int r = 0; r < f.h; r++)
        for (int k = 0; k < w; k++)
          if ((f.rows[g * f.h + r] >> (w - 1 - k)) & 1) rect(x + k * scale, y + r * scale, scale, scale, c);
      x += (w + 1) * scale;
    }
  }
  void centred(const char* s, int cx, int y, uint32_t c, const PixelFont& f = FONT_BIG, int scale = 1) {
    text(s, cx - textWidth(s, f, scale) / 2, y, c, f, scale);
  }
  // The biggest size (up to maxScale) that still fits in maxW.
  static int fitScale(const char* s, int maxW, int maxScale) {
    int k = maxScale;
    while (k > 1 && textWidth(s, FONT_BIG, k) > maxW) k--;
    return k;
  }
};

class Canvas : public Surface<Canvas, 120, 140> {
 public:
  uint16_t px[W * H];
  void dot(int x, int y, uint32_t c) {
    if (x >= 0 && y >= 0 && x < W && y < H) px[y * W + x] = rgb(c);
  }
};

class Mono : public Surface<Mono, 128, 64> {
 public:
  uint8_t page[8][W];  // one byte = 8 pixels stacked, lowest bit on top
  void clear() { memset(page, 0, sizeof(page)); }
  void dot(int x, int y, uint32_t c) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    uint8_t bit = 1 << (y & 7);
    if (c) page[y >> 3][x] |= bit;
    else page[y >> 3][x] &= ~bit;
  }
};
