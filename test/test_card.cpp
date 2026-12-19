// Checks for the parts that don't need hardware.
// Run:  python tools/build_sim.py --test
#include <stdio.h>
#include "../src/Card.h"
#include "../src/config.h"

static int failed = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) failed++;
}

static const float DT = 1 / 30.0f;
static void run(Card& c, float seconds, Input in) {
  for (int i = 0; i < (int)(seconds / DT); i++) {
    c.update(DT, in);
    in.pagePressed = in.pokePressed = in.pokeHeld = false;
  }
}
static Input held(float right, float up, float out = 0) {
  Input in;
  in.right = right;
  in.up = up;
  in.out = out;
  return in;
}
static bool onScreen(const Blob& b) {
  return b.x() > 5 && b.x() < Canvas::W - 5 && b.y() > 5 && b.y() < Canvas::H - 5;
}

int main() {
  {
    Card c;
    c.begin();
    run(c, 5, held(0, 1));
    check(c.mood() == Mood::Calm && fabsf(c.blob().x() - 60) < 1.5f && c.blob().speed() < 3, "held upright he hangs still in the middle");
    check(c.blob().y() > 65 && c.blob().y() < 90, "the rope holds him at the right height");
    // Tilting the right side down by 30 degrees means the sensor is pushed to the left.
    run(c, 10, held(-0.5f, 0.87f));
    check(c.blob().x() > 75, "tilting to the right makes him hang to the right");
    run(c, 10, held(0.5f, 0.87f));
    check(c.blob().x() < 45, "tilting to the left makes him hang to the left");
  }
  {
    Card c;
    c.begin();
    bool dizzy = false;
    float widest = 0;
    for (float t = 0; t < 20; t += DT) {  // walking: about 0.2 g side to side
      c.update(DT, held(0.2f * sinf(t * 5.5f), 1 + 0.15f * sinf(t * 11)));
      dizzy |= c.mood() == Mood::Dizzy;
      widest = fmaxf(widest, fabsf(c.blob().x() - 60));
    }
    printf("      walking swings him %.0f px each way\n", widest);
    check(widest > 6 && !dizzy, "walking swings him without making him dizzy");
    for (float t = 0; t < 2; t += DT) c.update(DT, held(3 * sinf(t * 25), 1));
    check(c.mood() == Mood::Dizzy, "shaking makes him dizzy");
    run(c, 10, held(0, 1));
    check(c.mood() == Mood::Calm, "he gets over it");
  }
  {
    Card c;
    c.begin();
    run(c, NAP_AFTER_S - 3, held(0, 1));
    check(c.mood() == Mood::Calm, "he is still awake just before nap time");
    run(c, 5, held(0, 1));
    check(c.mood() == Mood::Asleep, "he falls asleep when the card lies still");
    run(c, 0.5f, held(0.4f, 1));
    check(c.mood() == Mood::Surprised && c.stillFor() < 1, "moving the card wakes him up");
    run(c, OFF_AFTER_S + 3, held(0, 1));
    check(c.stillFor() > OFF_AFTER_S, "the card asks to switch off after lying still");
  }
  {
    Card c;
    c.begin();
    run(c, 3, held(0, 0, 1));
    check(c.mood() == Mood::Floating, "lying flat he floats in space");
    run(c, 6, held(0, -1));
    check(c.mood() == Mood::UpsideDown && onScreen(c.blob()), "upside down he lands on the ceiling, not outside");
  }
  {
    Card c;
    c.begin();
    Input in = held(0, 1);
    in.pagePressed = true;
    run(c, 0.2f, in);
    check(c.page() == Page::Blob, "NEXT: photo to Blob");
    run(c, 0.2f, in);
    check(c.page() == Page::Link, "NEXT: Blob to QR code");
    run(c, 0.2f, in);
    check(c.page() == Page::Photo, "NEXT: QR code back to the photo");
    in.pagePressed = false;
    in.pokePressed = true;
    float far = 0;
    run(c, DT * 1.5f, in);
    for (int i = 0; i < 60; i++) { c.update(DT, held(0, 1)); far = fmaxf(far, fabsf(c.blob().x() - 60)); }
    check(far > 12 && c.page() == Page::Blob, "PUSH shows Blob and makes him swing");
    in.pokePressed = false;
    in.pokeHeld = true;
    int start = c.theme();
    for (int i = 0; i < Card::THEMES; i++) run(c, 0.1f, in);
    check(c.theme() == start, "holding PUSH goes round all the colours");
  }
  {
    Card c;  // one hour of nonsense: never lose him, never get a broken number
    c.begin();
    uint32_t r = 1;
    auto rnd = [&]() { r = r * 1664525u + 1013904223u; return (r >> 8) / 8388608.0f - 1; };
    bool good = true;
    Input in;
    static Canvas canvas;
    static Mono mono;
    for (int i = 0; i < 3600 * 30; i++) {
      if (i % 5 == 0) { float k = 1 + 3.5f * (r >> 31); in = held(rnd() * k, rnd() * k, rnd() * k); }
      in.pokePressed = i % 97 == 0;
      in.pagePressed = i % 211 == 0;
      in.pokeHeld = i % 503 == 0;
      c.update(i % 400 == 0 ? 0.5f : DT, in);
      good &= onScreen(c.blob());
      if (i % 50 == 0) { c.draw(canvas); c.drawOled(mono); }
    }
    check(good, "an hour of shaking never throws him off the screen");
    run(c, 25, held(0, 1));
    check(fabsf(c.blob().x() - 60) < 3 && c.blob().y() > 65 && c.blob().y() < 90 && fabsf(c.blob().angle()) < 0.2f, "and he still hangs normally afterwards");
  }
  printf(failed ? "%d FAILED\n" : "all passed\n", failed);
  return failed;
}
