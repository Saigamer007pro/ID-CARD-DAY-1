#include "Blob.h"

// ---------------- Tuning ----------------
static constexpr float STEP = 1.0f / 240;   // physics runs at 240 steps a second
static constexpr float GRAVITY = 900.0f;    // px/s^2 for 1 g
static constexpr float DAMPING = 0.9978f;   // air drag per step, lower stops him sooner
static constexpr float K_SHAPE = 0.05f;     // lower = more wobbly
static constexpr float K_EDGE = 0.5f;
static constexpr float BOUNCE = 0.55f;
static constexpr float MAX_MOVE = 4.0f;     // px per step, keeps hard shakes stable
static constexpr float TURN = 6.2831853f;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

static void restShape(int i, float& x, float& y) {  // a slightly pear-shaped drop
  float a = (float)i / Blob::N * TURN - TURN / 4;
  x = cosf(a) * Blob::R * (1.0f + 0.13f * sinf(a));
  y = sinf(a) * Blob::R * 0.97f;
}

void Blob::begin() {
  float mx = 0, my = 0;
  for (int i = 0; i < N; i++) {
    restShape(i, restX[i], restY[i]);
    mx += restX[i];
    my += restY[i];
  }
  for (int i = 0; i < N; i++) { restX[i] -= mx / N; restY[i] -= my / N; }
  for (int i = 0; i < N; i++) {
    int j = (i + 1) % N;
    restEdge[i] = hypotf(restX[j] - restX[i], restY[j] - restY[i]);
  }
  for (int i = 0; i < ROPE; i++) {
    float y = ANCHOR_Y + i * SEG;
    rope[i] = {ANCHOR_X, y, ANCHOR_X, y};
  }
  float top = ANCHOR_Y + ROPE * SEG;
  for (int i = 0; i < N; i++) {
    float x = ANCHOR_X + restX[i], y = top + restY[i] - restY[0];
    ring[i] = {x, y, x, y};
  }
  vx = vy = theta = spare = 0;
  centre();
}

void Blob::centre() {
  float sx = 0, sy = 0;
  for (auto& p : ring) { sx += p.x; sy += p.y; }
  cx = sx / N;
  cy = sy / N;
}

void Blob::push(float pvx, float pvy) {
  for (auto& p : ring) { p.px -= pvx * STEP; p.py -= pvy * STEP; }
}

void Blob::step(float h, float gx, float gy) {
  auto move = [&](P& p) {
    float dx = (p.x - p.px) * DAMPING + gx * GRAVITY * h * h;
    float dy = (p.y - p.py) * DAMPING + gy * GRAVITY * h * h;
    float d = hypotf(dx, dy);
    if (d > MAX_MOVE) { dx *= MAX_MOVE / d; dy *= MAX_MOVE / d; }
    p.px = p.x;
    p.py = p.y;
    p.x += dx;
    p.y += dy;
  };
  for (int i = 1; i < ROPE; i++) move(rope[i]);
  for (auto& p : ring) move(p);

  for (int it = 0; it < 4; it++) {
    // Keep the body's shape, turned to whichever way it is facing now.
    centre();
    float s = 0, c = 0;
    for (int i = 0; i < N; i++) {
      float x = ring[i].x - cx, y = ring[i].y - cy;
      c += restX[i] * x + restY[i] * y;
      s += restX[i] * y - restY[i] * x;
    }
    theta = atan2f(s, c);
    float ct = cosf(theta), st = sinf(theta);
    for (int i = 0; i < N; i++) {
      float tx = cx + restX[i] * ct - restY[i] * st, ty = cy + restX[i] * st + restY[i] * ct;
      ring[i].x += (tx - ring[i].x) * K_SHAPE;
      ring[i].y += (ty - ring[i].y) * K_SHAPE;
    }
    for (int i = 0; i < N; i++) {
      P &a = ring[i], &b = ring[(i + 1) % N];
      float dx = b.x - a.x, dy = b.y - a.y, d = hypotf(dx, dy);
      if (d < 0.001f) continue;
      float k = (d - restEdge[i]) / d * 0.5f * K_EDGE;
      a.x += dx * k; a.y += dy * k;
      b.x -= dx * k; b.y -= dy * k;
    }
    // A rope can pull but not push, so it goes slack when he flies up.
    for (int i = ROPE - 1; i >= 0; i--) {
      bool last = i == ROPE - 1;
      P& a = rope[i];
      P& b = last ? ring[0] : rope[i + 1];
      float dx = b.x - a.x, dy = b.y - a.y, d = hypotf(dx, dy);
      if (d <= SEG) continue;
      float wa = i == 0 ? 0.0f : 1.0f, wb = last ? 0.12f : 1.0f;  // the body is heavy
      float k = (d - SEG) / d / (wa + wb);
      a.x += dx * k * wa;
      a.y += dy * k * wa;
      if (last) {  // pull the whole body along, not just the point that is tied on
        for (int n = 0; n < N; n++) {
          float w = n == 0 ? wb : wb * 0.75f;
          ring[n].x -= dx * k * w;
          ring[n].y -= dy * k * w;
        }
      } else {
        b.x -= dx * k * wb;
        b.y -= dy * k * wb;
      }
    }
  }
  rope[0] = {ANCHOR_X, ANCHOR_Y, ANCHOR_X, ANCHOR_Y};

  auto walls = [](P& p) {
    auto hit = [](float& v, float& pv, float lo, float hi) {
      if (v >= lo && v <= hi) return;
      float speed = v - pv;
      v = v < lo ? lo : hi;
      pv = v + speed * BOUNCE;
    };
    hit(p.x, p.px, 1, Canvas::W - 2);
    hit(p.y, p.py, 1, Canvas::H - 2);
  };
  for (int i = 1; i < ROPE; i++) walls(rope[i]);
  for (auto& p : ring) walls(p);
}

