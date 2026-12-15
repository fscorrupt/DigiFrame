/* DigiFrame — Home Assistant rich features:
 *   1. Status Indicator Dots (4 corners)
 *   2. Local HA Sensors (Netatmo outdoor/indoor temp + weather code override)
 *   3. Rich Notification Priority Queue (color, bg, border, blink, gif, TTL, wake, tag)
 *   4. Live Progress-Bar Widget (MODE_WIDGET) & Rotating Carousel Pages */
#pragma once

/* ==================== 1. STATUS INDICATOR DOTS ==================== */
struct IndicatorDot {
  bool     active = false;
  uint16_t color  = 0;
  bool     blink  = false;
  bool     night  = false;   // show even during Night Mode
};
IndicatorDot haIndicators[4];

void haSetIndicatorJson(const String &json, int slotOverride = -1) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) return;
  int slot = (slotOverride >= 0) ? slotOverride : ((doc["slot"] | 1) - 1);
  if (slot < 0 || slot >= 4) return;

  bool off = (doc["off"] | false) || (doc["clear"] | false);
  String col = doc["color"].is<const char*>() ? doc["color"].as<String>() : String("");
  col.trim();
  if (off || col == "" || col == "#000000" || col.equalsIgnoreCase("off")) {
    haIndicators[slot].active = false;
    return;
  }
  haIndicators[slot].active = true;
  haIndicators[slot].color  = hexToRGB565(col);
  haIndicators[slot].blink  = doc["blink"] | false;
  haIndicators[slot].night  = doc["night"] | false;
}

void drawIndicators(uint32_t f, bool nightActive) {
  static const int ix[4] = { 0, PANEL_W - 2, 0, PANEL_W - 2 };
  static const int iy[4] = { 0, 0, 44, 44 };
  for (int i = 0; i < 4; i++) {
    if (!haIndicators[i].active) continue;
    if (nightActive && !haIndicators[i].night) continue;
    if (haIndicators[i].blink && ((f / 8) % 2)) continue;
    dma->fillRect(ix[i], iy[i], 2, 2, haIndicators[i].color);
  }
}

/* ==================== 2. LOCAL HA SENSORS ==================== */
float    haOutdoorTemp = NAN;
float    haIndoorTemp  = NAN;
float    haIndoorHum   = NAN;
int      haWeatherCode = -1;
uint32_t haOutdoorAt   = 0;
uint32_t haIndoorAt    = 0;
uint32_t haWeatherAt   = 0;
uint32_t haSensorTtlMs = 30UL * 60000UL;

void haSetSensorsJson(const String &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) return;
  uint32_t now = millis();
  if (doc["ttl"].is<int>()) {
    int t = doc["ttl"].as<int>();
    haSensorTtlMs = (t > 10) ? ((uint32_t)t * 1000UL) : (30UL * 60000UL);
  }
  if (doc["outdoor_temp"].is<float>()) {
    haOutdoorTemp = doc["outdoor_temp"].as<float>();
    haOutdoorAt   = now ? now : 1;
    wTemp         = haOutdoorTemp; // keep MQTT temperature sensor in sync
    mqttStateDirty = true;
  }
  if (doc["indoor_temp"].is<float>()) {
    haIndoorTemp = doc["indoor_temp"].as<float>();
    haIndoorAt   = now ? now : 1;
  }
  if (doc["indoor_hum"].is<float>()) {
    haIndoorHum = doc["indoor_hum"].as<float>();
    haIndoorAt  = now ? now : 1;
  }
  if (doc["weather_code"].is<int>()) {
    haWeatherCode = doc["weather_code"].as<int>();
    haWeatherAt   = now ? now : 1;
  }
}

bool hasFreshOutdoorTemp() {
  return haOutdoorAt && !isnan(haOutdoorTemp) && (millis() - haOutdoorAt < haSensorTtlMs);
}
bool hasFreshIndoorTemp() {
  return haIndoorAt && !isnan(haIndoorTemp) && (millis() - haIndoorAt < haSensorTtlMs);
}
float getDisplayOutdoorTemp() {
  return hasFreshOutdoorTemp() ? haOutdoorTemp : wTemp;
}
int getDisplayWeatherCode() {
  if (haWeatherAt && haWeatherCode >= 0 && (millis() - haWeatherAt < haSensorTtlMs)) {
    return haWeatherCode;
  }
  return wCode;
}

