#pragma once
#include <Fonts/TomThumb.h>

/**********************  8. CLOCK FACE + AMBIENT SCENE  ***************/
/* The middle of the screen (rows 10-20) is a living scene that changes
 * as the day progresses:
 *   06:00-18:30  a sun rises, arcs across the sky, turns orange at dusk
 *   19:00-06:00  a crescent moon drifts by, stars twinkle
 *   20:00-05:00  a sleeping cat appears with rising "Zzz"
 *   live weather clouds drift, rain falls, lightning flickers
 *   a playful sprite/vehicle wanders past now and then; sparkles on the hour */

uint32_t frameNo        = 0;
uint32_t hourBurstUntil = 0;
int      prevHour       = -1;

/* ---- scene-event director: one playful thing happens at a time ---- */
enum SceneEvent { SCN_NONE, SCN_CRITTER, SCN_CHASE, SCN_DUO,
                  SCN_BIKE, SCN_F1, SCN_ROCKET, SCN_HERO,
                  SCN_DBZ, SCN_WIZARD, SCN_SHENLONG, SCN_SNITCH };
SceneEvent sceneEvent    = SCN_NONE;
int        sceneX        = -16;
int        sceneX2       = 0;
int        sceneY        = 0;
bool       sceneActing   = false;
uint32_t   sceneActUntil = 0;
uint32_t   nextSceneAt   = 15000;
int        activeSprite  = 0;
int        duoPhase      = 0;   // 0=approach, 1=paused/high-five, 2=retreat

bool       nightFlutterOn     = false;
int        nightFlutterX      = -6;
uint32_t   nextNightFlutterAt = 20000;

uint8_t prng8(uint16_t n) { n ^= n << 7; n ^= n >> 9; n *= 31; return n & 0xFF; }

/* reserved for a future "anniversary" celebration theme — not used by the
   default clock scene (kept small so it's cheap to re-enable later). */
void drawHeart(int x, int y, uint16_t c) {
  dma->drawPixel(x + 1, y, c);     dma->drawPixel(x + 3, y, c);
  dma->drawFastHLine(x, y + 1, 5, c);
  dma->drawFastHLine(x + 1, y + 2, 3, c);
  dma->drawPixel(x + 2, y + 3, c);
}
/* tiny neutral 4-point sparkle — the ambient scene's accent flourish */
void drawSpark(int x, int y, uint16_t c) {
  dma->drawPixel(x, y, c);
  dma->drawPixel(x - 1, y, c);
  dma->drawPixel(x + 1, y, c);
  dma->drawPixel(x, y - 1, c);
  dma->drawPixel(x, y + 1, c);
}
void drawZ(int x, int y, uint16_t c) {          // tiny 3x3 "z"
  dma->drawFastHLine(x, y, 3, c);
  dma->drawPixel(x + 1, y + 1, c);
  dma->drawFastHLine(x, y + 2, 3, c);
}
void drawCat(int x, int y, uint16_t c) {        // sleeping kitty, ~8x5
  dma->fillRect(x, y + 2, 6, 2, c);             // body
  dma->fillRect(x + 4, y, 3, 3, c);             // head
  dma->drawPixel(x + 4, y - 1, c);              // ears
  dma->drawPixel(x + 6, y - 1, c);
  dma->drawPixel(x - 1, y + 1, c);              // tail tip
  dma->drawPixel(x - 1, y + 2, c);
}
void drawCloud(int x, int y, uint16_t c) {
  if (x < -8 || x > PANEL_W) return;
  dma->fillRoundRect(x, y + 1, 7, 3, 1, c);
  dma->fillRect(x + 2, y, 3, 2, c);
}
/* A recognizable little cat, ~11 wide x 9 tall, facing right.
   Pointy ears, round head with eyes, arched back, curved up tail,
   and a 2-frame leg walk cycle. jump>0 lifts + tucks the legs. */
void drawWalkCat(int x, int y, uint16_t c, bool stepA, int jump) {
  uint16_t face = dma->color565(255, 225, 235);   // lighter muzzle
  uint16_t eye  = dma->color565(160, 100, 190);
  uint16_t nose = dma->color565(255, 120, 150);
  y -= jump;
  // curved tail sweeping up behind
  dma->drawPixel(x,     y - 2, c);
  dma->drawPixel(x - 1, y - 3, c);
  dma->drawPixel(x - 1, y - 5, c);
  dma->drawPixel(x,     y - 6, c);
  dma->drawPixel(x + 1, y - 6, c);
  // body (arched back)
  dma->fillRect(x + 1, y - 3, 7, 3, c);
  dma->drawFastHLine(x + 2, y - 4, 5, c);         // hump of the back
  // head
  dma->fillRect(x + 7, y - 5, 4, 4, c);
  dma->drawPixel(x + 10, y - 2, face);            // muzzle
  dma->drawPixel(x + 9,  y - 2, face);
  // pointy ears
  dma->drawPixel(x + 7, y - 6, c);
  dma->drawPixel(x + 10, y - 6, c);
  // eyes + nose
  dma->drawPixel(x + 8,  y - 4, eye);
  dma->drawPixel(x + 10, y - 4, eye);
  dma->drawPixel(x + 11, y - 3, nose);
  // whisker
  dma->drawPixel(x + 12, y - 2, face);
  // legs (walk cycle / tucked when jumping)
  if (jump) {
    dma->drawPixel(x + 2, y, c);
    dma->drawPixel(x + 6, y, c);
  } else if (stepA) {
    dma->drawFastVLine(x + 2, y, 2, c);
    dma->drawFastVLine(x + 6, y, 2, c);
  } else {
    dma->drawFastVLine(x + 3, y, 2, c);
    dma->drawFastVLine(x + 5, y, 2, c);
  }
}

/* ---------- SPRITE MENAGERIE v2 — each has a themed ACTIVITY ----------
   acting=false: normal walk cycle. acting=true: sprite pauses mid-scene
   and performs a small themed idle animation (dig, munch, slide, etc). */
typedef void (*SpriteFn)(int, int, uint32_t, bool);

void sprBunny(int x, int y, uint32_t f, bool acting) {
  uint16_t b = dma->color565(240, 240, 250), p = dma->color565(255, 160, 190),
           carrot = dma->color565(255, 150, 60), leaf = dma->color565(120, 200, 100);
  if (acting) {                                  // munching a carrot
    dma->fillRect(x + 1, y - 4, 5, 4, b);
    dma->drawFastVLine(x + 1, y - 8, 4, b);
    dma->drawFastVLine(x + 4, y - 8, 4, b);
    dma->drawPixel(x + 1, y - 8, p); dma->drawPixel(x + 4, y - 8, p);
    dma->drawPixel(x + 5, y - 3, dma->color565(160, 100, 190));
    int bite = (f / 6) % 3;
    dma->fillRect(x + 6, y - 2, 2, 3 - bite, carrot);
    if (bite < 2) dma->drawPixel(x + 6, y - 3, leaf);
    return;
  }
  int hop = ((f / 4) % 2) ? 2 : 0;  y -= hop;
  dma->fillRect(x + 1, y - 4, 5, 4, b);
  dma->drawFastVLine(x + 1, y - 8, 4, b);
  dma->drawFastVLine(x + 4, y - 8, 4, b);
  dma->drawPixel(x + 1, y - 8, p);
  dma->drawPixel(x + 4, y - 8, p);
  dma->drawPixel(x + 5, y - 3, dma->color565(160, 100, 190));
  dma->fillCircle(x + 6, y, 1, b);
  if (!hop) { dma->drawPixel(x + 1, y, b); dma->drawPixel(x + 5, y, b); }
}

void sprPenguin(int x, int y, uint32_t f, bool acting) {
  uint16_t bk = dma->color565(50, 60, 90), wh = dma->color565(240, 245, 255),
           bl = dma->color565(255, 170, 60), ice = dma->color565(180, 220, 255);
  if (acting) {                                  // belly-slide!
    int slide = (f / 3) % 8;
    dma->drawFastHLine(x - 2, y, 12, ice);        // ice patch
    dma->fillRect(x + 1 + slide / 3, y - 3, 6, 3, bk);  // low, sliding pose
    dma->fillRect(x + 2 + slide / 3, y - 2, 4, 2, wh);
    dma->drawPixel(x + slide, y, wh);             // motion spark
    return;
  }
  bool wobble = (f / 5) % 2;
  dma->fillRect(x + 1, y - 7, 6, 7, bk);
  dma->fillRect(x + 2, y - 4, 4, 4, wh);
  dma->drawPixel(x + 3, y - 6, wh);
  dma->drawPixel(x + 5, y - 6, wh);
  dma->drawPixel(x + 4, y - 5, bl);
  dma->drawPixel(wobble ? x : x + 1, y - 3, bk);
  dma->drawPixel(x + 7, y - 3, bk);
  dma->drawPixel(x + 2, y, bl);
  dma->drawPixel(x + 5, y, bl);
}

void sprFrog(int x, int y, uint32_t f, bool acting) {
  uint16_t g = dma->color565(120, 210, 120), d = dma->color565(70, 160, 80),
           tongue = dma->color565(255, 130, 150);
  if (acting) {                                  // tongue-flick catch
    int flick = (f / 4) % 6;
    int tl = (flick < 3) ? flick * 3 : (6 - flick) * 3;
    dma->fillRect(x + 1, y - 4, 6, 4, g);
    dma->drawPixel(x + 1, y - 5, dma->color565(60, 100, 190));
    dma->drawPixel(x + 5, y - 5, dma->color565(60, 100, 190));
    if (tl > 0) dma->drawFastHLine(x + 6, y - 2, tl, tongue);
    dma->drawPixel(x, y, g); dma->drawPixel(x + 7, y, g);
    return;
  }
  int hop = ((f / 4) % 3 == 0) ? 3 : 0;  y -= hop;
  dma->fillRect(x + 1, y - 4, 6, 4, g);
  dma->drawPixel(x + 1, y - 5, g);
  dma->drawPixel(x + 5, y - 5, g);
  dma->drawPixel(x + 1, y - 5, dma->color565(240, 255, 240));
  dma->drawPixel(x + 5, y - 5, dma->color565(240, 255, 240));
  dma->drawPixel(x + 1, y - 5, dma->color565(60, 100, 190));
  dma->drawPixel(x + 5, y - 5, dma->color565(60, 100, 190));
  dma->drawFastHLine(x + 2, y - 2, 3, d);
  if (hop) { dma->drawPixel(x, y - 1, g); dma->drawPixel(x + 7, y - 1, g); }
  else     { dma->drawPixel(x, y, g);     dma->drawPixel(x + 7, y, g); }
}

void sprGhost(int x, int y, uint32_t f, bool acting) {
  uint16_t g = dma->color565(225, 225, 245), e = dma->color565(160, 165, 220);
  if (acting) {                                  // spin a playful "boo" loop
    int spin = (f / 4) % 4;
    int wob = (spin == 1 || spin == 3) ? 1 : 0;
    dma->fillRoundRect(x + 1 - wob, y - 8, 6, 6, 2, g);
    dma->fillRect(x + 1 - wob, y - 3, 6, 2, g);
    dma->drawPixel(x + 3 - wob, y - 6, e);
    dma->drawPixel(x + 5 - wob, y - 6, e);
    return;
  }
  int bob = ((f / 5) % 2) ? 1 : 0;  y -= bob;
  dma->fillRoundRect(x + 1, y - 7, 6, 6, 2, g);
  dma->fillRect(x + 1, y - 2, 6, 2, g);
  dma->drawPixel(x + 1, y, ((f / 3) % 2) ? g : 0);
  dma->drawPixel(x + 3, y, ((f / 3) % 2) ? 0 : g);
  dma->drawPixel(x + 5, y, ((f / 3) % 2) ? g : 0);
  dma->drawPixel(x + 3, y - 5, e);
  dma->drawPixel(x + 5, y - 5, e);
}

void sprDuck(int x, int y, uint32_t f, bool acting) {
  uint16_t yl = dma->color565(255, 220, 90), bl = dma->color565(255, 150, 40),
           e = dma->color565(140, 85, 45), water = dma->color565(120, 190, 255);
  if (acting) {                                  // paddling in a puddle
    dma->fillRoundRect(x - 3, y, 12, 3, 1, water);
    int bob = (f / 5) % 2;
    dma->fillRect(x + 1, y - 5 + bob, 5, 5, yl);
    dma->fillRect(x + 4, y - 7 + bob, 3, 3, yl);
    dma->drawPixel(x + 6, y - 6 + bob, e);
    dma->drawFastHLine(x + 7, y - 5 + bob, 2, bl);
    dma->drawPixel(x - 1, y + 1, water);          // ripple
    dma->drawPixel(x + 8, y + 1, water);
    return;
  }
  bool step = (f / 5) % 2;
  dma->fillRect(x + 1, y - 5, 5, 5, yl);
  dma->fillRect(x + 4, y - 7, 3, 3, yl);
  dma->drawPixel(x + 6, y - 6, e);
  dma->drawFastHLine(x + 7, y - 5, 2, bl);
  dma->drawPixel(step ? x + 2 : x + 3, y, bl);
  dma->drawPixel(x + 4, y, bl);
}

