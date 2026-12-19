#include "Card.h"
#include "QrCode.h"
#include "config.h"

struct Theme {
  uint32_t skyTop, skyLow, sun, hillFar, hillNear, branch, leaf;
  BlobColors blob;
};
static const Theme LOOKS[Card::THEMES] = {
  // Black, minty Blob
  {0x000000, 0x14161B, 0xE9ECEF, 0x1F232A, 0x0E1013, 0x4B515B, 0x3FA37F,
   {0x5EE6B0, 0xD5FFEC, 0x2FA57E, 0xC9CED6, 0xFF9E9E}},
  // Evening, orange Blob
  {0x2B2A5A, 0xF08A6C, 0xFFE0A3, 0x7A4B7C, 0x43315F, 0x3A2438, 0x6FBF73,
   {0xFFB25E, 0xFFEFD6, 0xCF7B25, 0xF3D9A4, 0xFF8E7A}},
  // Morning, coral Blob
  {0x6EC6E8, 0xFDF0C8, 0xFFFFFF, 0x9AD0A6, 0x4E9F7A, 0x6A4630, 0x7CC36A,
   {0xFF8A75, 0xFFE0D6, 0xC7503F, 0x7A5233, 0xFFC2C2}},
  // Night, purple Blob
  {0x0D1026, 0x33306B, 0xF1F0DC, 0x232456, 0x15163A, 0x4A3A5E, 0x3D6B6E,
   {0xB79BFF, 0xF1EAFF, 0x7758CF, 0xC9BFA0, 0xFFA9D6}},
  // Candy, yellow Blob
  {0xFF9BC2, 0xFFE3EC, 0xFFFFFF, 0xF4B6D8, 0xC986C9, 0x7A3F63, 0xFF7FA5,
   {0xFFD65A, 0xFFF7D0, 0xD69A1E, 0x7A3F63, 0xFF9E80}},
};
static constexpr int BLACK = 0, NIGHT = 3;  // these two have stars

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
    case Page::Photo: drawPhotoFrame(c); break;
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

  if (space || themeNo == NIGHT || themeNo == BLACK) {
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

// Shown until you add your own photo with tools/gen_photo.py.
void Card::drawPhotoFrame(Canvas& c) const {
  const int W = Canvas::W, H = Canvas::H;
  const uint32_t back = 0x101216, person = 0x3A4049, text = 0xE9ECEF;
  c.rect(0, 0, W, H, back);
  c.disc(W / 2, 48, 19, person);
  for (int y = 74; y < H; y++)  // shoulders
    for (int x = 0; x < W; x++) {
      float u = (x - W / 2) / 43.0f, v = (y - 112) / 38.0f;
      if (u * u + v * v <= 1 || (y > 112 && fabsf(u) <= 1)) c.dot(x, y, person);
    }
  c.centred("YOUR PHOTO", W / 2, 97, text);
  c.centred("GOES HERE", W / 2, 108, text);
}

void Card::drawLink(Canvas& c) const {
  const int W = Canvas::W, quiet = 4;
  int k = W / (QR_SIZE + 2 * quiet);
  if (k < 1) k = 1;
  int box = (QR_SIZE + 2 * quiet) * k, x0 = (W - box) / 2, y0 = 70 - box / 2;
  c.rect(0, 0, W, Canvas::H, 0xFFFFFF);
  c.centred("SCAN ME", W / 2, 10, 0x000000);  // black on white, or phones can't read it
  for (int y = 0; y < QR_SIZE; y++)
    for (int x = 0; x < QR_SIZE; x++)
      if (QR_ROWS[y][x >> 3] >> (7 - (x & 7)) & 1) c.rect(x0 + (x + quiet) * k, y0 + (y + quiet) * k, k, k, 0x000000);
  c.centred(CARD_LINK_LABEL, W / 2, 123, 0x000000);
}

// ---------------- Small screen ----------------
void Card::drawOled(Mono& m) const {
  m.clear();
  static const char* const SAYS[] = {"HELLO, I'M", "WHEEEEE!", "SO DIZZY...", "NO GRAVITY", "WRONG WAY UP!", "OH! HI!", "ZZZ..."};
  const char* top = current == Page::Photo ? SAYS[0] : current == Page::Link ? "SCAN THE CODE" : SAYS[(int)state];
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