void drawMiniHouse(int x, int y, uint16_t c) {
  dma->drawPixel(x + 3, y, c);
  dma->drawFastHLine(x + 2, y + 1, 3, c);
  dma->drawFastHLine(x + 1, y + 2, 5, c);
  dma->drawFastHLine(x,     y + 3, 7, c);
  dma->fillRect(x + 1, y + 4, 5, 4, c);
  dma->fillRect(x + 3, y + 6, 2, 2, 0); // doorway
}

/* ==================== 3. RICH NOTIFICATION QUEUE ==================== */
#define MAX_NOTIFS 6
struct HaNotification {
  bool     active     = false;
  String   tag        = "";
  String   text       = "";
  String   gif        = "";
  uint16_t color      = 0;
  uint16_t bg         = 0;
  uint16_t border     = 0;
  bool     hasBg      = false;
  bool     hasBorder  = false;
  bool     blink      = false;
  uint8_t  priority   = 1;
  bool     wake       = false;
  uint8_t  brightness = 0;
  uint32_t endsAt     = 0;
  uint32_t createdAt  = 0;
};
HaNotification haNotifs[MAX_NOTIFS];
int activeNotifIdx = -1;

// Forward declaration from widget section below
bool isHaWidgetActive();

int countActiveNotifs() {
  int c = 0;
  for (int i = 0; i < MAX_NOTIFS; i++) if (haNotifs[i].active) c++;
  return c;
}

bool isAnyNotifWakeActive() {
  return (activeNotifIdx >= 0 && activeNotifIdx < MAX_NOTIFS && haNotifs[activeNotifIdx].active && haNotifs[activeNotifIdx].wake);
}

void haClearAllNotifs() {
  for (int i = 0; i < MAX_NOTIFS; i++) haNotifs[i] = HaNotification();
  activeNotifIdx        = -1;
  msgColor              = C_MSG;
  msgHasBg              = false;
  msgHasBorder          = false;
  msgBlink              = false;
  msgWake               = false;
  msgBrightnessOverride = 0;
}

void applyActiveNotification() {
  int best = -1;
  for (int i = 0; i < MAX_NOTIFS; i++) {
    if (!haNotifs[i].active) continue;
    if (best < 0 ||
        haNotifs[i].priority > haNotifs[best].priority ||
        (haNotifs[i].priority == haNotifs[best].priority && haNotifs[i].createdAt > haNotifs[best].createdAt)) {
      best = i;
    }
  }
  activeNotifIdx = best;
  if (best < 0) {
    scrollText            = "";
    msgColor              = C_MSG;
    msgHasBg              = false;
    msgHasBorder          = false;
    msgBlink              = false;
    msgWake               = false;
    msgBrightnessOverride = 0;
    closeGif();
    if (mode == MODE_MSG) {
      mode = isHaWidgetActive() ? MODE_WIDGET : MODE_CLOCK;
    }
    mqttStateDirty = true;
    return;
  }

  HaNotification &n = haNotifs[best];
  scrollText            = n.text;
  scrollX               = 0;
  msgColor              = n.color;
  msgBgColor            = n.bg;
  msgBorderColor        = n.border;
  msgHasBg              = n.hasBg;
  msgHasBorder          = n.hasBorder;
  msgBlink              = n.blink;
  msgWake               = n.wake;
  msgBrightnessOverride = n.brightness;
  msgEndsAt             = n.endsAt;

  if (n.gif.length()) {
    String gp = n.gif.startsWith("/") ? n.gif : ("/" + n.gif);
    if (!gifOpen || currentGifPath != gp) {
      openGif(gp, true);
    }
  } else {
    closeGif();
  }
  mode = MODE_MSG;
  mqttStateDirty = true;
}