void sprRobot(int x, int y, uint32_t f, bool acting) {
  uint16_t m = dma->color565(150, 200, 230), d = dma->color565(90, 130, 170),
           e = dma->color565(120, 255, 220);
  if (acting) {                                  // radar scan + beep
    dma->fillRect(x + 1, y - 7, 6, 4, m);
    dma->drawPixel(x + 2, y - 5, e); dma->drawPixel(x + 5, y - 5, e);
    dma->fillRect(x + 2, y - 3, 4, 3, d);
    dma->drawPixel(x + 2, y, m); dma->drawPixel(x + 5, y, m);
    int r = (f / 3) % 5;                          // expanding scan arcs
    if (r > 0) { dma->drawPixel(x + 3 - r, y - 8, e); dma->drawPixel(x + 4 + r, y - 8, e); }
    return;
  }
  bool step = (f / 5) % 2;
  dma->drawFastVLine(x + 3, y - 9, 2, d);
  dma->drawPixel(x + 3, y - 10, e);
  dma->fillRect(x + 1, y - 7, 6, 4, m);
  dma->drawPixel(x + 2, y - 5, e);
  dma->drawPixel(x + 5, y - 5, e);
  dma->fillRect(x + 2, y - 3, 4, 3, d);
  dma->drawPixel(step ? x + 2 : x + 3, y, m);
  dma->drawPixel(step ? x + 5 : x + 4, y, m);
}

void sprBuddy(int x, int y, uint32_t f, bool acting) {
  uint16_t bd = dma->color565(255, 215, 90), gg = dma->color565(200, 210, 225),
           pt = dma->color565(90, 130, 220), e = dma->color565(50, 190, 195),
           spark = dma->color565(255, 240, 180);
  if (acting) {                                   // little happy dance
    int sway = ((f / 4) % 4);
    int lean = (sway == 1) ? 1 : (sway == 3) ? -1 : 0;
    dma->fillRoundRect(x + 1 + lean, y - 8, 6, 8, 2, bd);
    dma->fillRect(x + 1 + lean, y - 3, 6, 3, pt);
    dma->drawFastHLine(x + 1 + lean, y - 6, 6, gg);
    dma->fillCircle(x + 3 + lean, y - 6, 1, e);
    if (sway % 2 == 0) { dma->drawPixel(x - 1, y - 9, spark); dma->drawPixel(x + 8, y - 9, spark); }
    return;
  }
  int hop = (int)(fabs(sinf(f / 6.0f)) * 4);  y -= hop;
  dma->fillRoundRect(x + 1, y - 8, 6, 8, 2, bd);
  dma->fillRect(x + 1, y - 3, 6, 3, pt);
  dma->drawFastHLine(x + 1, y - 6, 6, gg);
  dma->fillCircle(x + 3, y - 6, 1, e);
  if (!hop) { dma->drawPixel(x + 2, y, bd); dma->drawPixel(x + 5, y, bd); }
}

void sprFox(int x, int y, uint32_t f, bool acting) {
  // Fennec fox (Wüstenfuchs): warm sandy fur, cream belly/tail-tip, HUGE ears
  uint16_t fur   = dma->color565(245, 185, 115);
  uint16_t dark  = dma->color565(200, 125, 65);
  uint16_t cream = dma->color565(255, 242, 218);
  uint16_t earIn = dma->color565(255, 145, 155);
  uint16_t eye   = dma->color565(30, 20, 20);
  int hop = acting ? ((f / 3) % 2) : 0;
  int earWig = acting ? (((f / 2) % 2) ? 1 : 0) : 0;
  y -= hop;

  // Fluffy tail with cream tip
  int tw = (f / 5) % 2;
  dma->drawFastHLine(x - 3, y - 3 - tw, 3, fur);
  dma->drawPixel(x - 4, y - 4 - tw, cream);
  dma->drawPixel(x - 3, y - 4 - tw, fur);

  // Body & cream chest
  dma->fillRect(x, y - 4, 6, 3, fur);
  dma->drawPixel(x + 5, y - 3, cream);
  dma->drawPixel(x + 5, y - 2, cream);

  // Head & pointed snout (facing right)
  dma->fillRect(x + 4, y - 7, 5, 4, fur);
  dma->drawPixel(x + 9, y - 5, cream);           // muzzle
  dma->drawPixel(x + 10, y - 5, eye);            // tiny dark nose
  dma->drawPixel(x + 7, y - 6, eye);             // eye

  // Signature HUGE Fennec ears
  dma->drawFastVLine(x + 4, y - 11 + earWig, 4, dark);
  dma->drawFastVLine(x + 5, y - 10 + earWig, 3, earIn);
  dma->drawFastVLine(x + 7, y - 11, 4, dark);
  dma->drawFastVLine(x + 8, y - 10, 3, earIn);

  // Legs
  bool step = acting ? false : ((f / 5) % 2);
  dma->drawPixel(step ? x + 1 : x,     y - 1, dark);
  dma->drawPixel(step ? x + 1 : x,     y,     fur);
  dma->drawPixel(step ? x + 4 : x + 5, y - 1, dark);
  dma->drawPixel(step ? x + 4 : x + 5, y,     fur);

  if (acting && (f / 4) % 2 == 0)
    drawHeart(x + 11, y - 10, dma->color565(255, 110, 150));
}

SpriteFn SPRITES[] = { sprBunny, sprPenguin, sprFrog, sprGhost,
                       sprDuck, sprRobot, sprBuddy, sprFox };
const int NUM_SPRITES = 8;

/* ---------- flutter friend: butterfly (day) / firefly (night) ---------- */
void drawFlutter(int x, int y, uint32_t f, bool night) {
  uint16_t body = dma->color565(70, 60, 60);
  uint16_t wing = night ? dma->color565(200, 255, 150) : dma->color565(255, 170, 210);
  int by = y + (int)(sinf(f / 5.0f) * 2);
  dma->drawPixel(x, by, body);
  bool up = (f / 3) % 2;
  dma->drawPixel(x - 1, by + (up ? -1 : 0), wing);
  dma->drawPixel(x + 1, by + (up ? -1 : 0), wing);
  if (night) dma->drawPixel(x, by, dma->color565(230, 255, 180));  // glow core
}

/* ---------- bicycle: rider pedaling across ---------- */
void drawBike(int x, int y, uint32_t f) {
  uint16_t frame = dma->color565(230, 230, 240), wheel = dma->color565(185, 190, 205),
           rider = dma->color565(255, 150, 170), spoke = dma->color565(170, 180, 200);
  dma->drawCircle(x, y, 3, wheel);
  dma->drawCircle(x + 12, y, 3, wheel);
  int spin = (f / 2) % 4;                          // rotating spoke
  static const int8_t sxo[4] = { 0, 2, 0, -2 }, syo[4] = { -2, 0, 2, 0 };
  dma->drawPixel(x + sxo[spin], y + syo[spin], spoke);
  dma->drawPixel(x + 12 + sxo[(spin + 2) % 4], y + syo[(spin + 2) % 4], spoke);
  dma->drawLine(x, y, x + 6, y - 5, frame);         // frame triangle
  dma->drawLine(x + 6, y - 5, x + 12, y, frame);
  dma->drawLine(x + 3, y - 2, x + 6, y - 5, frame);
  dma->fillRect(x + 4, y - 10, 3, 4, rider);        // rider torso
  dma->fillCircle(x + 5, y - 12, 2, rider);         // head
  int pedal = (f / 4) % 2;                          // pedaling legs
  dma->drawPixel(x + 5 + pedal, y - 4, rider);
  dma->drawPixel(x + 7 - pedal, y - 3, rider);
}

/* ---------- F1 car: quick, low, with a speed-line trail ---------- */
void drawF1Car(int x, int y, uint32_t f) {
  uint16_t body = dma->color565(230, 40, 60), wing = dma->color565(190, 30, 55),
           wheel = dma->color565(150, 155, 170), trail = dma->color565(255, 210, 120);
  dma->fillRect(x, y - 3, 10, 2, body);             // body
  dma->fillRect(x - 2, y - 4, 2, 1, wing);          // front wing
  dma->fillRect(x + 10, y - 5, 2, 2, wing);         // rear wing
  dma->fillCircle(x + 2, y, 1, wheel);
  dma->fillCircle(x + 8, y, 1, wheel);
  dma->drawPixel(x + 5, y - 4, dma->color565(240, 240, 245));  // helmet glint
  for (int i = 1; i <= 3; i++)                      // speed streaks behind
    dma->drawFastHLine(x - 2 - i * 3, y - 3 + (i % 2), 2, trail);
}

/* ---------- rocket: launches straight up through the scene ---------- */
void drawRocket(int x, int y, uint32_t f) {
  uint16_t body = dma->color565(235, 235, 245), nose = dma->color565(255, 120, 140),
           fin = dma->color565(120, 150, 220), win = dma->color565(150, 210, 255),
           flm = dma->color565(255, 190, 80), flm2 = dma->color565(255, 120, 60);
  dma->fillTriangle(x, y - 8, x - 2, y - 4, x + 2, y - 4, nose);   // nose cone
  dma->fillRect(x - 2, y - 4, 5, 6, body);                        // body
  dma->fillCircle(x, y - 2, 1, win);                              // window
  dma->fillTriangle(x - 2, y + 2, x - 4, y + 4, x - 2, y, fin);    // fins
  dma->fillTriangle(x + 2, y + 2, x + 4, y + 4, x + 2, y, fin);
  bool flick = (f / 3) % 2;
  dma->fillTriangle(x - 1, y + 2, x + 1, y + 2, x, y + 5 + (flick?1:0),
                    flick ? flm : flm2);            // flame
  if (f % 6 == 0) dma->drawPixel(x + ((f/6)%2 ? -3 : 3), y + 6, dma->color565(120,120,130)); // smoke puff
}

/* ---------- original caped hero (NOT any licensed character) ---------- */
void drawHero(int x, int y, uint32_t f) {
  uint16_t suit = dma->color565(70, 110, 220), cape = dma->color565(220, 60, 70),
           skin = dma->color565(255, 205, 170), mask = dma->color565(255, 205, 90);
  int ripple = (f / 3) % 3 - 1;                     // cape ripple
  dma->fillTriangle(x - 1, y - 4, x - 5, y - 2 + ripple, x - 5, y + 3 + ripple, cape);
  dma->fillRect(x, y - 6, 4, 5, suit);               // torso
  dma->fillCircle(x + 2, y - 8, 2, skin);            // head
  dma->fillRect(x, y - 9, 4, 1, mask);                // mask band
  dma->drawPixel(x + 5, y - 5, skin);                // forward arm (flying pose)
  dma->drawPixel(x + 1, y, suit); dma->drawPixel(x + 3, y, suit);  // legs trailing
}

/* ---------- Dragon Ball Easter Egg: golden cloud + spiky fighter ---------- */
void drawNimbus(int x, int y, uint32_t f) {
  uint16_t cloud  = dma->color565(255, 225, 80);
  uint16_t cloud2 = dma->color565(255, 185, 45);
  uint16_t gi     = dma->color565(255, 115, 20);
  uint16_t belt   = dma->color565(45, 105, 225);
  uint16_t skin   = dma->color565(255, 210, 170);
  bool ssj = ((f / 6) % 4) == 0;                 // brief golden aura flash
  uint16_t hair   = ssj ? dma->color565(255, 240, 80) : dma->color565(25, 25, 35);
  int bob = (int)(sinf(f / 5.0f) * 1.5f);
  y += bob;

  // Flying golden cloud + sparkle trail
  dma->fillRoundRect(x, y, 10, 3, 1, cloud);
  dma->fillRect(x + 2, y - 1, 6, 1, cloud);
  dma->drawFastHLine(x - 3, y + 1, 3, cloud2);
  if ((f / 2) % 2) dma->drawPixel(x - 5, y, cloud);
  else             dma->drawPixel(x - 6, y + 2, cloud2);

  // Tiny fighter in orange gi + spiky hair
  dma->fillRect(x + 3, y - 5, 4, 4, gi);
  dma->drawFastHLine(x + 3, y - 2, 4, belt);
  dma->fillRect(x + 3, y - 8, 4, 3, skin);
  dma->drawFastHLine(x + 2, y - 9, 6, hair);
  dma->drawPixel(x + 3, y - 10, hair);
  dma->drawPixel(x + 5, y - 11, hair);
  dma->drawPixel(x + 7, y - 10, hair);

  // Glowing dragon ball orbiting ahead
  int bx = x + 13;
  int by = y - 5 + ((f / 4) % 3) - 1;
  dma->fillCircle(bx, by, 1, dma->color565(255, 165, 20));
  dma->drawPixel(bx, by, dma->color565(255, 60, 30));
  if (ssj) drawSpark(x + 5, y - 12, dma->color565(255, 245, 130));
}