void Blob::update(float dt, float gx, float gy) {
  dt = clampf(dt, 0.0f, 0.05f);
  gx = clampf(gx, -4, 4);
  gy = clampf(gy, -4, 4);
  spare += dt;
  float ox = cx, oy = cy, moved = 0;
  while (spare >= STEP) {
    step(STEP, gx, gy);
    spare -= STEP;
    moved += STEP;
  }
  centre();
  if (moved > 0) {
    vx = (cx - ox) / moved;
    vy = (cy - oy) / moved;
  }
}

// ---------------- Drawing ----------------
void Blob::body(Canvas& c, const float* xs, const float* ys, float cx, float cy, float a, const BlobColors& col) {
  // One span per row is enough, because the body never folds over itself.
  static int16_t lo[Canvas::H + 2], hi[Canvas::H + 2];
  for (int y = 0; y < Canvas::H + 2; y++) { lo[y] = 999; hi[y] = -999; }
  for (int y = 0; y < Canvas::H; y++) {
    float fy = y + 0.01f;
    for (int i = 0; i < N; i++) {
      int j = (i + 1) % N;
      if ((ys[i] <= fy) == (ys[j] <= fy)) continue;
      int x = (int)lroundf(xs[i] + (xs[j] - xs[i]) * (fy - ys[i]) / (ys[j] - ys[i]));
      if (x < lo[y + 1]) lo[y + 1] = x;
      if (x > hi[y + 1]) hi[y + 1] = x;
    }
  }
  auto inside = [&](int x, int y) { return y >= -1 && y <= Canvas::H && x >= lo[y + 1] && x <= hi[y + 1]; };
  float ct = cosf(a), st = sinf(a);
  for (int y = 0; y < Canvas::H; y++)
    for (int x = lo[y + 1]; x <= hi[y + 1]; x++) {
      bool edge = !inside(x - 1, y) || !inside(x + 1, y) || !inside(x, y - 1) || !inside(x, y + 1);
      float dx = x - cx, dy = y - cy;
      float u = dx * ct + dy * st, v = -dx * st + dy * ct;  // in the body's own directions
      uint32_t k = col.body;
      if (edge || u * u * 0.8f + (v + 5) * (v + 5) > 400) k = col.dark;
      else if ((u + 7) * (u + 7) + (v + 9) * (v + 9) < 6 || (u + 11) * (u + 11) + (v + 4) * (v + 4) < 2) k = col.light;
      c.dot(x, y, k);
    }
}