void haHandleNotifyJson(const String &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) {
    logLine("Notify JSON parse failed");
    return;
  }

  String tag = doc["tag"].is<const char*>() ? doc["tag"].as<String>() : String("");
  tag.trim();

  if (doc["clear"] | false) {
    if (tag.length()) {
      for (int i = 0; i < MAX_NOTIFS; i++) {
        if (haNotifs[i].active && haNotifs[i].tag == tag) haNotifs[i] = HaNotification();
      }
      applyActiveNotification();
    } else {
      haClearAllNotifs();
      closeGif();
      scrollText = "";
      if (mode == MODE_MSG) mode = isHaWidgetActive() ? MODE_WIDGET : MODE_CLOCK;
      mqttStateDirty = true;
    }
    return;
  }

  String text = doc["text"].is<const char*>() ? doc["text"].as<String>() : String("");
  text.replace("\\n", "\n");
  text.trim();

  bool pin     = doc["pin"] | false;
  int  durSec  = doc["duration"].is<int>() ? doc["duration"].as<int>() : 60;
  uint32_t endsAt = (pin || durSec <= 0) ? 0 : (millis() + (uint32_t)durSec * 1000UL);
  bool wake    = doc["wake"] | false;
  uint8_t bri  = doc["brightness"].is<int>() ? (uint8_t)constrain(doc["brightness"].as<int>(), 1, 255) : 0;

  // Optional Celebrate trigger with custom message + duration
  String celebTypeArg = "";
  if (doc["celebrate"].is<const char*>()) celebTypeArg = doc["celebrate"].as<String>();
  else if (doc["celebrate"].is<bool>() && doc["celebrate"].as<bool>()) celebTypeArg = "custom";
  if (celebTypeArg.length()) {
    startCelebration(celebTypeArg, text);
    celebEndsAt             = endsAt;
    celebWake               = wake;
    celebBrightnessOverride = bri;
    mqttStateDirty          = true;
    return;
  }

  String gifArg = doc["gif"].is<const char*>() ? doc["gif"].as<String>() : String("");
  gifArg.trim();
  if (!text.length() && !gifArg.length()) return;

  // Pick slot: update existing tag, else free slot, else replace lowest priority / oldest
  int slot = -1;
  if (tag.length()) {
    for (int i = 0; i < MAX_NOTIFS; i++) {
      if (haNotifs[i].active && haNotifs[i].tag == tag) { slot = i; break; }
    }
  }
  if (slot < 0) {
    for (int i = 0; i < MAX_NOTIFS; i++) {
      if (!haNotifs[i].active) { slot = i; break; }
    }
  }
  if (slot < 0) {
    slot = 0;
    for (int i = 1; i < MAX_NOTIFS; i++) {
      if (haNotifs[i].priority < haNotifs[slot].priority ||
          (haNotifs[i].priority == haNotifs[slot].priority && haNotifs[i].createdAt < haNotifs[slot].createdAt)) {
        slot = i;
      }
    }
  }

  HaNotification &n = haNotifs[slot];
  n.active     = true;
  n.tag        = tag;
  n.text       = text;
  n.gif        = gifArg;
  n.color      = (doc["color"].is<const char*>() && String(doc["color"].as<const char*>()).length())
                   ? hexToRGB565(doc["color"].as<String>()) : C_MSG;
  n.hasBg      = doc["bg"].is<const char*>() && String(doc["bg"].as<const char*>()).length();
  n.bg         = n.hasBg ? hexToRGB565(doc["bg"].as<String>()) : 0;
  n.hasBorder  = doc["border"].is<const char*>() && String(doc["border"].as<const char*>()).length();
  n.border     = n.hasBorder ? hexToRGB565(doc["border"].as<String>()) : 0;
  n.blink      = doc["blink"] | false;
  n.priority   = (uint8_t)constrain(doc["priority"] | 1, 0, 2);
  n.wake       = wake;
  n.brightness = bri;
  n.endsAt     = endsAt;
  n.createdAt  = millis();

  applyActiveNotification();
}

/* ==================== 4. LIVE WIDGET & CAROUSEL PAGES ==================== */
struct HaWidget {
  bool     active     = false;
  String   title      = "";
  String   sub        = "";
  String   icon       = "";
  String   unit       = "%";
  float    value      = 0;
  float    maxVal     = 100;
  uint16_t color      = 0;
  uint16_t barColor   = 0;
  bool     hasBar     = true;
  bool     wake       = false;
  uint8_t  brightness = 0;
  uint32_t endsAt     = 0;
};
HaWidget haWidget;

bool isHaWidgetActive() { return haWidget.active; }