/* ---------- Harry Potter Easter Egg: wizard on broom + golden snitch ---------- */
void drawBroomWizard(int x, int y, uint32_t f) {
  uint16_t stick   = dma->color565(145, 90, 45);
  uint16_t bristle = dma->color565(220, 175, 85);
  uint16_t cloak   = dma->color565(45, 45, 75);
  uint16_t scarfR  = dma->color565(205, 35, 45);
  uint16_t scarfG  = dma->color565(255, 210, 60);
  uint16_t skin    = dma->color565(255, 210, 175);
  uint16_t hair    = dma->color565(30, 25, 25);
  uint16_t snitch  = dma->color565(255, 220, 60);
  uint16_t wing    = dma->color565(245, 245, 255);
  int bob = (int)(sinf(f / 6.0f) * 1.5f);
  y += bob;

  // Broomstick & bristles
  dma->drawFastHLine(x, y, 11, stick);
  dma->fillRect(x - 3, y - 1, 3, 3, bristle);
  dma->drawPixel(x - 4, y - 1, bristle);
  dma->drawPixel(x - 4, y + 1, bristle);

  // Tiny wizard leaning forward + fluttering scarf
  int rip = (f / 3) % 2;
  dma->drawPixel(x - 1, y - 4 + rip, scarfR);
  dma->drawPixel(x + 1, y - 4, scarfG);
  dma->drawPixel(x + 2, y - 4, scarfR);
  dma->fillRect(x + 3, y - 4, 4, 4, cloak);
  dma->fillRect(x + 5, y - 7, 3, 3, skin);
  dma->drawFastHLine(x + 5, y - 8, 3, hair);
  dma->drawPixel(x + 8, y - 5, skin);            // hand holding broom

  // Wand sparkle behind
  if ((f / 3) % 3 == 0) drawSpark(x + 10, y - 3, dma->color565(130, 220, 255));

  // Golden Snitch darting ahead
  int sx = x + 15;
  int sy = y - 5 + (int)(sinf(f / 3.0f) * 2.0f);
  bool up = (f % 2) == 0;
  dma->drawPixel(sx, sy, snitch);
  dma->drawPixel(sx - 1, sy + (up ? -1 : 0), wing);
  dma->drawPixel(sx + 1, sy + (up ? -1 : 0), wing);
}

/* ---------- Dragon Ball Easter Egg: Shenlong emerald dragon ---------- */
void drawShenlong(int x, int y, uint32_t f) {
  uint16_t body  = dma->color565(30, 195, 80);
  uint16_t bodyD = dma->color565(18, 120, 48);
  uint16_t belly = dma->color565(240, 210, 85);
  uint16_t mane  = dma->color565(250, 195, 60);
  uint16_t horn  = dma->color565(255, 225, 130);
  uint16_t eye   = dma->color565(255, 45, 40);
  uint16_t fang  = dma->color565(255, 250, 235);
  uint16_t ball  = dma->color565(255, 165, 25);

  // Curved S-shaped dragon body (tapered tail -> thick neck)
  for (int i = 0; i < 16; i++) {
    int sx = x - 18 + i * 2;
    int sy = y + (int)(sinf((f / 5.0f) - (i * 0.42f)) * 4.5f);
    int thick = (i < 4) ? 2 : 4;
    uint16_t c = (i % 3 == 0) ? bodyD : body;
    dma->fillRect(sx, sy - 1, 2, thick, c);
    dma->drawPixel(sx, sy + thick - 1, belly);            // golden belly scales
    if (i == 3 || i == 7 || i == 11 || i == 14)
      dma->drawFastVLine(sx, sy - 3, 2, mane);            // spiky dorsal mane
    if (i == 6 || i == 12) {                              // little clawed legs
      dma->drawPixel(sx, sy + thick, bodyD);
      dma->drawPixel(sx + 1, sy + thick + 1, horn);
    }
  }

  // Fierce open-jawed dragon head (right side, facing right)
  int hx = x + 13;
  int hy = y + (int)(sinf((f / 5.0f) - (16 * 0.42f)) * 4.5f);
  // Flowing golden mane behind head
  dma->drawPixel(hx - 2, hy - 3, mane);
  dma->drawPixel(hx - 1, hy - 4, mane);
  dma->drawPixel(hx - 2, hy + 2, mane);
  // Upper skull & snout
  dma->fillRect(hx, hy - 3, 6, 3, body);
  dma->drawFastHLine(hx + 5, hy - 2, 3, body);
  dma->drawPixel(hx + 7, hy - 1, fang);                   // front fang
  // Lower open jaw
  dma->drawFastHLine(hx + 1, hy + 2, 5, bodyD);
  dma->drawPixel(hx + 5, hy + 1, fang);                   // lower fang
  // Red eye & branched golden antlers
  dma->drawPixel(hx + 3, hy - 2, eye);
  dma->drawLine(hx + 1, hy - 4, hx - 1, hy - 7, horn);
  dma->drawPixel(hx, hy - 6, horn);
  dma->drawLine(hx + 3, hy - 4, hx + 2, hy - 7, horn);
  // Long golden flowing whisker
  int wOff = (f / 4) % 2;
  dma->drawFastHLine(hx + 7, hy, 2, belly);
  dma->drawPixel(hx + 9, hy + 1 + wOff, belly);
  dma->drawPixel(hx + 10, hy + 2 + wOff, belly);

  // Subtle glowing Dragon Balls arc underneath
  static const int8_t bxo[5] = { -14, -7, 0, 7, 14 };
  static const int8_t byo[5] = { 9, 11, 12, 11, 9 };
  for (int b = 0; b < 5; b++) {
    int bx = x + bxo[b];
    int by = y + byo[b] - ((f / 6 + b) % 2);
    dma->drawPixel(bx, by, ball);
    if ((f / 4 + b) % 3 == 0) dma->drawPixel(bx, by - 1, dma->color565(255, 220, 120));
  }
}

/* ---------- Harry Potter Easter Egg: standalone zippy Golden Snitch ---------- */
void drawSnitch(int x, int y, uint32_t f) {
  uint16_t gold = dma->color565(255, 220, 60);
  uint16_t wing = dma->color565(245, 250, 255);
  int sy = y + (int)(sinf(f / 2.5f) * 5.0f);
  bool up = (f % 2) == 0;
  dma->fillCircle(x, sy, 1, gold);
  dma->drawPixel(x - 2, sy + (up ? -2 : 0), wing);
  dma->drawPixel(x - 3, sy + (up ? -3 : 0), wing);
  dma->drawPixel(x + 2, sy + (up ? -2 : 0), wing);
  dma->drawPixel(x + 3, sy + (up ? -3 : 0), wing);
  if ((f / 2) % 2) dma->drawPixel(x - 5, sy, dma->color565(255, 240, 140));
}

