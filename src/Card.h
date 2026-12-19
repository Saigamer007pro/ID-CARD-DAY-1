// The card itself: pages, moods, colours and both screens. Nothing in here
// touches hardware, so the simulator runs exactly the same code.
#pragma once
#include "Blob.h"

struct Input {
  // What the tilt sensor feels, in g. Held upright and still this is 0, 1, 0.
  float right = 0, up = 1, out = 0;
  bool pagePressed = false;   // short press of the page button
  bool pokePressed = false;   // short press of the poke button
  bool pokeHeld = false;      // long press of the poke button
};

enum class Page : uint8_t { Blob, Id, Link, COUNT };

class Card {
 public:
  static constexpr int THEMES = 5;
  void begin(int theme = 0);
  void update(float dt, const Input& in);
  void draw(Canvas& c) const;
  void drawOled(Mono& m) const;

  Mood mood() const { return state; }
  Page page() const { return current; }
  int theme() const { return themeNo; }
  float stillFor() const { return still; }   // seconds without any movement
  const Blob& blob() const { return pet; }

 private:
  static constexpr int TRACE = 120;
  Blob pet;
  Mood state = Mood::Calm;
  Page current = Page::Blob;
  int themeNo = 0;
  float time = 0, still = 0, shake = 0, moodT = 0, flatT = 0, flipT = 0, traceT = 0;
  float avgR = 0, avgU = 1, avgO = 0;
  int8_t trace[TRACE];
  int traceAt = 0;
  uint32_t rng = 2463534242u;

  float random(float lo, float hi);
  void setMood(Mood m) { if (m != state) { state = m; moodT = 0; } }
  void think(float dt, const Input& in);
  void drawScene(Canvas& c) const;
  void drawId(Canvas& c) const;
  void drawLink(Canvas& c) const;
};