void drawScrollableLine(int xStart, int y, int maxW, const String &txt, uint16_t color, uint32_t f, bool center) {
  if (!txt.length()) return;
  int w = getUTF8TextWidth(txt, 1, false);
  dma->setTextSize(1);
  dma->setTextWrap(false);
  dma->setTextColor(color);
  if (w <= maxW) {
    int x = center ? (xStart + (maxW - w) / 2) : xStart;
    drawUTF8Text(x, y, txt, 1, false);
  } else {
    int excess = w - maxW;
    int tick   = (int)((f / 2) % (uint32_t)(excess + 35));
    int scroll = constrain(tick - 15, 0, excess);
    drawUTF8Text(xStart - scroll, y, txt, 1, false);
    if (xStart > 0) dma->fillRect(0, y, xStart, 9, 0);
  }
}

void drawWidgetFrame(const String &title, const String &icon, const String &bigText,
                     bool hasBar, float pct, const String &sub,
                     uint16_t accentColor, uint16_t barColor, uint32_t f) {
  dma->fillScreen(0);
  dma->setTextWrap(false);

  // Header: optional 8x8 emoji icon + title
  int titleX = 2;
  if (icon.length()) {
    dma->setTextColor(accentColor);
    drawUTF8Text(1, 2, icon, 1, false);
    titleX = 11;
  }
  drawScrollableLine(titleX, 2, PANEL_W - titleX - 1, title, accentColor, f, !icon.length());
  dma->drawFastHLine(2, 11, PANEL_W - 4, dma->color565(45, 50, 70));

  // Center big value / main text
  if (bigText.length()) {
    int bw2 = getUTF8TextWidth(bigText, 2, false);
    int yBig = hasBar ? 15 : 22;
    if (bw2 <= PANEL_W - 2) {
      dma->setTextSize(2);
      dma->setTextColor(dma->color565(255, 255, 255));
      drawUTF8Text((PANEL_W - bw2) / 2, yBig, bigText, 2, false);
    } else {
      drawScrollableLine(2, yBig + 4, PANEL_W - 4, bigText, dma->color565(255, 255, 255), f, true);
    }
  }

  // Progress bar
  if (hasBar) {
    float p = pct;
    if (p < 0.0f) p = 0.0f;
    if (p > 1.0f) p = 1.0f;
    const int bx = 4, by = 34, bw = 56, bh = 8;
    dma->drawRect(bx, by, bw, bh, dma->color565(90, 100, 125));
    int fillW = (int)roundf((bw - 2) * p);
    if (fillW > 0) dma->fillRect(bx + 1, by + 1, fillW, bh - 2, barColor);
  }

  // Footer subtitle
  if (sub.length()) {
    drawScrollableLine(2, 49, PANEL_W - 4, sub, dma->color565(180, 195, 220), f, true);
  }

  drawIndicators(f, isNightMode);
  dma->flipDMABuffer();
}

void renderWidget(uint32_t f) {
  String big;
  if (haWidget.unit == "%" || haWidget.unit == "C" || haWidget.unit == "°C" || haWidget.unit == "m" || haWidget.unit == "min") {
    if (fabsf(haWidget.value - roundf(haWidget.value)) < 0.05f) {
      big = String((int)roundf(haWidget.value)) + haWidget.unit;
    } else {
      big = String(haWidget.value, 1) + haWidget.unit;
    }
  } else {
    big = String(haWidget.value, 1) + haWidget.unit;
  }
  float pct = (haWidget.maxVal > 0.0f) ? (haWidget.value / haWidget.maxVal) : 0.0f;
  drawWidgetFrame(haWidget.title, haWidget.icon, big, haWidget.hasBar, pct,
                  haWidget.sub, haWidget.color, haWidget.barColor, f);
}