/* ---------- mini bottom-right corner cameo (rotates with potted plant) ---------- */
void drawPottedPlant(int x, int y, uint32_t f);
void drawCornerSlot(uint32_t f) {
  // 24 nostalgic 80s/90s, anime, movie, show & gaming icons (shuffled every 20s)
  uint32_t step = millis() / 20000UL;
  uint32_t slot = (step * 7 + 3) % 24;   // coprime stride visits all 24 before repeating
  switch (slot) {
    case 0:  // Potted Plant (classic)
      drawPottedPlant(41, 59, f);
      break;
    case 1:  // Wüstenfuchs (Fennec Fox)
      sprFox(47, 61, f, true);
      break;
    case 2: { // Dragon Ball (4-star glowing ball)
      int cx = 52, cy = 56;
      uint16_t glow = ((f / 6) % 2) ? dma->color565(255, 200, 60) : dma->color565(255, 145, 20);
      dma->fillCircle(cx, cy, 5, dma->color565(255, 155, 15));
      dma->drawCircle(cx, cy, 5, glow);
      dma->drawPixel(cx - 2, cy - 2, dma->color565(255, 235, 180));
      dma->drawPixel(cx, cy - 1, dma->color565(220, 35, 25));
      dma->drawPixel(cx - 2, cy + 1, dma->color565(220, 35, 25));
      dma->drawPixel(cx + 2, cy + 1, dma->color565(220, 35, 25));
      dma->drawPixel(cx, cy + 2, dma->color565(220, 35, 25));
      break;
    }
    case 3: { // Mini Shenlong (open-jawed dragon head, golden antlers, mane & coiled tail)
      uint16_t g = dma->color565(30, 195, 80), gd = dma->color565(18, 120, 48),
               horn = dma->color565(255, 225, 130), mane = dma->color565(250, 195, 60),
               eye = dma->color565(255, 45, 40), belly = dma->color565(240, 210, 85);
      int bob = (f / 7) % 2;
      // Coiled body & belly at bottom
      dma->drawFastHLine(45, 61, 13, gd);
      dma->drawFastHLine(47, 60, 10, g);
      dma->drawFastHLine(48, 59, 8, belly);
      dma->fillRect(54, 54 - bob, 3, 6, g);
      dma->drawPixel(57, 55 - bob, mane);           // dorsal mane
      dma->drawPixel(57, 57 - bob, mane);
      // Fierce open-jawed head facing left
      dma->fillRect(46, 51 - bob, 7, 3, g);         // upper skull
      dma->drawFastHLine(44, 52 - bob, 2, g);       // snout
      dma->drawFastHLine(46, 56 - bob, 5, gd);      // lower jaw
      dma->drawPixel(45, 53 - bob, dma->color565(255, 250, 235)); // fang
      dma->drawPixel(49, 52 - bob, eye);            // glowing red eye
      // Branched golden antlers
      dma->drawLine(51, 50 - bob, 53, 47 - bob, horn);
      dma->drawPixel(52, 48 - bob, horn);
      dma->drawLine(49, 50 - bob, 50, 47 - bob, horn);
      // Whisker
      dma->drawFastHLine(42, 53 - bob, 2, belly);
      dma->drawPixel(41, 54 - bob, belly);
      break;
    }
    case 4:  // Harry Potter: Golden Snitch
      drawSnitch(52, 55, f);
      break;
    case 5: { // Harry Potter: Round glasses & glowing lightning scar
      uint16_t fr = dma->color565(220, 225, 240);
      uint16_t gl = dma->color565(80, 160, 220);
      uint16_t sc = ((f / 5) % 2) ? dma->color565(255, 230, 80) : dma->color565(255, 175, 45);
      // Lightning bolt scar
      dma->drawPixel(52, 48, sc); dma->drawPixel(51, 49, sc);
      dma->drawFastHLine(51, 50, 3, sc);
      dma->drawPixel(53, 51, sc); dma->drawPixel(52, 52, sc);
      // Iconic round glasses
      dma->drawCircle(47, 57, 3, fr); dma->drawCircle(57, 57, 3, fr);
      dma->drawFastHLine(50, 57, 4, fr);
      dma->drawPixel(46, 56, gl); dma->drawPixel(56, 56, gl);
      break;
    }
    case 6: { // Pokémon: Pokéball
      int cx = 52, cy = 56;
      uint16_t red = dma->color565(235, 50, 55), wht = dma->color565(245, 245, 250),
               blk = dma->color565(25, 25, 35);
      dma->fillCircle(cx, cy, 5, wht);
      for (int dx = -5; dx <= 5; dx++)
        for (int dy = -5; dy <= -1; dy++)
          if (dx*dx + dy*dy <= 26) dma->drawPixel(cx + dx, cy + dy, red);
      dma->drawFastHLine(cx - 5, cy, 11, blk);
      dma->fillCircle(cx, cy, 2, blk);
      dma->drawPixel(cx, cy, ((f / 8) % 2) ? dma->color565(255, 255, 255) : dma->color565(180, 220, 255));
      break;
    }
    case 7: { // Super Mario: Red Mushroom
      uint16_t red = dma->color565(235, 45, 45), wht = dma->color565(250, 250, 250),
               crm = dma->color565(245, 220, 180), eye = dma->color565(30, 25, 25);
      int hop = ((f / 8) % 2);
      dma->fillRoundRect(46, 51 - hop, 12, 6, 3, red);
      dma->fillRect(48, 52 - hop, 2, 2, wht);
      dma->fillRect(54, 52 - hop, 2, 2, wht);
      dma->drawFastHLine(51, 51 - hop, 2, wht);
      dma->fillRect(49, 57 - hop, 6, 4, crm);
      dma->drawPixel(50, 58 - hop, eye); dma->drawPixel(53, 58 - hop, eye);
      break;
    }
    case 8: { // Retro Arcade: Pac-Man
      int cx = 52, cy = 56;
      uint16_t y = dma->color565(255, 220, 40);
      bool open = (f / 4) % 2;
      dma->fillCircle(cx, cy, 5, y);
      if (open) {
        dma->fillTriangle(cx, cy, cx + 6, cy - 3, cx + 6, cy + 3, 0);
      } else {
        dma->drawFastHLine(cx, cy, 6, 0);
      }
      dma->drawPixel(cx, cy - 2, 0);
      // Pellet dot
      dma->fillRect(59, 55, 2, 2, dma->color565(255, 240, 210));
      break;
    }
    case 9: { // Zelda: Glowing Triforce
      uint16_t g1 = ((f / 6) % 2) ? dma->color565(255, 230, 65) : dma->color565(235, 185, 35);
      dma->fillTriangle(52, 49, 49, 54, 55, 54, g1);
      dma->fillTriangle(48, 55, 45, 60, 51, 60, g1);
      dma->fillTriangle(56, 55, 53, 60, 59, 60, g1);
      break;
    }
    case 10: { // Studio Ghibli: Mini Totoro
      uint16_t gr = dma->color565(125, 130, 145), cr = dma->color565(245, 240, 220),
               eye = dma->color565(25, 25, 30);
      dma->fillRoundRect(46, 51, 11, 10, 4, gr);
      dma->drawFastVLine(48, 48, 3, gr); dma->drawFastVLine(54, 48, 3, gr); // ears
      dma->fillRoundRect(48, 55, 7, 6, 2, cr);                              // belly
      dma->drawPixel(49, 56, gr); dma->drawPixel(51, 56, gr); dma->drawPixel(53, 56, gr);
      dma->drawPixel(49, 53, cr); dma->drawPixel(53, 53, cr);               // eyes
      dma->drawPixel(50, 53, eye); dma->drawPixel(54, 53, eye);
      break;
    }
    case 11: { // Star Wars: Mini Grogu (big green ears + tan robe)
      uint16_t grn = dma->color565(105, 185, 95), ear = dma->color565(215, 135, 140),
               robe = dma->color565(175, 140, 100), eye = dma->color565(20, 15, 20);
      dma->drawFastHLine(44, 53, 4, grn); dma->drawPixel(45, 54, ear);      // left ear
      dma->drawFastHLine(56, 53, 4, grn); dma->drawPixel(58, 54, ear);      // right ear
      dma->fillRoundRect(48, 51, 8, 5, 2, grn);                             // head
      dma->drawPixel(50, 53, eye); dma->drawPixel(53, 53, eye);             // big dark eyes
      dma->fillRect(48, 56, 8, 5, robe);                                    // robe
      dma->drawFastHLine(49, 56, 6, dma->color565(210, 180, 135));          // collar
      break;
    }
    case 12: { // Pokémon: Mini Pikachu
      uint16_t y = dma->color565(255, 220, 45), blk = dma->color565(25, 20, 20),
               chk = dma->color565(245, 65, 65);
      int earBob = (f / 8) % 2;
      // Ears with black tips
      dma->drawFastVLine(47, 48 + earBob, 4, y); dma->drawPixel(47, 48 + earBob, blk);
      dma->drawFastVLine(48, 49 + earBob, 3, y);
      dma->drawFastVLine(56, 48, 4, y); dma->drawPixel(56, 48, blk);
      dma->drawFastVLine(55, 49, 3, y);
      // Head + body
      dma->fillRoundRect(47, 52, 10, 8, 2, y);
      dma->drawPixel(49, 54, blk); dma->drawPixel(54, 54, blk);             // eyes
      dma->drawPixel(51, 56, blk); dma->drawPixel(52, 56, blk);             // nose/mouth
      dma->drawPixel(48, 56, chk); dma->drawPixel(55, 56, chk);             // red cheeks
      break;
    }
    case 13: { // Naruto: Konoha headband + spiky blonde hair + whiskers
      uint16_t hair = dma->color565(255, 215, 50), skin = dma->color565(250, 205, 165),
               band = dma->color565(45, 65, 135), plate = dma->color565(210, 220, 235),
               eye = dma->color565(40, 145, 240), w = dma->color565(180, 120, 85);
      // Spiky blonde hair
      dma->fillRect(47, 49, 10, 3, hair);
      dma->drawPixel(48, 48, hair); dma->drawPixel(51, 47, hair);
      dma->drawPixel(54, 48, hair); dma->drawPixel(56, 49, hair);
      // Headband with silver Konoha plate
      dma->drawFastHLine(47, 52, 10, band);
      dma->fillRect(49, 51, 6, 2, plate);
      // Face + blue eyes + whisker marks
      dma->fillRect(48, 53, 8, 7, skin);
      dma->drawPixel(49, 55, eye); dma->drawPixel(54, 55, eye);
      dma->drawPixel(48, 57, w); dma->drawPixel(48, 58, w);                 // left whiskers
      dma->drawPixel(55, 57, w); dma->drawPixel(55, 58, w);                 // right whiskers
      break;
    }
    case 14: { // Black Clover: Nero (black anti-bird, black horns, crimson chest on soft white halo)
      uint16_t bg   = dma->color565(230, 232, 240); // soft white backdrop so black bird & horns pop!
      uint16_t blk  = dma->color565(18, 18, 26);
      uint16_t chest= dma->color565(220, 45, 50);   // Nero's iconic red chest/belly
      uint16_t eyeW = dma->color565(255, 250, 225);
      uint16_t beak = dma->color565(245, 185, 50);
      int flap = (f / 5) % 2;
      // Soft rounded white halo behind Nero
      dma->fillCircle(52, 55, 7, bg);
      // Black horns (clearly visible against white backdrop!)
      dma->drawPixel(49, 49, blk); dma->drawPixel(50, 50, blk);
      dma->drawPixel(55, 49, blk); dma->drawPixel(54, 50, blk);
      // Round black bird body + tiny flapping wings
      dma->fillRoundRect(48, 51, 9, 8, 3, blk);
      dma->drawPixel(46, 54 - flap, blk); dma->drawPixel(47, 54, blk);
      dma->drawPixel(58, 54 - flap, blk); dma->drawPixel(57, 54, blk);
      // Crimson-red chest/belly
      dma->fillRect(50, 56, 5, 3, chest);
      dma->drawFastHLine(51, 55, 3, chest);
      // Half-lidded grumpy eyes + yellow beak
      dma->fillRect(49, 53, 2, 2, eyeW); dma->drawPixel(50, 53, blk);
      dma->fillRect(54, 53, 2, 2, eyeW); dma->drawPixel(54, 53, blk);
      dma->drawFastHLine(51, 54, 3, beak);
      dma->drawPixel(52, 55, beak);
      // Tiny tail feathers
      dma->drawPixel(50, 59, blk); dma->drawPixel(54, 59, blk);
      break;
    }
    case 15: { // 90s: Classic Game Boy
      uint16_t body = dma->color565(190, 192, 185), lcd = dma->color565(125, 155, 45),
               dpad = dma->color565(45, 45, 55), btn = dma->color565(195, 45, 85);
      dma->fillRoundRect(47, 48, 10, 14, 1, body);
      dma->fillRect(49, 50, 6, 4, lcd);
      dma->drawPixel(49, 57, dpad); dma->drawFastHLine(48, 57, 3, dpad);
      dma->drawFastVLine(49, 56, 3, dpad);
      dma->drawPixel(53, 58, btn); dma->drawPixel(55, 57, btn);
      break;
    }
    case 16: { // 80s: Arcade Space Invader
      uint16_t c = ((f / 10) % 2) ? dma->color565(65, 255, 210) : dma->color565(255, 80, 210);
      bool wig = (f / 5) % 2;
      dma->drawPixel(49, 50, c); dma->drawPixel(55, 50, c);
      dma->drawPixel(50, 51, c); dma->drawPixel(54, 51, c);
      dma->fillRect(48, 52, 9, 4, c);
      dma->drawPixel(50, 53, 0); dma->drawPixel(54, 53, 0); // eyes
      dma->drawFastVLine(47, wig ? 52 : 54, 3, c);
      dma->drawFastVLine(57, wig ? 52 : 54, 3, c);
      dma->drawPixel(49, 57, c); dma->drawPixel(55, 57, c);
      dma->drawPixel(wig ? 50 : 48, 58, c); dma->drawPixel(wig ? 54 : 56, 58, c);
      break;
    }
    case 17: { // 90s: Tamagotchi Egg
      uint16_t sh = dma->color565(255, 110, 175), lcd = dma->color565(175, 200, 170),
               btn = dma->color565(255, 225, 65), pet = dma->color565(35, 35, 45);
      dma->fillCircle(52, 56, 5, sh);
      dma->fillCircle(52, 53, 4, sh);
      dma->fillRect(49, 52, 6, 4, lcd);
      dma->drawPixel(51 + ((f / 6) % 2), 54, pet); // hopping LCD pixel pet
      dma->drawPixel(52, 53, pet);
      dma->drawPixel(49, 58, btn); dma->drawPixel(52, 59, btn); dma->drawPixel(55, 58, btn);
      break;
    }
    case 18: { // 80s/90s: Audio Cassette Mixtape
      uint16_t shell = dma->color565(70, 75, 95), lbl = dma->color565(255, 145, 70),
               reel = dma->color565(235, 240, 250);
      dma->fillRoundRect(45, 51, 14, 9, 1, shell);
      dma->fillRect(47, 52, 10, 3, lbl);
      dma->fillRect(48, 55, 8, 2, dma->color565(25, 25, 35));
      bool sp = (f / 4) % 2;
      dma->drawPixel(49, 55 + sp, reel); dma->drawPixel(54, 56 - sp, reel);
      dma->drawFastHLine(47, 59, 10, dma->color565(45, 48, 60));
      break;
    }
    case 19: { // 90s: 3.5" Floppy Disk
      uint16_t blu = dma->color565(55, 115, 225), sh = dma->color565(215, 220, 230),
               lbl = dma->color565(248, 248, 242);
      dma->fillRect(47, 49, 10, 12, blu);
      dma->fillRect(49, 49, 6, 4, sh);             // metal shutter
      dma->drawPixel(53, 50, dma->color565(30, 35, 50));
      dma->fillRect(48, 55, 8, 5, lbl);            // white label
      dma->drawFastHLine(49, 57, 6, dma->color565(225, 75, 90));
      break;
    }
    case 20: { // 80s: Rubik's Cube
      static const uint16_t cols[9] = {
        0xF800, 0xFFE0, 0x07E0,
        0x001F, 0xFFFF, 0xFC00,
        0xFFE0, 0xF800, 0x07E0
      };
      int shift = (f / 14) % 3;
      dma->fillRect(46, 50, 12, 12, dma->color565(20, 20, 25));
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
          dma->fillRect(47 + c * 4, 51 + r * 4, 3, 3, cols[(r * 3 + c + shift) % 9]);
      break;
    }
    case 21: { // 80s: Retro CRT TV with antennas
      uint16_t box = dma->color565(125, 90, 60), scr = dma->color565(90, 220, 255),
               ant = dma->color565(200, 205, 215);
      dma->drawLine(50, 51, 47, 47, ant); dma->drawLine(54, 51, 57, 47, ant);
      dma->fillRoundRect(45, 51, 14, 10, 1, box);
      dma->fillRect(47, 53, 8, 6, dma->color565(25, 45, 65));
      int sy = 53 + ((f / 3) % 6);
      dma->drawFastHLine(47, sy, 8, scr);          // glowing scanline
      dma->drawPixel(57, 54, dma->color565(220, 225, 235));
      dma->drawPixel(57, 57, dma->color565(245, 190, 60));
      break;
    }
    case 22: { // 80s: Synthwave Sunset (Outrun)
      dma->fillCircle(52, 55, 5, dma->color565(255, 185, 45));
      for (int dx = -5; dx <= 5; dx++)
        for (int dy = 1; dy <= 5; dy++)
          if (dx*dx + dy*dy <= 26)
            dma->drawPixel(52 + dx, 55 + dy, (dy % 2 == 0) ? 0 : dma->color565(255, 75, 145));
      dma->drawFastHLine(44, 60, 16, dma->color565(180, 60, 255));
      dma->drawFastHLine(46, 61, 12, dma->color565(60, 215, 255));
      break;
    }
    default: { // 80s: Pac-Man Blinky Ghost (bobbing!)
      uint16_t red = dma->color565(255, 45, 50), wht = dma->color565(250, 250, 255),
               blu = dma->color565(45, 110, 255);
      int bob = (f / 5) % 2;
      dma->fillCircle(52, 54 - bob, 5, red);
      dma->fillRect(47, 54 - bob, 11, 5, red);
      dma->drawPixel(48, 59 - bob, red); dma->drawPixel(52, 59 - bob, red);
      dma->drawPixel(56, 59 - bob, red);
      dma->fillRect(49, 53 - bob, 2, 2, wht); dma->drawPixel(50, 53 - bob, blu);
      dma->fillRect(54, 53 - bob, 2, 2, wht); dma->drawPixel(55, 53 - bob, blu);
      break;
    }
  }
}

/* ---------- persistent potted plant, a different bloom each day ---------- */
uint32_t nextBloomVisitAt = 45000;
bool     bloomVisiting = false;

/* 5 original flower styles, picked deterministically from the date so
   the same flower holds steady all day and changes tomorrow. */
void drawBloom(int cx, int cy, uint32_t f, int variant) {
  switch (variant) {
    case 0: {                                       // daisy / aster
      uint16_t petal = dma->color565(255, 170, 200), core = dma->color565(255, 220, 110);
      dma->fillCircle(cx, cy, 2, petal);
      dma->fillCircle(cx, cy, 1, core);
      break;
    }
    case 1: {                                       // sunflower
      uint16_t yel = dma->color565(255, 205, 60), brn = dma->color565(140, 95, 50);
      static const int8_t ox[8] = { -3, 3, 0, 0, -2, 2, -2, 2 };
      static const int8_t oy[8] = { 0, 0, -3, 3, -2, -2, 2, 2 };
      for (int i = 0; i < 8; i++) dma->drawPixel(cx + ox[i], cy + oy[i], yel);
      dma->fillCircle(cx, cy, 1, brn);
      break;
    }
    case 2: {                                       // tulip
      uint16_t red = dma->color565(230, 60, 90);
      dma->drawPixel(cx, cy - 2, red);
      dma->fillRect(cx - 1, cy - 1, 3, 2, red);
      dma->drawPixel(cx - 2, cy, red);
      dma->drawPixel(cx + 2, cy, red);
      break;
    }
    case 3: {                                       // rose
      uint16_t deep = dma->color565(220, 60, 100), light = dma->color565(255, 150, 180);
      dma->fillCircle(cx, cy, 2, deep);
      dma->fillCircle(cx, cy, 1, light);
      dma->drawPixel(cx - 2, cy + 1, deep);
      dma->drawPixel(cx + 2, cy + 1, deep);
      break;
    }
    default: {                                       // lotus
      uint16_t pale = dma->color565(255, 210, 225), mid = dma->color565(255, 235, 245),
               core = dma->color565(255, 225, 140);
      static const int8_t ox[6] = { -2, 2, -3, 3, 0, 0 };
      static const int8_t oy[6] = { -1, -1, 1, 1, -2, 2 };
      for (int i = 0; i < 6; i++) dma->drawPixel(cx + ox[i], cy + oy[i], (i < 4) ? pale : mid);
      dma->fillCircle(cx, cy, 1, core);
      break;
    }
  }
}

