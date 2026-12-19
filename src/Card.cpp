#include "Card.h"
#include "Portrait.h"
#include "QrCode.h"
#include "config.h"

struct Theme {
  uint32_t skyTop, skyLow, sun, hillFar, hillNear, branch, leaf, paper, ink, dim, accent;
  BlobColors blob;
};
static const Theme LOOKS[Card::THEMES] = {
  // Evening, minty Blob
  {0x2B2A5A, 0xF08A6C, 0xFFE0A3, 0x7A4B7C, 0x43315F, 0x3A2438, 0x6FBF73, 0xFBF1DC, 0x2B2440, 0x9A8C98, 0xC9431F,
   {0x5EE6B0, 0xD5FFEC, 0x2FA57E, 0xF3D9A4, 0xFF9E9E}},
  // Morning, coral Blob
  {0x6EC6E8, 0xFDF0C8, 0xFFFFFF, 0x9AD0A6, 0x4E9F7A, 0x6A4630, 0x7CC36A, 0xF4FBF6, 0x17384A, 0x7C9AA3, 0x1A7390,
   {0xFF8A75, 0xFFE0D6, 0xC7503F, 0x7A5233, 0xFFC2C2}},
  // Desert, blue Blob
  {0xF2A65A, 0xFCE3B4, 0xFFF6D8, 0xDB8A4D, 0xB0603A, 0x5B3322, 0x8AA04B, 0xFFF4E0, 0x43241A, 0xA98467, 0xA8401F,
   {0x62B6F0, 0xDDF2FF, 0x2F74B5, 0x7A4A2C, 0xFFA7B5}},
  // Night, purple Blob
  {0x0D1026, 0x33306B, 0xF1F0DC, 0x232456, 0x15163A, 0x4A3A5E, 0x3D6B6E, 0xE9E7FB, 0x1A1838, 0x8582AB, 0x5B41DB,
   {0xB79BFF, 0xF1EAFF, 0x7758CF, 0xC9BFA0, 0xFFA9D6}},
  // Candy, yellow Blob
  {0xFF9BC2, 0xFFE3EC, 0xFFFFFF, 0xF4B6D8, 0xC986C9, 0x7A3F63, 0xFF7FA5, 0xFFF3F8, 0x4A1F3D, 0xB58BA5, 0xC92C68,
   {0xFFD65A, 0xFFF7D0, 0xD69A1E, 0x7A3F63, 0xFF9E80}},
};
static constexpr int NIGHT = 3;

static uint32_t mix(uint32_t a, uint32_t b, float u) {
  uint32_t o = 0;
  for (int s = 0; s <= 16; s += 8) {
    int x = (a >> s) & 255, y = (b >> s) & 255;
    o |= (uint32_t)(x + (y - x) * u) << s;
  }
  return o;
}

float Card::random(float lo, float hi) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return lo + (hi - lo) * (rng % 10001) / 10000.0f;
}

void Card::begin(int t) {
  themeNo = t >= 0 && t < THEMES ? t : 0;
  memset(trace, 0, sizeof(trace));
  pet.begin();
}

void Card::update(float dt, const Input& in) {
  time += dt;
  moodT += dt;
  // The sensor feels the push that holds the card up, so gravity is the opposite.
  pet.update(dt, -in.right, in.up);

  if (in.pagePressed) current = (Page)(((int)current + 1) % (int)Page::COUNT);
  if (in.pokeHeld) themeNo = (themeNo + 1) % THEMES;
  if (in.pokePressed) {
    current = Page::Blob;
    pet.push(random(0, 1) < 0.5f ? -330 : 330, random(-160, -60));
    if (state != Mood::Dizzy) { setMood(Mood::Surprised); moodT = 0; }
  }
  think(dt, in);
  if (in.pagePressed || in.pokePressed || in.pokeHeld) still = 0;

  traceT += dt;
  if (traceT > 0.05f) {
    traceT = 0;
    float v = pet.swing() * 6;
    trace[traceAt] = (int8_t)lroundf(v < -6 ? -6 : v > 6 ? 6 : v);
    traceAt = (traceAt + 1) % TRACE;
  }
}