void haHandleWidgetJson(const String &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) return;

  bool clear = (doc["clear"] | false) || (doc["active"].is<bool>() && !doc["active"].as<bool>());
  if (clear) {
    haWidget.active = false;
    if (mode == MODE_WIDGET) {
      mode = (activeNotifIdx >= 0) ? MODE_MSG : MODE_CLOCK;
    }
    mqttStateDirty = true;
    return;
  }

  haWidget.active     = true;
  haWidget.title      = doc["title"].is<const char*>() ? doc["title"].as<String>() : String("Status");
  haWidget.sub        = doc["sub"].is<const char*>()   ? doc["sub"].as<String>()   : String("");
  haWidget.icon       = doc["icon"].is<const char*>()  ? doc["icon"].as<String>()  : String("");
  haWidget.unit       = doc["unit"].is<const char*>()  ? doc["unit"].as<String>()  : String("%");
  haWidget.value      = doc["value"] | 0.0f;
  haWidget.maxVal     = doc["max"]   | 100.0f;
  haWidget.hasBar     = doc["has_bar"].is<bool>() ? doc["has_bar"].as<bool>() : (haWidget.maxVal > 0.0f);
  haWidget.color      = (doc["color"].is<const char*>() && String(doc["color"].as<const char*>()).length())
                          ? hexToRGB565(doc["color"].as<String>()) : dma->color565(170, 215, 255);
  haWidget.barColor   = (doc["bar_color"].is<const char*>() && String(doc["bar_color"].as<const char*>()).length())
                          ? hexToRGB565(doc["bar_color"].as<String>()) : dma->color565(80, 220, 120);
  haWidget.wake       = doc["wake"] | false;
  haWidget.brightness = doc["brightness"].is<int>() ? (uint8_t)constrain(doc["brightness"].as<int>(), 1, 255) : 0;
  int durSec          = doc["duration"].is<int>() ? doc["duration"].as<int>() : 0;
  haWidget.endsAt     = (durSec > 0) ? (millis() + (uint32_t)durSec * 1000UL) : 0;

  // Show immediately unless a higher-priority notification/celebration owns the screen
  if (mode != MODE_CELEBRATE && mode != MODE_MSG && mode != MODE_SETUP) {
    closeGif();
    mode = MODE_WIDGET;
  }
  mqttStateDirty = true;
}

/* ==================== 5. ROTATING CAROUSEL PAGES ==================== */
#define MAX_PAGES 6
struct HaPage {
  bool     active     = false;
  String   id         = "";
  String   title      = "";
  String   big        = "";
  String   sub        = "";
  String   icon       = "";
  float    value      = 0;
  float    maxVal     = 0;
  uint16_t color      = 0;
  uint16_t barColor   = 0;
  uint32_t durationMs = 8000;
  uint32_t expiresAt  = 0;
};
HaPage haPages[MAX_PAGES];

int countActivePages() {
  int c = 0;
  for (int i = 0; i < MAX_PAGES; i++) if (haPages[i].active) c++;
  return c;
}

void haHandlePageJson(const String &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) return;
  String id = doc["id"].is<const char*>() ? doc["id"].as<String>() : String("default");
  id.trim();

  if (doc["clear"] | false) {
    for (int i = 0; i < MAX_PAGES; i++) {
      if (haPages[i].active && (id == "*" || haPages[i].id == id)) haPages[i] = HaPage();
    }
    return;
  }

  int slot = -1;
  for (int i = 0; i < MAX_PAGES; i++) {
    if (haPages[i].active && haPages[i].id == id) { slot = i; break; }
  }
  if (slot < 0) {
    for (int i = 0; i < MAX_PAGES; i++) {
      if (!haPages[i].active) { slot = i; break; }
    }
  }
  if (slot < 0) slot = 0;

  HaPage &p = haPages[slot];
  p.active     = true;
  p.id         = id;
  p.title      = doc["title"].is<const char*>() ? doc["title"].as<String>() : id;
  p.big        = doc["text"].is<const char*>()  ? doc["text"].as<String>()  : String("");
  p.sub        = doc["sub"].is<const char*>()   ? doc["sub"].as<String>()   : String("");
  p.icon       = doc["icon"].is<const char*>()  ? doc["icon"].as<String>()  : String("");
  p.value      = doc["value"] | 0.0f;
  p.maxVal     = doc["max"]   | 0.0f;
  p.color      = (doc["color"].is<const char*>() && String(doc["color"].as<const char*>()).length())
                   ? hexToRGB565(doc["color"].as<String>()) : dma->color565(255, 210, 150);
  p.barColor   = (doc["bar_color"].is<const char*>() && String(doc["bar_color"].as<const char*>()).length())
                   ? hexToRGB565(doc["bar_color"].as<String>()) : dma->color565(80, 220, 120);
  int durSec   = doc["duration"].is<int>() ? constrain(doc["duration"].as<int>(), 3, 60) : 8;
  p.durationMs = (uint32_t)durSec * 1000UL;
  int ttlSec   = doc["ttl"].is<int>() ? doc["ttl"].as<int>() : 600;
  p.expiresAt  = (ttlSec > 0) ? (millis() + (uint32_t)ttlSec * 1000UL) : 0;
}