void drawPottedPlant(int x, int y, uint32_t f) {
  uint16_t pot  = dma->color565(190, 110, 70);
  uint16_t stem = dma->color565(90, 170, 90);
  uint16_t leaf = dma->color565(110, 200, 110);
  dma->fillRect(x, y, 14, 4, pot);                   // wider pot, edge to edge
  dma->drawFastHLine(x - 1, y, 16, dma->color565(150, 85, 55));
  int sway = (int)(sinf(f / 25.0f) * 1.4f);          // gentle sway
  dma->drawFastVLine(x + 7 + sway, y - 8, 8, stem);
  dma->fillCircle(x + 3 + sway, y - 5, 1, leaf);      // leaves spread wider
  dma->fillCircle(x + 11 + sway, y - 4, 1, leaf);
  dma->fillCircle(x + 5 + sway, y - 2, 1, leaf);
  int variant = tmNow.tm_yday % 5;                   // a new flower each day
  drawBloom(x + 7 + sway, y - 10, f, variant);
  // an occasional butterfly stops by for a rest
  if (!bloomVisiting && millis() > nextBloomVisitAt) bloomVisiting = true;
  if (bloomVisiting) {
    drawFlutter(x + 7 + sway, y - 13, f, false);
    if ((f / 40) % 3 == 0) { bloomVisiting = false; nextBloomVisitAt = millis() + 20000 + esp_random() % 40000; }
  }
}

/* A small birthday cake for the clock face (~14 wide). Candle flickers. */
void drawMiniCake(int x, int y, uint32_t f) {
  uint16_t PLATE = dma->color565(200, 200, 215);
  uint16_t TIER  = dma->color565(255, 170, 190);
  uint16_t ICE   = dma->color565(255, 240, 245);
  uint16_t CND   = dma->color565(180, 220, 255);
  uint16_t FLM   = dma->color565(255, 200,  80);
  uint16_t FLM2  = dma->color565(255, 140,  60);
  dma->drawFastHLine(x, y + 8, 14, PLATE);      // plate
  dma->fillRect(x + 1, y + 3, 12, 5, TIER);     // body
  dma->drawFastHLine(x + 1, y + 3, 12, ICE);    // icing
  dma->drawPixel(x + 3, y + 5, ICE);            // drips
  dma->drawPixel(x + 7, y + 6, ICE);
  dma->drawPixel(x + 10, y + 5, ICE);
  dma->drawFastVLine(x + 6, y, 3, CND);         // candle
  dma->drawPixel(x + 6, y - 1 - (int)((f / 4) % 2),
                 ((f / 4) % 2) ? FLM : FLM2);   // flickering flame
}

/* A looping firework: a bright streak rises, then bursts into an
 * expanding 8-point star that fades out. 80-frame cycle. */
