// Lets the browser run the card's own code. Built by tools/build_sim.py.
#include "../src/Card.h"
#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static Card card;
static Canvas canvas;
static Mono mono;
static uint8_t big[Canvas::W * Canvas::H * 4], small[Mono::W * Mono::H];

EXPORT(begin) void begin(int theme) { card = Card(); card.begin(theme); }

// buttons: 1 = page, 2 = poke, 4 = poke held
EXPORT(step) void step(float dt, float right, float up, float out, int buttons) {
  Input in;
  in.right = right;
  in.up = up;
  in.out = out;
  in.pagePressed = buttons & 1;
  in.pokePressed = buttons & 2;
  in.pokeHeld = buttons & 4;
  card.update(dt, in);
}

EXPORT(draw) void draw() {
  card.draw(canvas);
  for (int i = 0; i < Canvas::W * Canvas::H; i++) {
    uint16_t p = canvas.px[i];
    big[i * 4] = (p >> 11) * 255 / 31;
    big[i * 4 + 1] = (p >> 5 & 63) * 255 / 63;
    big[i * 4 + 2] = (p & 31) * 255 / 31;
    big[i * 4 + 3] = 255;
  }
  card.drawOled(mono);
  for (int y = 0; y < Mono::H; y++)
    for (int x = 0; x < Mono::W; x++) small[y * Mono::W + x] = mono.page[y >> 3][x] >> (y & 7) & 1;
}

EXPORT(bigPixels) uint8_t* bigPixels() { return big; }
EXPORT(smallPixels) uint8_t* smallPixels() { return small; }
EXPORT(mood) int mood() { return (int)card.mood(); }
EXPORT(page) int page() { return (int)card.page(); }
EXPORT(stillFor) float stillFor() { return card.stillFor(); }