bool haCarouselRenderIfActive(uint32_t f) {
  if (isNightMode) return false;
  uint32_t now = millis();
  int activeIdx[MAX_PAGES];
  int n = 0;
  for (int i = 0; i < MAX_PAGES; i++) {
    if (haPages[i].active && haPages[i].expiresAt > 0 && now > haPages[i].expiresAt) {
      haPages[i] = HaPage();
    }
    if (haPages[i].active) activeIdx[n++] = i;
  }
  if (n == 0) return false;

  const uint32_t clockMs = 15000UL;
  uint32_t cycleMs = clockMs;
  for (int i = 0; i < n; i++) cycleMs += haPages[activeIdx[i]].durationMs;

  uint32_t pos = now % cycleMs;
  if (pos < clockMs) return false; // show clock

  pos -= clockMs;
  for (int i = 0; i < n; i++) {
    HaPage &p = haPages[activeIdx[i]];
    if (pos < p.durationMs) {
      bool hasBar = (p.maxVal > 0.0f);
      float pct   = hasBar ? (p.value / p.maxVal) : 0.0f;
      drawWidgetFrame(p.title, p.icon, p.big, hasBar, pct, p.sub, p.color, p.barColor, f);
      return true;
    }
    pos -= p.durationMs;
  }
  return false;
}

/* ==================== 6. COMPACT CLOCK-OVERLAY TIMER ==================== */
struct HaTimer {
  bool     active     = false;
  uint32_t endEpoch   = 0;
  uint32_t endsAtMs   = 0;
  uint32_t totalSec   = 0;
  String   label      = "Timer";
  uint16_t color      = 0;
  bool     notifyDone = true;
  bool     showNight  = true;
};
HaTimer haTimer;

int32_t haTimerRemainingSec() {
  if (!haTimer.active) return -1;
  if (haTimer.endEpoch > 0) {
    time_t now = time(nullptr);
    if (now > 1700000000L) {
      int64_t diff = (int64_t)haTimer.endEpoch - (int64_t)now;
      if (diff <= 0) return 0;
      return (diff > 864000L) ? 864000 : (int32_t)diff;
    }
  }
  uint32_t ms = millis();
  if ((int32_t)(haTimer.endsAtMs - ms) <= 0) return 0;
  return (int32_t)((haTimer.endsAtMs - ms + 999UL) / 1000UL);
}

void haHandleTimerJson(const String &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) return;
  bool clear = (doc["clear"] | false) || (doc["active"].is<bool>() && !doc["active"].as<bool>());
  if (clear) {
    haTimer = HaTimer();
    return;
  }

  uint32_t prevEnd   = haTimer.active ? haTimer.endEpoch : 0;
  uint32_t prevTotal = haTimer.active ? haTimer.totalSec : 0;
  uint32_t endEpoch  = 0;
  int32_t  remSec    = 0;

  if (doc["end"].is<int64_t>() || doc["end"].is<double>()) {
    int64_t ep = (int64_t)(doc["end"].as<double>());
    time_t now = time(nullptr);
    if (ep > 1700000000LL && now > 1700000000L) {
      endEpoch = (uint32_t)ep;
      remSec   = (int32_t)(ep - (int64_t)now);
    }
  } else if (doc["seconds"].is<int>() || doc["sec"].is<int>()) {
    remSec = doc["seconds"].is<int>() ? doc["seconds"].as<int>() : doc["sec"].as<int>();
  }

  if (remSec <= 0) {
    haTimer = HaTimer();
    return;
  }

  haTimer.active     = true;
  haTimer.endEpoch   = endEpoch;
  haTimer.endsAtMs   = millis() + (uint32_t)remSec * 1000UL;
  if (doc["total"].is<int>() && doc["total"].as<int>() > 0) {
    haTimer.totalSec = (uint32_t)doc["total"].as<int>();
  } else if (endEpoch > 0 && prevEnd == endEpoch && prevTotal > 0) {
    haTimer.totalSec = prevTotal;
  } else {
    haTimer.totalSec = (uint32_t)remSec;
  }
  haTimer.label      = doc["label"].is<const char*>() ? doc["label"].as<String>() : String("Timer");
  haTimer.label.trim();
  if (!haTimer.label.length()) haTimer.label = "Timer";
  haTimer.color      = (doc["color"].is<const char*>() && String(doc["color"].as<const char*>()).length())
                         ? hexToRGB565(doc["color"].as<String>()) : dma->color565(255, 175, 50);
  haTimer.notifyDone = doc["notify"].is<bool>() ? doc["notify"].as<bool>() : true;
  haTimer.showNight  = doc["night"].is<bool>()  ? doc["night"].as<bool>()  : true;
}