void drawFirework(int cx, int cy, uint32_t f, uint16_t c1, uint16_t c2) {
  int t = (int)(f % 80);
  if (t < 24) {                                    // rising streak
    int y0 = 45 - ((45 - cy) * t) / 24;
    dma->drawPixel(cx, y0, dma->color565(255, 240, 200));
    if (t > 2) dma->drawPixel(cx, y0 + 2, dma->color565(140, 110, 80));
  } else {                                         // radial burst
    int r = (t - 24) / 6;
    if (r >= 1 && r <= 7) {
      static const int8_t dx[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
      static const int8_t dy[8] = { 0, 0, 1, -1, 1, 1, -1, -1 };
      for (int i = 0; i < 8; i++)
        if (r < 6 || (i % 2))                      // outer ring thins as it fades
          dma->drawPixel(cx + dx[i] * r, cy + dy[i] * r, (i % 2) ? c1 : c2);
      if (r <= 3) dma->drawPixel(cx, cy, dma->color565(255, 255, 230)); // hot core
    }
  }
}

/* The "birthday" celebration theme: the cat scampers up to the cake and
 * bats at it, sparkles popping above. Used by MODE_CELEBRATE, not the
 * default clock. */
void drawCakeAndCat(uint32_t f) {
  const int BOT = 45, TOP = 19;
  uint16_t CATC = dma->color565(255, 170, 190);

  /* confetti drifting down through the scene band all day */
  uint16_t confs[4] = { dma->color565(255, 120, 160), dma->color565(140, 200, 255),
                        dma->color565(255, 220, 120), dma->color565(170, 255, 170) };
  for (int k = 0; k < 8; k++) {
    int rx = (prng8(k * 29 + 3) + k * 5) % PANEL_W;
    int ry = TOP + (int)((f / 2 + prng8(k * 13)) % (BOT - TOP));
    dma->drawPixel(rx, ry, confs[k % 4]);
  }

  /* twin fireworks bursting on offset cycles, left and right of the cake */
  drawFirework(10, 26, f,      dma->color565(255, 120, 160), dma->color565(255, 220, 120));
  drawFirework(56, 24, f + 40, dma->color565(140, 200, 255), dma->color565(190, 150, 255));

  int cakeX = 38;
  drawMiniCake(cakeX, BOT - 12, f);
  // cat walks in from the left, stops by the cake, paws at it
  int stopX = cakeX - 12;
  int cx = -14 + (int)((f / 2) % 200);          // loop the approach
  if (cx > stopX) cx = stopX;                   // wait at the cake
  bool pawing = (cx == stopX);
  int paw = pawing ? ((f / 5) % 2) : 0;         // bat up and down
  drawWalkCat(cx, BOT, CATC, (f / 6) % 2, paw); // small hop = paw swipe
  if (pawing && (f / 5) % 2)
    drawSpark(cakeX + 3, BOT - 18, C_ACCENT);   // sparkle over cake
}

/* ---------- calendar overlay: overlays upcoming events on top of the ambient scene 
   (rows 19-40, just below the clock). No background block so it looks integrated.
   Only displays events for TODAY. ---------- */
void drawCalendarEventsOnScene(uint32_t f) {
  const int TOP = 19, BOT = 45;
  dma->setTextSize(1);
  dma->setTextWrap(false);

  struct UpEv { String msg; String time; String colorHex; };
  UpEv multiDay[MAX_CALENDAR];
  UpEv normal[MAX_CALENDAR];
  int numMulti = 0;
  int numNormal = 0;

  time_t now = time(nullptr);
  struct tm tmp;
  localtime_r(&now, &tmp);
  char iso[12];
  snprintf(iso, sizeof(iso), "%04d-%02d-%02d",
           tmp.tm_year + 1900, tmp.tm_mon + 1, tmp.tm_mday);
  String isoStr(iso);

  for (int i = 0; i < numCalEvents; i++) {
    bool activeToday = false;
    bool isMulti = false;

    if (calEvents[i].date == isoStr) {
        activeToday = true;
        if (calEvents[i].endDate.length() == 10 && calEvents[i].endDate > calEvents[i].date) {
            isMulti = true;
        }
    } else if (calEvents[i].endDate.length() == 10 && isoStr > calEvents[i].date) {
        if (calEvents[i].time == "") {
            if (isoStr < calEvents[i].endDate) { activeToday = true; isMulti = true; }
        } else {
            if (isoStr <= calEvents[i].endDate) { activeToday = true; isMulti = true; }
        }
    }

    if (activeToday) {
      if (isMulti) {
        if (numMulti < MAX_CALENDAR) multiDay[numMulti++] = { calEvents[i].message, calEvents[i].time, calEvents[i].colorHex };
      } else {
        if (numNormal < MAX_CALENDAR) normal[numNormal++] = { calEvents[i].message, calEvents[i].time, calEvents[i].colorHex };
      }
    }
  }

  if (numMulti == 0 && numNormal == 0) return;

  int multiY = -1;
  int yStartsNormal[4];
  int numRowsUsed = (numNormal > 4) ? 4 : numNormal;
  if (numMulti > 0 && numNormal > 3) numRowsUsed = 3; // reserve 1 row for multi

  int totalR = (numMulti > 0 ? 1 : 0) + numRowsUsed;
  int startY, step;
  if (totalR == 1) { startY = TOP + 10; step = 9; }
  else if (totalR == 2) { startY = TOP + 5; step = 9; }
  else if (totalR == 3) { startY = TOP + 2; step = 8; }
  else { startY = TOP; step = 7; } // For 4 rows, 0 padding

  // Clean subtle backing behind the calendar band so ambient clouds don't bleed behind text
  int bandTop = max(TOP - 1, startY - 2);
  int bandBot = min(BOT + 1, startY + (totalR - 1) * step + 7);
  uint16_t ruleCol = dma->color565(26, 34, 52);
  dma->fillRect(0, bandTop, PANEL_W, bandBot - bandTop, 0);
  dma->drawFastHLine(2, bandTop, PANEL_W - 4, ruleCol);
  dma->drawFastHLine(2, bandBot - 1, PANEL_W - 4, ruleCol);

  auto isEventSoon = [&](const String &tStr) -> bool {
    if (tStr.length() < 5 || tStr[2] != ':') return false;
    int eh = tStr.substring(0, 2).toInt();
    int em = tStr.substring(3, 5).toInt();
    if (eh < 0 || eh > 23 || em < 0 || em > 59) return false;
    int diff = (eh * 60 + em) - (tmp.tm_hour * 60 + tmp.tm_min);
    return (diff > 0 && diff <= 30);
  };
  auto isEventActive = [&](const String &tStr, bool isMultiDay) -> bool {
    if (isMultiDay && !tStr.length()) return true;
    if (tStr.length() < 5 || tStr[2] != ':') return false;
    int eh = tStr.substring(0, 2).toInt();
    int em = tStr.substring(3, 5).toInt();
    if (eh < 0 || eh > 23 || em < 0 || em > 59) return false;
    return (tmp.tm_hour * 60 + tmp.tm_min) >= (eh * 60 + em);
  };
  uint16_t activeBarCol = dma->color565(45, 235, 105);

  if (numMulti > 0) {
      multiY = startY;
      for (int i = 0; i < numRowsUsed; i++) {
          yStartsNormal[i] = startY + (i + 1) * step;
      }
  } else {
      for (int i = 0; i < numRowsUsed; i++) {
          yStartsNormal[i] = startY + i * step;
      }
  }

  if (numMulti > 0) {
      int frames[MAX_CALENDAR];
      int totalFrames = 0;
      for (int i = 0; i < numMulti; i++) {
        int msgStartX = 3;
        if (multiDay[i].time.length() > 0) msgStartX = 3 + (multiDay[i].time.length() * 4) + 2;
        int namePx = PANEL_W - msgStartX;
        int width = getUTF8TextWidth(multiDay[i].msg, 1, true);
        if (width <= namePx) { frames[i] = 150; }
        else {
          int excess = width - namePx;
          frames[i] = (excess + 40) * 3;
          if (frames[i] < 150) frames[i] = 150;
        }
        totalFrames += frames[i];
      }
      int currentFrame = f % totalFrames;
      int eventIdx = 0;
      int accum = 0;
      for (int i = 0; i < numMulti; i++) {
        if (currentFrame >= accum && currentFrame < accum + frames[i]) { eventIdx = i; break; }
        accum += frames[i];
      }
      int local_f = currentFrame - accum;
      
      String &name = multiDay[eventIdx].msg;
      String &timeStr = multiDay[eventIdx].time;
      uint16_t evColor = multiDay[eventIdx].colorHex.length()
                           ? hexToRGB565(multiDay[eventIdx].colorHex)
                           : theme.calTime;
      bool soon = isEventSoon(timeStr);
      bool active = isEventActive(timeStr, true);
      uint16_t barCol = active ? activeBarCol : evColor;
      uint16_t rowBg = soon ? dma->color565(24, 18, 8) : 0;
      if (soon) dma->fillRect(0, multiY - 1, PANEL_W, 7, rowBg);
      dma->fillRect(0, multiY, 1, 5, barCol);
      int msgStartX = 3;
      if (timeStr.length() > 0) {
          uint16_t tCol = soon && ((f / 8) % 2 == 0) ? dma->color565(255, 220, 120) : theme.calTime;
          dma->setFont(&TomThumb);
          dma->setTextColor(tCol);
          dma->setCursor(3, multiY + 5);
          dma->print(timeStr);
          dma->setFont();
          msgStartX = 3 + (timeStr.length() * 4) + 2;
      }
      int namePx = PANEL_W - msgStartX;
      dma->setTextColor(evColor);
      if (getUTF8TextWidth(name, 1, true) <= namePx) {
        drawUTF8Text(msgStartX, multiY, name, 1, true);
      } else {
        int excess = getUTF8TextWidth(name, 1, true) - namePx;
        int tick = local_f / 3;
        int scroll = constrain(tick - 20, 0, excess);
        drawUTF8Text(msgStartX - scroll, multiY, name, 1, true);
        dma->fillRect(0, multiY - 1, msgStartX, 7, rowBg);
        dma->fillRect(0, multiY, 1, 5, barCol);
        if (timeStr.length() > 0) {
          uint16_t tCol = soon && ((f / 8) % 2 == 0) ? dma->color565(255, 220, 120) : theme.calTime;
          dma->setFont(&TomThumb);
          dma->setTextColor(tCol);
          dma->setCursor(3, multiY + 5);
          dma->print(timeStr);
          dma->setFont();
        }
      }
  }

  for (int i = 0; i < numRowsUsed; i++) {
      int yStart = yStartsNormal[i];
      int eventIdx = i;
      int scroll_tick = -1;
      
      if (i == numRowsUsed - 1 && numNormal > numRowsUsed) {
          int cycleCount = numNormal - i;
          int frames[MAX_CALENDAR];
          int totalFrames = 0;
          for (int j = 0; j < cycleCount; j++) {
            int actualIdx = i + j;
            int msgStartX = 3;
            if (normal[actualIdx].time.length() > 0) msgStartX = 3 + (normal[actualIdx].time.length() * 4) + 2;
            int namePx = PANEL_W - msgStartX;
            int width = getUTF8TextWidth(normal[actualIdx].msg, 1, true);
            if (width <= namePx) { frames[j] = 150; }
            else {
              int excess = width - namePx;
              frames[j] = (excess + 40) * 3;
              if (frames[j] < 150) frames[j] = 150;
            }
            totalFrames += frames[j];
          }
          int currentFrame = f % totalFrames;
          int j_idx = 0;
          int accum = 0;
          for (int j = 0; j < cycleCount; j++) {
            if (currentFrame >= accum && currentFrame < accum + frames[j]) { j_idx = j; break; }
            accum += frames[j];
          }
          scroll_tick = (currentFrame - accum) / 3;
          eventIdx = i + j_idx;
      }

      String &name = normal[eventIdx].msg;
      String &timeStr = normal[eventIdx].time;
      uint16_t evColor = normal[eventIdx].colorHex.length()
                           ? hexToRGB565(normal[eventIdx].colorHex)
                           : theme.calTime;
      bool soon = isEventSoon(timeStr);
      bool active = isEventActive(timeStr, false);
      uint16_t barCol = active ? activeBarCol : evColor;
      uint16_t rowBg = soon ? dma->color565(24, 18, 8) : 0;
      if (soon) dma->fillRect(0, yStart - 1, PANEL_W, 7, rowBg);
      dma->fillRect(0, yStart, 1, 5, barCol);
      int msgStartX = 3;
      if (timeStr.length() > 0) {
          uint16_t tCol = soon && ((f / 8) % 2 == 0) ? dma->color565(255, 220, 120) : theme.calTime;
          dma->setFont(&TomThumb);
          dma->setTextColor(tCol);
          dma->setCursor(3, yStart + 5);
          dma->print(timeStr);
          dma->setFont();
          msgStartX = 3 + (timeStr.length() * 4) + 2;
      }
      int namePx = PANEL_W - msgStartX;
      dma->setTextColor(evColor);
      if (getUTF8TextWidth(name, 1, true) <= namePx) {
        drawUTF8Text(msgStartX, yStart, name, 1, true);
      } else {
        int excess = getUTF8TextWidth(name, 1, true) - namePx;
        int tick;
        if (scroll_tick >= 0) {
            tick = scroll_tick;
        } else {
            tick = (int)((f / 3 + i * 30) % (uint32_t)(excess + 40)); 
        }
        int scroll = constrain(tick - 20, 0, excess);
        drawUTF8Text(msgStartX - scroll, yStart, name, 1, true);
        dma->fillRect(0, yStart - 1, msgStartX, 7, rowBg);
        dma->fillRect(0, yStart, 1, 5, barCol);
        if (timeStr.length() > 0) {
          uint16_t tCol = soon && ((f / 8) % 2 == 0) ? dma->color565(255, 220, 120) : theme.calTime;
          dma->setFont(&TomThumb);
          dma->setTextColor(tCol);
          dma->setCursor(3, yStart + 5);
          dma->print(timeStr);
          dma->setFont();
        }
      }
  }
}

void drawAmbient() {
  const int TOP = 19, BOT = 45;                 // scene strip rows

  int  mins  = tmNow.tm_hour * 60 + tmNow.tm_min;
  bool day   = (mins >= 360 && mins < 1110);    // 06:00 - 18:30
  bool night = (tmNow.tm_hour >= 20 || tmNow.tm_hour < 5);

  uint16_t SUN   = dma->color565(255, 214,  90);
  uint16_t SUNst = dma->color565(255, 150, 110);   // sunset orange
  uint16_t MOON  = dma->color565(225, 228, 240);
  uint16_t STAR  = dma->color565(190, 200, 230);
  uint16_t CATC  = dma->color565(255, 170, 190);
  uint16_t ZZZ   = dma->color565(150, 160, 200);

  /* --- sun arcs across the day / moon drifts through the night --- */
  int celX;                                     // where the sun/moon is
  if (day) {
    float p  = (mins - 360) / 750.0f;           // 0..1 across daylight
    int   sx = 3 + (int)(p * 57);
    int   sy = BOT - 3 - (int)(sinf(p * PI) * 14);
    celX = sx;
    dma->fillCircle(sx, sy, 3, (mins > 1020) ? SUNst : SUN);
    if ((frameNo / 8) % 2) {                    // gentle ray shimmer
      dma->drawPixel(sx, sy - 5, SUN);
      dma->drawPixel(sx - 5, sy, SUN);
      dma->drawPixel(sx + 5, sy, SUN);
      dma->drawPixel(sx, sy + 5, SUN);
    }
  } else {
    int   nm = (mins >= 1140) ? mins - 1140 : mins + 300;  // 19:00 base
    float p  = nm / 660.0f;                     // 0..1 across the night
    int   mx = 3 + (int)(p * 57);
    int   my = BOT - 3 - (int)(sinf(p * PI) * 14);
    celX = mx;
    dma->fillCircle(mx, my, 3, MOON);
    dma->fillCircle(mx + 2, my - 1, 3, 0);      // bite -> crescent
  }

  /* --- twinkling stars always; sleeping cat OR a couple on a bench --- */
  if (night) {
    static const uint8_t sxs[12] = { 5, 12, 20, 27, 34, 41, 48, 56, 60, 16, 37, 52 };
    static const uint8_t sys[12] = { 23, 28, 22, 32, 25, 36, 24, 30, 38, 40, 41, 35 };
    for (int i = 0; i < 12; i++)
      if (((frameNo / 5) + i * 3) % 7 < 4)
        dma->drawPixel(sxs[i], sys[i], STAR);

    // a sleeping cat curled up under the stars, dreaming "Zzz"
    drawCat(5, BOT - 4, CATC);
    int zp = (frameNo / 12) % 3;
    drawZ(15, BOT - 7 - zp * 2, ZZZ);
    if (zp == 2) drawZ(19, BOT - 13, ZZZ);
  }

  /* --- daytime: a scene-event director picks what happens next ---
   * CRITTER: one of 7 sprites walks across, ~40% pausing mid-scene to
   *          do a themed activity (munch, slide, tongue-flick, etc).
   *          The cat is the frequent star and still hops at the sun.
   * CHASE:   the cat chases a fluttering butterfly clear across.
   * DUO:     buddy & robot approach from both sides and high-five.
   * BIKE / F1 / ROCKET / HERO: standalone cameo vehicles & original hero. */
  if (!night) {
    if (sceneEvent == SCN_NONE && millis() > nextSceneAt) {
      uint32_t r = esp_random() % 100;
      if      (r < 36) sceneEvent = SCN_CRITTER;
      else if (r < 44) sceneEvent = SCN_CHASE;
      else if (r < 52) sceneEvent = SCN_DUO;
      else if (r < 60) sceneEvent = SCN_BIKE;
      else if (r < 68) sceneEvent = SCN_F1;
      else if (r < 75) sceneEvent = SCN_ROCKET;
      else if (r < 81) sceneEvent = SCN_HERO;
      else if (r < 87) sceneEvent = SCN_DBZ;
      else if (r < 92) sceneEvent = SCN_SHENLONG;
      else if (r < 96) sceneEvent = SCN_WIZARD;
      else             sceneEvent = SCN_SNITCH;
      sceneX = -16; sceneX2 = PANEL_W + 16; sceneActing = false; sceneActUntil = 0; duoPhase = 0;
      uint32_t sr = esp_random() % 100;
      if (sr < 35)      activeSprite = -1;                           // cat
      else if (sr < 60) activeSprite = 7;                            // favorite: Fennec fox!
      else              activeSprite = (int)(esp_random() % NUM_SPRITES);
      sceneY = BOT;                                // rocket launch height
    }

    switch (sceneEvent) {
      case SCN_CRITTER: {
        int pausePt = 22 + (esp_random() % 12) - (esp_random() % 12); // vary stop point
        if (!sceneActing && sceneX < pausePt) sceneX++;
        if (!sceneActing && sceneX >= pausePt && (frameNo % 173) < 45)
          { sceneActing = true; sceneActUntil = millis() + 2600; }
        if (activeSprite < 0) {
          int jump = sceneActing ? 0 : 6 - abs((sceneX + 5) - celX);
          if (jump < 0) jump = 0;
          drawWalkCat(sceneX, BOT, CATC, (frameNo / 6) % 2, jump);
          if (!sceneActing && jump >= 5) drawSpark(sceneX + 4, BOT - 16, C_ACCENT);
        } else {
          SPRITES[activeSprite](sceneX, BOT, frameNo, sceneActing);
        }
        if (sceneActing && millis() > sceneActUntil) sceneActing = false;
        else if (!sceneActing && sceneX >= pausePt) sceneX++;
        if (sceneX > PANEL_W + 14) {
          sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (18000UL + esp_random() % 22000UL);
        }
        break;
      }
      case SCN_CHASE: {                             // cat chases a butterfly
        int bx = sceneX + 10 + (int)(sinf(frameNo / 7.0f) * 3);
        drawFlutter(bx, BOT - 10, frameNo, false);
        int jump = ((frameNo / 3) % 4 == 0) ? 3 : 0;
        drawWalkCat(sceneX, BOT, CATC, (frameNo / 5) % 2, jump);
        sceneX += 1;
        if (sceneX > PANEL_W + 10) {
          sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (20000UL + esp_random() % 25000UL);
        }
        break;
      }
      case SCN_DUO: {                                // buddy & robot high-five
        // duoPhase: 0=approaching, 1=paused/high-five, 2=retreating
        if (duoPhase == 0) {
          sceneX++; sceneX2--;
          if (sceneX >= 24 && sceneX2 <= 34) { duoPhase = 1; sceneActUntil = millis() + 1800; }
        } else if (duoPhase == 1) {
          if ((frameNo / 3) % 2)
            drawSpark((sceneX + sceneX2) / 2 + 3, BOT - 14, C_ACCENT);
          if (millis() > sceneActUntil) duoPhase = 2;
        } else {
          sceneX--; sceneX2++;
          if (sceneX < -16) {
            sceneEvent = SCN_NONE; duoPhase = 0;
            nextSceneAt = millis() + (25000UL + esp_random() % 25000UL);
          }
        }
        sprBuddy(sceneX, BOT, frameNo, false);
        sprRobot(sceneX2, BOT, frameNo, false);
        break;
      }
      case SCN_BIKE:
        drawBike(sceneX, BOT - 2, frameNo);
        sceneX += 2;
        if (sceneX > PANEL_W + 16) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (20000UL + esp_random() % 25000UL); }
        break;
      case SCN_F1:
        drawF1Car(sceneX, BOT - 2, frameNo);
        sceneX += 4;
        if (sceneX > PANEL_W + 16) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (25000UL + esp_random() % 30000UL); }
        break;
      case SCN_ROCKET:
        drawRocket(52, sceneY, frameNo);
        sceneY -= 1;
        if (sceneY < TOP - 4) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (35000UL + esp_random() % 30000UL); }
        break;
      case SCN_HERO:
        drawHero(sceneX, TOP + 6, frameNo);
        sceneX += 2;
        if (sceneX > PANEL_W + 10) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (30000UL + esp_random() % 30000UL); }
        break;
      case SCN_DBZ:
        drawNimbus(sceneX, TOP + 12, frameNo);
        sceneX += 2;
        if (sceneX > PANEL_W + 14) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (32000UL + esp_random() % 30000UL); }
        break;
      case SCN_WIZARD:
        drawBroomWizard(sceneX, TOP + 11, frameNo);
        sceneX += 2;
        if (sceneX > PANEL_W + 14) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (32000UL + esp_random() % 30000UL); }
        break;
      case SCN_SHENLONG:
        drawShenlong(sceneX, TOP + 12, frameNo);
        sceneX += 1;
        if (sceneX > PANEL_W + 24) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (38000UL + esp_random() % 32000UL); }
        break;
      case SCN_SNITCH:
        drawSnitch(sceneX, TOP + 12, frameNo);
        sceneX += 3;
        if (sceneX > PANEL_W + 12) { sceneEvent = SCN_NONE;
          nextSceneAt = millis() + (26000UL + esp_random() % 26000UL); }
        break;
      default: break;
    }
  } else {
    // occasional firefly drifting by at night, just for polish
    if (!nightFlutterOn && millis() > nextNightFlutterAt) { nightFlutterOn = true; nightFlutterX = -6; }
    if (nightFlutterOn) {
      drawFlutter(nightFlutterX, TOP + 6 + (int)(sinf(frameNo/9.0f)*4), frameNo, true);
      nightFlutterX++;
      if (nightFlutterX > PANEL_W + 6) { nightFlutterOn = false;
        nextNightFlutterAt = millis() + 30000UL + esp_random() % 40000UL; }
    }
  }

  /* (weather effects live in the full-screen background layer) */

  /* --- sparkle burst at the top of every hour (2 s) --- */
  if (tmNow.tm_hour != prevHour) {
    prevHour = tmNow.tm_hour;
    hourBurstUntil = millis() + 2000;
  }
  if (millis() < hourBurstUntil) {
    for (int i = 0; i < 6; i++)
      if (((frameNo / 3) + i) % 2)
        drawSpark(4 + i * 10, TOP + (prng8(i * 7 + frameNo / 6) % 16), C_ACCENT);
  }

  /* --- playful extras: drifting balloon + soft sparkles --- */
  uint32_t bt = frameNo % 900;
  if (bt < 220) {
    int by = BOT - (int)((bt / 220.0f) * 40);
    int bx = 48 + (int)(sinf(bt / 18.0f) * 2);
    uint16_t balls[3] = { dma->color565(255,120,150),
                          dma->color565(140,200,255),
                          dma->color565(255,210,120) };
    dma->fillCircle(bx, by, 3, balls[(frameNo / 300) % 3]);
    dma->drawPixel(bx, by + 3, dma->color565(200,200,210));
    for (int s = 1; s < 5; s++)
      dma->drawPixel(bx, by + 3 + s, dma->color565(120,120,140));
  }
  for (int s = 0; s < 3; s++) {
    int sx = prng8(s * 29 + frameNo / 20) % PANEL_W;
    int sy = TOP + prng8(s * 13 + frameNo / 25) % 18;
    if (((frameNo / 6) + s) % 5 == 0)
      dma->drawPixel(sx, sy, dma->color565(255,240,200));
  }
}

