// Blob: a jelly pet hanging from a rope.
//
// The body is a ring of points joined by springs, and the rope is a chain of
// points. Gravity comes from the tilt sensor, so walking, tilting and shaking
// the card are what make him swing.
#pragma once
#include "Gfx.h"

enum class Mood : uint8_t { Calm, Whee, Dizzy, Floating, UpsideDown, Surprised, Asleep };

struct BlobColors { uint32_t body, light, dark, rope, cheek; };

class Blob {
 public:
  static constexpr int N = 20;       // points around the body, number 0 is the top
  static constexpr int ROPE = 7;     // rope points, number 0 is tied to the branch
  static constexpr float R = 17.0f;  // body radius in canvas pixels
  static constexpr float SEG = 6.0f; // length of one piece of rope
  static constexpr float ANCHOR_X = 60.0f, ANCHOR_Y = 15.0f;

  void begin();
  void update(float dt, float gx, float gy);  // gravity in g, x right, y down the screen
  void push(float vx, float vy);              // a sudden shove, in px/s
  void draw(Canvas& c, const BlobColors& col, Mood mood, float time) const;
  // Passport photo version: standing still and looking straight at the camera.
  static void portrait(Canvas& c, int cx, int cy, const BlobColors& col, float time);

  float x() const { return cx; }
  float y() const { return cy; }
  float speed() const { return sqrtf(vx * vx + vy * vy); }
  float angle() const { return theta; }
  // How far he is swinging from straight down, in radians (for the OLED line).
  float swing() const { return atan2f(cx - ANCHOR_X, cy - ANCHOR_Y); }

 private:
  struct P { float x, y, px, py; };
  P ring[N], rope[ROPE];
  float restX[N], restY[N], restEdge[N];
  float cx = 0, cy = 0, vx = 0, vy = 0, theta = 0, spare = 0;
  void step(float h, float gx, float gy);
  void centre();
  static void body(Canvas& c, const float* xs, const float* ys, float cx, float cy, float a, const BlobColors& col);
  static void face(Canvas& c, float cx, float cy, float a, float lookX, float lookY, const BlobColors& col, Mood mood, float time);
};