void Card::think(float dt, const Input& in) {
  // Movement = how different this reading is from the recent average.
  float k = fminf(1, dt * 3);
  avgR += (in.right - avgR) * k;
  avgU += (in.up - avgU) * k;
  avgO += (in.out - avgO) * k;
  float a = in.right - avgR, b = in.up - avgU, c = in.out - avgO;
  float motion = sqrtf(a * a + b * b + c * c);
  shake += (motion - shake) * fminf(1, dt * 2);
  if (motion > 0.06f) still = 0;
  else still += dt;

  float flat = sqrtf(avgR * avgR + avgU * avgU);
  flatT = flat < 0.35f ? flatT + dt : 0;
  flipT = avgU < -0.6f ? flipT + dt : 0;

  if (shake > 0.85f) { setMood(Mood::Dizzy); moodT = 0; return; }
  if (state == Mood::Dizzy && moodT < 3.5f) return;
  if (still > NAP_AFTER_S) { setMood(Mood::Asleep); return; }
  if (state == Mood::Asleep) { setMood(Mood::Surprised); return; }
  if (state == Mood::Surprised && moodT < 1.1f) return;
  if (flipT > 0.4f) { setMood(Mood::UpsideDown); return; }
  if (flatT > 0.4f) { setMood(Mood::Floating); return; }
  bool fast = pet.speed() > (state == Mood::Whee ? 45 : 110);
  if (fast || (state == Mood::Whee && moodT < 0.8f)) setMood(Mood::Whee);
  else setMood(Mood::Calm);
}

// ---------------- Big screen ----------------
void Card::draw(Canvas& c) const {
  switch (current) {
    case Page::Id: drawId(c); break;
    case Page::Link: drawLink(c); break;
    default:
      drawScene(c);
      pet.draw(c, LOOKS[themeNo].blob, state, time);
  }
}

void Card::drawScene(Canvas& c) const {
  const Theme& t = LOOKS[themeNo];
  const int W = Canvas::W, H = Canvas::H;
  bool space = state == Mood::Floating;  // lying flat there is no "down", so he is in space
  static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  uint32_t band[9];
  for (int i = 0; i < 9; i++) band[i] = space ? mix(0x070812, 0x1C1740, i / 8.0f) : mix(t.skyTop, t.skyLow, i / 8.0f);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) c.dot(x, y, band[(int)(y * 7.9f / H + BAYER[y & 3][x & 3] / 16.0f)]);

  if (space || themeNo == NIGHT) {
    for (uint32_t i = 0; i < 34; i++) {
      uint32_t h = i * 2654435761u;
      bool on = ((int)(time * 2) + i) % 7 != 0;
      c.dot((h >> 4) % W, (h >> 15) % (space ? H : 95), on ? 0xFFFFFF : 0x8C8AB8);
    }
  }
  if (space) {  // a planet with a ring
    c.disc(94, 108, 11, 0xE2916B);
    c.disc(91, 105, 7, 0xF2B48C);
    c.line(77, 114, 111, 102, 1, 0xF7DDBB);
  } else {
    c.disc(92, 46, 10, t.sun);
    if (themeNo == NIGHT) c.disc(96, 43, 8, mix(t.skyTop, t.skyLow, 0.3f));
    for (int x = 0; x < W; x++) {
      int far = 106 + (int)(7 * sinf(x * 0.055f + 0.6f) + 3 * sinf(x * 0.13f));
      int near = 122 + (int)(6 * sinf(x * 0.047f + 3.1f) + 2 * sinf(x * 0.19f));
      c.rect(x, far, 1, near - far, t.hillFar);
      c.rect(x, near, 1, H - near, t.hillNear);
    }
  }
  // the branch he hangs from
  c.rect(0, 7, 30, 9, t.branch);
  c.rect(30, 9, 54, 5, t.branch);
  c.rect(84, 10, 20, 3, t.branch);
  c.rect(104, 10, 9, 2, t.branch);
  static const int8_t LEAF[][2] = {{20, 6}, {36, 7}, {46, 15}, {76, 8}, {88, 15}, {100, 8}, {112, 11}};
  for (int i = 0; i < 7; i++) {
    int sway = sinf(time * 1.3f + i) > 0.5f;
    c.disc(LEAF[i][0] + sway, LEAF[i][1], 3, t.leaf);
    c.rect(LEAF[i][0] - 1 + sway, LEAF[i][1] - 1, 2, 1, mix(t.leaf, 0xFFFFFF, 0.45f));
  }
  c.rect(58, 8, 4, 7, t.blob.rope);
}