/* ---- full-screen weather background (deliberately dim so the ----
   ---- clock, scene and text always stay readable on top)      ---- */
void drawWeatherBg() {
  int code = getDisplayWeatherCode();
  if (code < 0) return;
  uint16_t DIMCLOUD = dma->color565(38, 42, 50);
  uint16_t DIMRAIN  = dma->color565(40, 70, 120);
  uint16_t DIMSNOW  = dma->color565(80, 84, 92);
  uint16_t DIMFOG   = dma->color565(30, 33, 38);
  uint16_t DIMSTAR  = dma->color565(50, 55, 75);
  uint16_t GOLD     = dma->color565(70, 60, 25);
  uint16_t FLASH    = dma->color565(150, 145, 100);
  bool night = (tmNow.tm_hour >= 20 || tmNow.tm_hour < 5);

  if (code == 0) {                              // ---- clear ----
    if (night) {
      // faint starfield across the whole sky
      for (int i = 0; i < 24; i++) {
        int sx = prng8(i * 11 + 3) % PANEL_W;
        int sy = prng8(i * 7 + 29) % PANEL_H;
        if (((frameNo / 7) + i) % 9 < 5) dma->drawPixel(sx, sy, DIMSTAR);
      }
      // occasional shooting star (Sternschnuppe)
      uint32_t st = frameNo % 260;
      if (st < 18) {
        int sx = 54 - (int)st * 3;
        int sy = 4 + (int)st;
        dma->drawPixel(sx, sy, dma->color565(210, 220, 255));
        dma->drawPixel(sx + 2, sy - 1, dma->color565(120, 130, 175));
        dma->drawPixel(sx + 4, sy - 2, dma->color565(55, 65, 95));
      }
    } else {
      // sunny day: an occasional wandering golden sparkle
      if ((frameNo / 4) % 3 == 0) {
        int sx = prng8((uint16_t)(frameNo / 12) * 13) % PANEL_W;
        int sy = prng8((uint16_t)(frameNo / 12) * 7 + 5) % PANEL_H;
        dma->drawPixel(sx, sy, GOLD);
      }
    }
  } else if (code <= 3) {                       // ---- cloudy ----
    // subtle pastel rainbow arc on partly-sunny days (periodically)
    if (!night && code == 1 && ((frameNo / 300) % 2 == 0)) {
      static const uint16_t rb[5] = { 0x3800, 0x31E0, 0x33E0, 0x01C0, 0x0010 }; // very dim R/O/Y/G/B
      for (int band = 0; band < 5; band++) {
        int r = 34 - band;
        for (int a = -24; a <= 24; a += 2) {
          int rx = 32 + a;
          int sq = r * r - a * a;
          if (sq > 0) {
            int ry = 36 - (int)sqrtf((float)sq);
            if (ry >= 18 && ry < PANEL_H) dma->drawPixel(rx, ry, rb[band]);
          }
        }
      }
    }
    // three cloud shadows drifting at different speeds/heights
    for (int c = 0; c < 3; c++) {
      int cx = PANEL_W + 10 - (int)((frameNo / (10 + c * 4) + c * 17) % 94);
      int cy = 4 + c * 20;
      dma->fillRoundRect(cx, cy, 10, 3, 1, DIMCLOUD);
      dma->fillRect(cx + 3, cy - 1, 4, 2, DIMCLOUD);
    }
  } else if (code <= 48) {                      // ---- fog / mist ----
    for (int b = 0; b < 8; b++) {
      int off = ((frameNo / 14 + b * 8) % 80) - 8;
      dma->drawFastHLine(off, 4 + b * 8, 28, DIMFOG);
    }
  } else if (code <= 67 || (code >= 80 && code <= 82)) {  // ---- rain ----
    bool heavy = (code >= 63 || code >= 81);
    int  drops = heavy ? 20 : 12;
    int  speed = heavy ? 1 : 2;                  // heavy rain falls faster
    for (int k = 0; k < drops; k++) {
      int rx = (prng8(k * 13 + 7) + k * 5) % PANEL_W;
      int ry = (int)((frameNo / speed + prng8(k * 31)) % 66) - 2;
      dma->drawPixel(rx, ry, DIMRAIN);
      if (heavy) dma->drawPixel(rx, ry - 1, DIMRAIN);      // streaks
      if (ry >= 62 && ry <= 63) {                          // tiny splash at ground
        dma->drawPixel(rx - 1, 62, DIMRAIN);
        dma->drawPixel(rx + 1, 62, DIMRAIN);
      }
    }
  } else if (code <= 86) {                      // ---- snow ----
    // soft accumulated snow drift at very bottom edge
    for (int sx = 0; sx < PANEL_W; sx++) {
      int h = (prng8(sx * 7 + 1) % 3 == 0) ? 2 : 1;
      dma->drawFastVLine(sx, PANEL_H - h, h, dma->color565(55, 62, 76));
    }
    for (int k = 0; k < 14; k++) {
      int ry = (int)((frameNo / 4 + prng8(k * 17)) % PANEL_H);
      int rx = (prng8(k * 23 + 5) + ((frameNo / 10 + k) % 2)) % PANEL_W;
      dma->drawPixel(rx, ry, DIMSNOW);
      if (k % 5 == 0) {
        dma->drawPixel(rx - 1, ry, dma->color565(45, 50, 60));
        dma->drawPixel(rx + 1, ry, dma->color565(45, 50, 60));
      }
    }
  } else {                                       // ---- thunderstorm ----
    bool boltNow = (prng8((uint16_t)(frameNo / 5)) % 9 == 0);
    if (boltNow) {                               // brief soft sky flash behind clock
      dma->fillRect(0, 0, PANEL_W, 18, dma->color565(26, 28, 46));
    }
    for (int k = 0; k < 18; k++) {               // driving rain
      int rx = (prng8(k * 13 + 7) + k * 5) % PANEL_W;
      int ry = (int)((frameNo + prng8(k * 31)) % 66) - 2;
      dma->drawPixel(rx, ry, DIMRAIN);
    }
    if (boltNow) {                               // zig-zag bolt
      int bx = 8 + prng8((uint16_t)(frameNo / 5) + 9) % 48;
      for (int y = 0; y < 20; y += 2) {
        dma->drawPixel(bx + ((y / 2) % 2), 6 + y, FLASH);
        dma->drawPixel(bx + ((y / 2) % 2), 7 + y, FLASH);
      }
    }
  }
}

/* ---------- Holiday & Custom Countdown helper ---------- */
static int cdDaysUntil(int targetY, int targetM, int targetD) {
  struct tm tNow = tmNow;
  tNow.tm_hour = 12; tNow.tm_min = 0; tNow.tm_sec = 0; tNow.tm_isdst = -1;
  struct tm tTgt = {0};
  tTgt.tm_year = targetY - 1900;
  tTgt.tm_mon  = targetM - 1;
  tTgt.tm_mday = targetD;
  tTgt.tm_hour = 12; tTgt.tm_min = 0; tTgt.tm_sec = 0; tTgt.tm_isdst = -1;
  time_t nowSec = mktime(&tNow);
  time_t tgtSec = mktime(&tTgt);
  if (nowSec <= 0 || tgtSec <= 0) return -999;
  return (int)lround(difftime(tgtSec, nowSec) / 86400.0);
}

static bool getActiveCountdown(String &label, int &daysOut, uint16_t &accent) {
  if (cfgCdMode == "off") return false;
  int yr = tmNow.tm_year + 1900;
  int mo = tmNow.tm_mon + 1;
  int dy = tmNow.tm_mday;

  auto pickCustom = [&]() -> bool {
    if (cfgCdDate.length() != 10 || cfgCdDate[4] != '-' || cfgCdDate[7] != '-') return false;
    int cy = cfgCdDate.substring(0, 4).toInt();
    int cm = cfgCdDate.substring(5, 7).toInt();
    int cd = cfgCdDate.substring(8, 10).toInt();
    int dl = cdDaysUntil(cy, cm, cd);
    if (dl < 0 || dl > 999) return false;
    label  = cfgCdLabel.length() ? cfgCdLabel : "EVENT";
    daysOut = dl;
    accent = dma->color565(90, 220, 255);
    return true;
  };

  if (cfgCdMode == "xmas") {
    int dl = cdDaysUntil(yr, 12, 24);
    if (dl < 0) dl = cdDaysUntil(yr + 1, 12, 24);
    label = (cfgLang == 1) ? "Weihnachten" : "Christmas"; daysOut = dl;
    accent = dma->color565(255, 110, 120);
    return true;
  }
  if (cfgCdMode == "newyear") {
    int dl = cdDaysUntil(yr + 1, 1, 1);
    label = (cfgLang == 1) ? ("Neujahr " + String(yr + 1)) : ("New Year " + String(yr + 1)); daysOut = dl;
    accent = dma->color565(255, 220, 90);
    return true;
  }
  if (cfgCdMode == "custom") {
    return pickCustom();
  }
  // "auto": Dec 1-24 -> Christmas, Dec 25-31 -> New Year, else custom if set & future
  if (mo == 12 && dy <= 24) {
    label = (cfgLang == 1) ? "Weihnachten" : "Christmas"; daysOut = 24 - dy;
    accent = dma->color565(255, 110, 120);
    return true;
  }
  if (mo == 12 && dy >= 25) {
    label = (cfgLang == 1) ? ("Neujahr " + String(yr + 1)) : ("New Year " + String(yr + 1)); daysOut = cdDaysUntil(yr + 1, 1, 1);
    accent = dma->color565(255, 220, 90);
    return true;
  }
  return pickCustom();
}

static bool drawNewYearsEveFinale() {
  if (cfgCdMode == "off") return false;
  bool isLastMin = (tmNow.tm_mon == 11 && tmNow.tm_mday == 31 && tmNow.tm_hour == 23 && tmNow.tm_min == 59);
  bool isNewYear = (tmNow.tm_mon == 0  && tmNow.tm_mday == 1  && tmNow.tm_hour == 0  && tmNow.tm_min < 2);
  if (!isLastMin && !isNewYear) return false;

  dma->fillScreen(0);
  drawFirework(12, 16, frameNo,      dma->color565(255, 120, 160), dma->color565(255, 220, 100));
  drawFirework(52, 20, frameNo + 25, dma->color565(120, 210, 255), dma->color565(190, 150, 255));
  if (isLastMin) {
    int left = 60 - tmNow.tm_sec;
    char cb[8];
    snprintf(cb, sizeof(cb), "%d", left);
    dma->setTextWrap(false);
    dma->setTextSize(3);
    int tw = (int)strlen(cb) * 18;
    dma->setTextColor(left <= 10 ? dma->color565(255, 90, 90) : dma->color565(255, 230, 110));
    dma->setCursor((PANEL_W - tw) / 2, 22);
    dma->print(cb);
    dma->setTextSize(1);
    dma->setTextColor(dma->color565(190, 200, 220));
    String yrStr = String(tmNow.tm_year + 1901);
    int yw = yrStr.length() * 6;
    dma->setCursor((PANEL_W - yw) / 2, 50);
    dma->print(yrStr);
  } else {
    drawFirework(32, 46, frameNo + 47, dma->color565(150, 255, 170), dma->color565(255, 220, 100));
    String l1 = (cfgLang == 1) ? "FROHES" : "HAPPY";
    String l2 = (cfgLang == 1) ? "NEUES!" : "NEW YEAR!";
    dma->setTextWrap(false);
    dma->setTextSize(1);
    dma->setTextColor(dma->color565(255, 230, 110));
    dma->setCursor((PANEL_W - (int)l1.length() * 6) / 2, 22);
    dma->print(l1);
    dma->setCursor((PANEL_W - (int)l2.length() * 6) / 2, 33);
    dma->print(l2);
    String yrStr = String(tmNow.tm_year + 1900);
    dma->setTextColor(dma->color565(120, 220, 255));
    dma->setCursor((PANEL_W - (int)yrStr.length() * 6) / 2, 46);
    dma->print(yrStr);
  }
  dma->flipDMABuffer();
  return true;
}