void drawCompactTimerOverlay(uint32_t f) {
  int32_t rem = haTimerRemainingSec();
  if (rem < 0) return;
  char tbuf[16];
  if (rem >= 3600) {
    snprintf(tbuf, sizeof(tbuf), "%ld:%02ld:%02ld",
             (long)(rem / 3600), (long)((rem % 3600) / 60), (long)(rem % 60));
  } else {
    snprintf(tbuf, sizeof(tbuf), "%02ld:%02ld",
             (long)(rem / 60), (long)(rem % 60));
  }
  String ts(tbuf);
  bool urgent = (rem <= 10);
  uint16_t lblCol  = urgent ? dma->color565(255, 110, 90) : dma->color565(255, 200, 120);
  uint16_t timeCol = urgent ? (((f / 3) % 2) ? dma->color565(255, 80, 70) : dma->color565(255, 255, 255))
                            : dma->color565(255, 240, 180);
  uint16_t barCol  = urgent ? dma->color565(255, 65, 55) : haTimer.color;

  drawScrollableLine(2, 20, PANEL_W - 4, haTimer.label, lblCol, f, true);
  int tw = getUTF8TextWidth(ts, 1, false);
  dma->setTextSize(1);
  dma->setTextWrap(false);
  dma->setTextColor(timeCol);
  drawUTF8Text((PANEL_W - tw) / 2, 30, ts, 1, false);

  const int bx = 4, by = 40, bw = 56;
  dma->fillRect(bx, by, bw, 2, dma->color565(35, 38, 50));
  if (haTimer.totalSec > 0) {
    float pct = (float)rem / (float)haTimer.totalSec;
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 1.0f) pct = 1.0f;
    int fw = (int)roundf(bw * pct);
    if (fw > 0) dma->fillRect(bx, by, fw, 2, barCol);
  }
}

/* ==================== 7. EXPIRATION TICK (Core 1) ==================== */
void haTickNotifications() {
  if (haTimer.active && haTimerRemainingSec() <= 0) {
    String doneLabel = haTimer.label;
    bool notifyDone  = haTimer.notifyDone;
    haTimer = HaTimer();
    if (notifyDone) {
      JsonDocument nd;
      nd["text"]     = String("🔔 ") + doneLabel + "\nFERTIG!";
      nd["color"]    = "#ffaa33";
      nd["border"]   = "#ff5500";
      nd["blink"]    = true;
      nd["duration"] = 20;
      nd["priority"] = 2;
      nd["wake"]     = true;
      nd["tag"]      = "ha_timer_done";
      String out;
      serializeJson(nd, out);
      haHandleNotifyJson(out);
    }
  }

  uint32_t now = millis();
  bool changed = false;
  for (int i = 0; i < MAX_NOTIFS; i++) {
    if (haNotifs[i].active && haNotifs[i].endsAt > 0 && now > haNotifs[i].endsAt) {
      bool wasActive = (i == activeNotifIdx);
      haNotifs[i] = HaNotification();
      if (wasActive) changed = true;
    }
  }
  if (changed) applyActiveNotification();

  if (haWidget.active && haWidget.endsAt > 0 && now > haWidget.endsAt) {
    haWidget.active = false;
    if (mode == MODE_WIDGET) {
      mode = (activeNotifIdx >= 0) ? MODE_MSG : MODE_CLOCK;
      mqttStateDirty = true;
    }
  }
  if (mode == MODE_IMAGE && imageEndsAt > 0 && now > imageEndsAt) {
    imageEndsAt             = 0;
    imageCaption            = "";
    imageWake               = false;
    imageBrightnessOverride = 0;
    mode = (activeNotifIdx >= 0) ? MODE_MSG : (haWidget.active ? MODE_WIDGET : MODE_CLOCK);
    mqttStateDirty = true;
  }
  if (mode == MODE_CELEBRATE && celebEndsAt > 0 && now > celebEndsAt) {
    celebEndsAt             = 0;
    celebWake               = false;
    celebBrightnessOverride = 0;
    closeGif();
    mode = (activeNotifIdx >= 0) ? MODE_MSG : (haWidget.active ? MODE_WIDGET : MODE_CLOCK);
    mqttStateDirty = true;
  }
}