void Blob::face(Canvas& c, float cx, float cy, float a, float lookX, float lookY, const BlobColors& col, Mood mood, float t) {
  const uint32_t ink = 0x1B2433, white = 0xFFFFFF;
  float ct = cosf(a), st = sinf(a);
  int x, y;
  auto at = [&](float u, float v) {
    x = (int)lroundf(cx + u * ct - v * st + lookX);
    y = (int)lroundf(cy + u * st + v * ct + lookY);
  };
  bool blink = fmodf(t, 3.7f) < 0.12f;
  for (int s = -1; s <= 1; s += 2) {
    at(s * 10.0f, 5);
    c.rect(x - 1, y, 3, 2, col.cheek);
    at(s * 6.0f, 0);
    switch (mood) {
      case Mood::Asleep:
        c.rect(x - 2, y + 1, 5, 1, ink);
        break;
      case Mood::Dizzy:
        for (int i = -2; i <= 2; i++) { c.dot(x + i, y + i, ink); c.dot(x + i, y - i, ink); }
        break;
      case Mood::Whee:  // ^ ^
        for (int i = -2; i <= 2; i++) c.rect(x + i, y - 1 + (i < 0 ? -i : i), 1, 2, ink);
        break;
      case Mood::Surprised:
      case Mood::UpsideDown:
        c.disc(x, y, 3, white);
        c.rect(x - 1, y - 1, 2, 2, ink);
        break;
      default:
        if (blink) c.rect(x - 1, y, 3, 1, ink);
        else { c.rect(x - 1, y - 2, 3, 5, ink); c.dot(x - 1, y - 2, white); }
    }
  }
  at(0, 6);
  switch (mood) {
    case Mood::Whee:
      c.rect(x - 3, y - 1, 7, 2, ink); c.rect(x - 2, y + 1, 5, 2, ink); c.rect(x - 1, y + 2, 3, 1, 0xE8647A);
      break;
    case Mood::Surprised: c.rect(x - 1, y, 3, 3, ink); break;
    case Mood::Dizzy:
      for (int i = -4; i <= 4; i++) c.dot(x + i, y + ((i + 8) / 2 & 1), ink);
      break;
    case Mood::UpsideDown: c.rect(x - 2, y, 5, 1, ink); c.dot(x - 3, y + 1, ink); c.dot(x + 3, y + 1, ink); break;
    case Mood::Asleep: c.rect(x - 1, y, 3, 1 + (sinf(t * 2) > 0), ink); break;
    default: c.rect(x - 2, y + 1, 5, 1, ink); c.dot(x - 3, y, ink); c.dot(x + 3, y, ink);
  }
}

void Blob::draw(Canvas& c, const BlobColors& col, Mood mood, float t) const {
  for (int i = 0; i < ROPE; i++) {
    const P &a = rope[i], &b = i == ROPE - 1 ? ring[0] : rope[i + 1];
    c.line(a.x, a.y, b.x, b.y, 2, col.rope);
  }
  float xs[N], ys[N];
  for (int i = 0; i < N; i++) { xs[i] = ring[i].x; ys[i] = ring[i].y; }
  body(c, xs, ys, cx, cy, theta, col);
  c.disc((int)lroundf(ring[0].x), (int)lroundf(ring[0].y), 1, col.rope);  // the knot
  face(c, cx, cy, theta, clampf(vx * 0.02f, -3, 3), clampf(vy * 0.015f, -2, 2), col, mood, t);

  if (mood == Mood::Dizzy) {  // stars going round his head
    for (int i = 0; i < 3; i++) {
      float a = t * 5 + i * TURN / 3;
      int x = (int)(cx + cosf(a) * 19), y = (int)(cy - 19 + sinf(a) * 4);
      c.rect(x - 1, y, 3, 1, 0xFFE27A);
      c.rect(x, y - 1, 1, 3, 0xFFE27A);
    }
  } else if (mood == Mood::Asleep) {
    for (int i = 0; i < 2; i++) {
      float u = fmodf(t * 0.45f + i * 0.5f, 1.0f);
      c.text("Z", (int)(cx + 15 + u * 9), (int)(cy - 12 - u * 20), 0xFFFFFF, u < 0.5f ? FONT_TINY : FONT_BIG);
    }
  }
}

void Blob::portrait(Canvas& c, int cx, int cy, const BlobColors& col, float t) {
  float xs[N], ys[N];
  for (int i = 0; i < N; i++) { restShape(i, xs[i], ys[i]); xs[i] += cx; ys[i] += cy; }
  body(c, xs, ys, cx, cy, 0, col);
  face(c, cx, cy, 0, 0, 0, col, Mood::Calm, t);
}