static void drawMiniTree(int x, int y, uint32_t f) {
  uint16_t g = dma->color565(50, 200, 90);
  uint16_t t = dma->color565(150, 95, 50);
  uint16_t s = ((f / 6) % 2) ? dma->color565(255, 230, 90) : dma->color565(255, 180, 50);
  dma->drawPixel(x + 2, y, s);                 // star on top
  dma->drawFastHLine(x + 1, y + 1, 3, g);
  dma->drawFastHLine(x + 1, y + 2, 3, g);
  dma->drawFastHLine(x,     y + 3, 5, g);
  dma->drawPixel(x + 1, y + 2, dma->color565(255, 80, 90));   // tiny ornament
  dma->drawPixel(x + 3, y + 3, dma->color565(90, 200, 255));  // tiny ornament
  dma->drawPixel(x + 2, y + 4, t);             // trunk
}

static void drawCountdownStrip() {
  String lbl;
  int days = 0;
  uint16_t col = 0;
  if (!getActiveCountdown(lbl, days, col)) return;

  String line1 = lbl;
  String line2;
  if (days == 0)      line2 = (cfgLang == 1) ? "Heute!" : "Today!";
  else if (days == 1) line2 = (cfgLang == 1) ? "Morgen!" : "Tomorrow!";
  else                line2 = (cfgLang == 1) ? ("noch " + String(days) + " Tage!") : ("in " + String(days) + " days!");

  bool isXmas = (lbl == "Weihnachten" || lbl == "Christmas");
  int iconW = isXmas ? 7 : 0;

  int w1 = getUTF8TextWidth(line1, 1, true) + iconW;
  int w2 = getUTF8TextWidth(line2, 1, true);
  int maxW = max(w1, w2);
  int bx = (PANEL_W - maxW) / 2;
  if (bx < 1) bx = 1;

  // Clean dark backing so text is crisp over ambient clouds/stars
  dma->fillRect(max(0, bx - 2), 19, min(PANEL_W, maxW + 4), 14, 0);

  int x1 = (PANEL_W - w1) / 2;
  if (x1 < 1) x1 = 1;
  if (isXmas) {
    drawMiniTree(x1, 20, frameNo);
    x1 += iconW;
  }
  dma->setTextColor(col);
  drawUTF8Text(x1, 20, line1, 1, true);

  int x2 = (PANEL_W - w2) / 2;
  if (x2 < 1) x2 = 1;
  dma->setTextColor(dma->color565(245, 248, 255));
  drawUTF8Text(x2, 27, line2, 1, true);
}

void renderClock() {
  frameNo++;
  if (drawNewYearsEveFinale()) return;
  dma->fillScreen(0);      // safe: writing to back buffer, DMA scans front buffer
  drawWeatherBg();
  char buf[20];

  /* --- top header (rows 2-17): alternates Clock <-> Big Timer when a timer runs --- */
  bool timerRunning = haTimer.active && haTimerRemainingSec() >= 0;
  int32_t tRem = timerRunning ? haTimerRemainingSec() : -1;
  bool showTopTimer = timerRunning && ((tRem <= 10) || ((millis() / 5000UL) % 2 == 1));

  if (showTopTimer) {
    char tTop[12];
    if (tRem >= 3600) {
      snprintf(tTop, sizeof(tTop), "%ld:%02ld", (long)(tRem / 3600), (long)((tRem % 3600) / 60));
    } else {
      snprintf(tTop, sizeof(tTop), "%02ld:%02ld", (long)(tRem / 60), (long)(tRem % 60));
    }
    bool urgent = (tRem <= 10);
    uint16_t tCol = urgent ? (((frameNo / 3) % 2) ? dma->color565(255, 70, 60) : dma->color565(255, 255, 255))
                           : dma->color565(255, 200, 90);
    uint16_t barCol = urgent ? dma->color565(255, 65, 55) : haTimer.color;

    int tw = (int)strlen(tTop) * 12 - 2; // compact width for 5 chars at size 2
    int tx = (PANEL_W - tw) / 2;
    if (tx < 0) tx = 0;
    dma->setTextWrap(false);
    dma->setTextSize(2);
    dma->setTextColor(tCol);
    dma->setCursor(tx, 2);
    dma->print(tTop);

    // Rows 17: timer progress bar instead of seconds comet
    const int bx = 2, bw = 60;
    dma->drawFastHLine(bx, 17, bw, dma->color565(35, 38, 50));
    if (haTimer.totalSec > 0) {
      float pct = (float)tRem / (float)haTimer.totalSec;
      if (pct < 0.0f) pct = 0.0f;
      if (pct > 1.0f) pct = 1.0f;
      int fw = (int)roundf(bw * pct);
      if (fw > 0) dma->drawFastHLine(bx, 17, fw, barCol);
    }
  } else {
    /* --- clock time, visually centered --- */
    int h = use24h ? tmNow.tm_hour : (tmNow.tm_hour % 12);
    if (!use24h && h == 0) h = 12;
    bool pm = (tmNow.tm_hour >= 12);
    char hs[4], msb[4];
    if (use24h) {
      snprintf(hs, sizeof(hs), "%02d", h);
    } else {
      snprintf(hs, sizeof(hs), "%d", h);
    }
    snprintf(msb, sizeof(msb), "%02d", tmNow.tm_min);
    const int COLON_W = 5, MIN_W = 24, AMPM_W = 11;
    int hw   = (use24h || h >= 10) ? 24 : 12;
    int gap  = (hw == 24) ? 0 : 2;                  // 2-digit uses full width
    int totalW = hw + COLON_W + MIN_W + gap + (use24h ? 0 : AMPM_W);
    int xoff = (PANEL_W - totalW) / 2;
    if (xoff < 0) xoff = 0;
    dma->setTextWrap(false);
    dma->setTextSize(2);
    dma->setTextColor(theme.hour);
    dma->setCursor(xoff, 2);
    dma->print(hs);
    uint16_t colonC = (tmNow.tm_sec % 2) ? theme.colon : dma->color565(120, 70, 100);
    dma->fillRect(xoff + hw + 1, 5, 2, 2, colonC);
    dma->fillRect(xoff + hw + 1, 12, 2, 2, colonC);
    dma->setCursor(xoff + hw + COLON_W, 2);
    dma->setTextColor(theme.minute);
    dma->print(msb);
    if (!use24h) {
      dma->setTextSize(1);
      dma->setTextColor(theme.date);
      dma->setCursor(xoff + hw + COLON_W + MIN_W + gap, 10);
      dma->print(pm ? "PM" : "AM");
    }

    /* --- seconds comet: a soft trail grows across beneath the time,
       with a pulsing bright head — a full sweep every minute --- */
    int secs = tmNow.tm_sec;
    if (secs > 0)
      dma->drawFastHLine(2, 17, secs, dma->color565(110, 55, 85));
    dma->drawPixel(2 + secs, 17, ((frameNo / 3) % 2) ? C_ACCENT : theme.seconds);
  }

  /* --- scene / calendar / countdown (rows 19-44) — stays visible even while a timer runs! --- */
  if (!isNightMode) {
    String calCheck;
    bool hasCal = getNextCalendarEvent(calCheck);
    if (sceneEvent != SCN_NONE) {
      // Active cameo/easter egg gets the full unobstructed stage!
      drawAmbient();
    } else if (hasCal) {
      String cdLbl; int cdDays = 0; uint16_t cdCol = 0;
      if (getActiveCountdown(cdLbl, cdDays, cdCol) && ((millis() / 6000UL) % 3 == 2)) {
        drawAmbient();
        drawCountdownStrip();
      } else {
        drawCalendarEventsOnScene(frameNo);
      }
    } else {
      drawAmbient();
      drawCountdownStrip();
    }
  } else if (timerRunning && haTimer.showNight) {
    drawCompactTimerOverlay(frameNo);
  }

  /* --- footer: date/temp block and the potted plant share the same
     top and bottom edges (rows 47-62), so nothing floats in dead space --- */
  static const char *DOW[2][7] = {
    {"SUN","MON","TUE","WED","THU","FRI","SAT"},
    {"SON","MON","DIE","MIT","DON","FRE","SAM"}
  };
  
  // Always show Date & Temp footer
  snprintf(buf, sizeof(buf), "%s %d", DOW[cfgLang == 1 ? 1 : 0][tmNow.tm_wday], tmNow.tm_mday);
  dma->setTextSize(1);
  dma->setTextColor(theme.date);
  dma->setCursor(2, 47);
  dma->print(buf);
  bool showIndoor = hasFreshIndoorTemp() && ((millis() / 5000UL) % 2 == 1);
  if (showIndoor) {
    dma->setTextColor(dma->color565(170, 235, 190));
    dma->setCursor(2, 55);
    snprintf(buf, sizeof(buf), "%dC", (int)round(haIndoorTemp));
    dma->print(buf);
    drawMiniHouse(26, 55, dma->color565(170, 235, 190));
  } else {
    dma->setTextColor(theme.temp);
    dma->setCursor(2, 55);
    float outT = getDisplayOutdoorTemp();
    if (!isnan(outT)) {
      snprintf(buf, sizeof(buf), "%dC", (int)round(outT));
    } else {
      strlcpy(buf, "--C", sizeof(buf));
    }
    dma->print(buf);
    drawWeatherIconAnim(24, 54, frameNo, getDisplayWeatherCode()); // animated icon, clear of the date row
  }

  if (!isNightMode) {
    drawCornerSlot(frameNo);                // rotates potted plant with mini fox, dragon ball & snitch
  }
  drawIndicators(frameNo, isNightMode);
  dma->flipDMABuffer();                   // present completed back buffer atomically
}

void triggerSceneEventByName(const String &rawName) {
  String nm = rawName; nm.trim(); nm.toLowerCase();
  if (!nm.length()) return;
  sceneX = -16; sceneX2 = PANEL_W + 16; sceneActing = false; sceneActUntil = 0; duoPhase = 0;
  sceneY = 45;
  activeSprite = -1;
  if      (nm == "cat")        { sceneEvent = SCN_CRITTER; activeSprite = -1; }
  else if (nm == "fox")        { sceneEvent = SCN_CRITTER; activeSprite = 7; }
  else if (nm == "bunny")      { sceneEvent = SCN_CRITTER; activeSprite = 0; }
  else if (nm == "penguin")    { sceneEvent = SCN_CRITTER; activeSprite = 1; }
  else if (nm == "frog")       { sceneEvent = SCN_CRITTER; activeSprite = 2; }
  else if (nm == "ghost")      { sceneEvent = SCN_CRITTER; activeSprite = 3; }
  else if (nm == "duck")       { sceneEvent = SCN_CRITTER; activeSprite = 4; }
  else if (nm == "robot")      { sceneEvent = SCN_CRITTER; activeSprite = 5; }
  else if (nm == "buddy")      { sceneEvent = SCN_CRITTER; activeSprite = 6; }
  else if (nm == "chase")      { sceneEvent = SCN_CHASE; }
  else if (nm == "duo")        { sceneEvent = SCN_DUO; }
  else if (nm == "bike")       { sceneEvent = SCN_BIKE; }
  else if (nm == "f1")         { sceneEvent = SCN_F1; }
  else if (nm == "rocket")     { sceneEvent = SCN_ROCKET; }
  else if (nm == "hero")       { sceneEvent = SCN_HERO; }
  else if (nm == "dragonball") { sceneEvent = SCN_DBZ; }
  else if (nm == "shenlong")   { sceneEvent = SCN_SHENLONG; }
  else if (nm == "wizard")     { sceneEvent = SCN_WIZARD; }
  else if (nm == "snitch")     { sceneEvent = SCN_SNITCH; }
  else {
    SceneEvent opts[] = { SCN_CRITTER, SCN_CHASE, SCN_DUO, SCN_BIKE, SCN_F1,
                          SCN_ROCKET, SCN_HERO, SCN_DBZ, SCN_SHENLONG, SCN_WIZARD, SCN_SNITCH };
    sceneEvent = opts[esp_random() % 11];
    activeSprite = (esp_random() % 3 == 0) ? 7 : ((esp_random() % 2 == 0) ? -1 : (int)(esp_random() % NUM_SPRITES));
  }
  if (mode != MODE_SETUP && mode != MODE_CELEBRATE) {
    closeGif();
    mode = MODE_CLOCK;
  }
}