void Card::drawId(Canvas& c) const {
  const Theme& t = LOOKS[themeNo];
  const int W = Canvas::W, H = Canvas::H;
  c.rect(0, 0, W, H, t.paper);
  c.rect(0, 0, W, 26, t.accent);
  c.rect(0, 26, W, 2, t.ink);
  c.centred(CARD_TITLE, W / 2, 12, t.paper);

  const int px = 12, py = 36, ps = 48;  // photo
  c.rect(px - 2, py - 2, ps + 4, ps + 4, t.ink);
  c.rect(px, py, ps, ps, mix(t.accent, t.paper, 0.7f));
#if PORTRAIT_SIZE
  for (int y = 0; y < ps; y++)
    for (int x = 0; x < ps; x++)
      c.px[(py + y) * W + px + x] = PORTRAIT[(y * PORTRAIT_SIZE / ps) * PORTRAIT_SIZE + x * PORTRAIT_SIZE / ps];
#else
  for (int y = 6; y < ps; y += 8) c.rect(px, py + y, ps, 1, mix(t.accent, t.paper, 0.55f));
  Blob::portrait(c, px + ps / 2, py + ps / 2 + 3, t.blob, time);
#endif
  const int fx = 68;
  c.text("CARD", fx, 36, t.dim, FONT_TINY);
  c.text(CARD_NUMBER, fx, 43, t.ink);
  c.text("ISSUED", fx, 56, t.dim, FONT_TINY);
  c.text(CARD_ISSUED, fx, 63, t.ink);
  c.text("PET", fx, 76, t.dim, FONT_TINY);
  c.text("BLOB", 83, 75, t.ink);

  int k = Canvas::fitScale(CARD_NAME, W - 16, 2);
  c.centred(CARD_NAME, W / 2, 93, t.ink, FONT_BIG, k);
  c.centred(CARD_ROLE, W / 2, 111, t.accent, FONT_TINY);
  uint32_t h = 2166136261u;  // decorative bars made from the name
  const char* s = CARD_NAME;
  for (int x = 24; x < W - 24;) {
    h = (h ^ (uint8_t)*s) * 16777619u;
    if (*++s == 0) s = CARD_NAME;
    int bar = 1 + ((h >> 9) & 1) + ((h >> 13) & 1);
    if (x + bar > W - 24) break;
    c.rect(x, 121, bar, 9, t.ink);
    x += bar + 1 + ((h >> 17) & 1);
  }
}

void Card::drawLink(Canvas& c) const {
  const Theme& t = LOOKS[themeNo];
  const int W = Canvas::W, quiet = 4;
  int k = W / (QR_SIZE + 2 * quiet);
  if (k < 1) k = 1;
  int box = (QR_SIZE + 2 * quiet) * k, x0 = (W - box) / 2, y0 = 70 - box / 2;
  c.rect(0, 0, W, Canvas::H, 0xFFFFFF);
  c.centred("SCAN ME", W / 2, 10, t.ink);
  for (int y = 0; y < QR_SIZE; y++)
    for (int x = 0; x < QR_SIZE; x++)
      if (QR_ROWS[y][x >> 3] >> (7 - (x & 7)) & 1) c.rect(x0 + (x + quiet) * k, y0 + (y + quiet) * k, k, k, 0x000000);
  c.centred(CARD_LINK_LABEL, W / 2, 123, t.accent);
}

// ---------------- Small screen ----------------
void Card::drawOled(Mono& m) const {
  m.clear();
  static const char* const SAYS[] = {"HELLO, I'M", "WHEEEEE!", "SO DIZZY...", "NO GRAVITY", "WRONG WAY UP!", "OH! HI!", "ZZZ..."};
  const char* top = current == Page::Id ? CARD_TITLE : current == Page::Link ? "SCAN THE CODE" : SAYS[(int)state];
  m.centred(top, 64, 4, 1);
  int k = Mono::fitScale(CARD_NAME, 124, 2);
  m.centred(CARD_NAME, 64, k == 2 ? 20 : 24, 1, FONT_BIG, k);
  m.centred(current == Page::Link ? CARD_LINK_LABEL : CARD_ROLE, 64, 39, 1, FONT_TINY);
  // a live line of how far Blob is swinging
  for (int i = 0; i < TRACE; i++) {
    int y = 55 - trace[(traceAt + i) % TRACE];
    m.dot(4 + i, y, 1);
    if (i == TRACE - 1) m.rect(3 + i, y - 1, 3, 3, 1);
  }
}
