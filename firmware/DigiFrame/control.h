/* DigiFrame — shared control layer (one implementation per action) */
#pragma once

/**********************  10b. CONTROL LAYER  **************************/
/* Every config / command action lives here exactly once, so the two
 * front-ends stay in lock-step and can't drift:
 *   - the local HTTP dashboard (web_portal.h) runs on core 1 and calls
 *     these ctl* functions directly;
 *   - the Telegram bot (telegram.h) and the Home Assistant MQTT client
 *     (mqtt_ha.h) run on core 0 and must marshal to core 1 via
 *     postAction() — loop() then calls the ctl*.
 * ALL of these run on core 1: they touch LittleFS / the DMA panel /
 * openGif / saveConfig, none of which are safe from a core-0 task. */

void ctlSendMsg(const String &text, bool pin) {
  String t = text; t.trim();
  t.replace("\\n", "\n");
  if (!t.length()) return;
  if (mode == MODE_CELEBRATE) {
    celebMsg   = t;
    scrollText = t;
    scrollX    = 0;
    mqttStateDirty = true;
    return;
  }
  activeNotifIdx        = -1;
  msgColor              = C_MSG;
  msgHasBg              = false;
  msgHasBorder          = false;
  msgBlink              = false;
  msgWake               = false;
  msgBrightnessOverride = 0;
  scrollText = t;
  scrollX = 0;
  mode = MODE_MSG;
  msgEndsAt = pin ? 0 : (millis() + MSG_MINUTES * 60000UL);
  mqttStateDirty = true;
}

void ctlSetBrightness(int v, bool persist = true) {
  userBrightness = constrain(v, 1, 255);
  if (displayPower && !isNightMode) dma->setBrightness8(userBrightness);
  if (persist) markConfigDirty();
  mqttStateDirty = true;
}

void ctlSetPower(bool on) {
  displayPower = on;
  if (!on) {
    dma->fillScreen(0); dma->flipDMABuffer();
    dma->fillScreen(0); dma->flipDMABuffer();
    dma->setBrightness8(0);
    displayBlanked = true;
  } else {
    displayBlanked = false;
    dma->setBrightness8(isNightMode ? 1 : userBrightness);
  }
  mqttStateDirty = true;
}

bool ctlPlayGif(const String &name) {          // name = "foo.gif" or "/foo.gif"
  String p = name.startsWith("/") ? name : "/" + name;
  if (openGif(p, true)) {
    if (mode != MODE_MSG && mode != MODE_CELEBRATE) mode = MODE_GIF;
    mqttStateDirty = true;
    return true; 
  }
  return false;
}

bool ctlDelGif(const String &name) {
  String p = name.startsWith("/") ? name : "/" + name;
  if (currentGifPath == p) {
    closeGif();
    mode = MODE_CLOCK;
  }
  bool ok = LittleFS.remove(p);
  if (ok) mqttDiscoveryDirty = true;
  return ok;
}

void ctlSetInterval(int minutes) {
  charEveryMs = (minutes <= 0) ? 0 : (uint32_t)minutes * 60000UL;
  saveConfig();
  mqttStateDirty = true;
}

void ctlCelebrate() {                          // celebrate today's special day, else a generic one
  SpecialDay *e = todaysEvent();
  if (e) startCelebration(e->type, e->message);
  else   startCelebration("custom", "");       // startCelebration supplies a default banner
  mqttStateDirty = true;
}

void ctlApplyThemePreset(const String &preset) {
  String p = preset; p.trim();
  if (p.equalsIgnoreCase("Pastel")) {
    theme.hourHex = "#ffb3de"; theme.minHex = "#ffb3de"; theme.colonHex = "#ffb3de";
    theme.secHex  = "#ffb3de"; theme.dateHex = "#c8beff"; theme.tempHex = "#add8ff";
    theme.calTimeHex = "#ffffff"; currentThemePreset = "Pastel";
  } else if (p.equalsIgnoreCase("Cyberpunk")) {
    theme.hourHex = "#00ffff"; theme.minHex = "#ff2a85"; theme.colonHex = "#ffe600";
    theme.secHex  = "#00ff9f"; theme.dateHex = "#b967ff"; theme.tempHex = "#05d9e8";
    theme.calTimeHex = "#f5d300"; currentThemePreset = "Cyberpunk";
  } else if (p.equalsIgnoreCase("Warm")) {
    theme.hourHex = "#ffcc88"; theme.minHex = "#ffaa66"; theme.colonHex = "#ff7744";
    theme.secHex  = "#ffdd99"; theme.dateHex = "#e0b090"; theme.tempHex = "#ff9966";
    theme.calTimeHex = "#ffe0b2"; currentThemePreset = "Warm";
  } else if (p.equalsIgnoreCase("Ocean")) {
    theme.hourHex = "#7fe5ff"; theme.minHex = "#4dc3ff"; theme.colonHex = "#99f2ff";
    theme.secHex  = "#00ffa6"; theme.dateHex = "#80bfff"; theme.tempHex = "#66d9ff";
    theme.calTimeHex = "#b3f0ff"; currentThemePreset = "Ocean";
  } else if (p.equalsIgnoreCase("Forest")) {
    theme.hourHex = "#98fb98"; theme.minHex = "#66dd88"; theme.colonHex = "#ccff99";
    theme.secHex  = "#ffdd66"; theme.dateHex = "#a3d9a5"; theme.tempHex = "#77ccff";
    theme.calTimeHex = "#d9f7be"; currentThemePreset = "Forest";
  } else if (p.equalsIgnoreCase("Alarm")) {
    theme.hourHex = "#ff3b30"; theme.minHex = "#ff3b30"; theme.colonHex = "#ff9500";
    theme.secHex  = "#ffcc00"; theme.dateHex = "#ff6b6b"; theme.tempHex = "#ffa07a";
    theme.calTimeHex = "#ffd60a"; currentThemePreset = "Alarm";
  } else if (p.equalsIgnoreCase("Christmas")) {
    theme.hourHex = "#ff3344"; theme.minHex = "#33dd66"; theme.colonHex = "#ffdd55";
    theme.secHex  = "#ffffff"; theme.dateHex = "#ffd700"; theme.tempHex = "#99ddff";
    theme.calTimeHex = "#fff3b0"; currentThemePreset = "Christmas";
  } else {
    currentThemePreset = "Custom";
  }
  applyThemeColors();
  markConfigDirty();
  mqttStateDirty = true;
}

bool ctlSetRawImage(const uint8_t *rgb565Data, size_t len, uint32_t durationSec, const String &caption, bool wake) {
  if (!gifCanvas || !rgb565Data || len != GIF_CANVAS_BYTES) return false;
  closeGif();
  memcpy(gifCanvas, rgb565Data, len);
  imageCaption            = caption;
  imageCaption.trim();
  imageEndsAt             = durationSec ? (millis() + durationSec * 1000UL) : 0;
  imageWake               = wake;
  imageBrightnessOverride = 0;
  mode                    = MODE_IMAGE;
  mqttStateDirty          = true;
  return true;
}

/* ---- special days (date + type + message) ---- */
bool ctlAddEvent(const String &date, const String &type, const String &message) {
  String d = date; d.trim();
  if (d.length() != 5 || d[2] != '-') return false;       // "MM-DD"
  String t = (type == "birthday") ? "birthday" : "custom";
  String m = message; m.trim(); m.replace("\\n", "\n");
  for (int i = 0; i < numEvents; i++)                     // update an existing date in place
    if (events[i].date == d) { events[i] = { d, t, m }; saveEvents(); logLine("event updated " + d); return true; }
  if (numEvents >= MAX_EVENTS) return false;
  events[numEvents++] = { d, t, m };
  saveEvents();
  logLine("event added " + d + " (" + t + ")");
  return true;
}
bool ctlDelEvent(const String &date) {
  String d = date; d.trim();
  for (int k = 0; k < numEvents; k++)
    if (events[k].date == d) {
      for (int j = k; j < numEvents - 1; j++) events[j] = events[j + 1];
      numEvents--;
      saveEvents();
      logLine("event deleted " + d);
      return true;
    }
  return false;
}
String ctlListEventsJson() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < numEvents; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["date"]    = events[i].date;
    o["type"]    = events[i].type;
    o["message"] = events[i].message;
  }
  String out; serializeJson(doc, out); return out;
}
/* ---- Home Assistant / MQTT config ---- */
void ctlSetMqtt(bool en, const String &host, int port, const String &user, const String &pass) {
  mqttEnable = en;
  mqttHost = host; mqttHost.trim();
  if (port > 0) mqttPort = port;
  mqttUser = user;
  if (pass.length()) mqttPass = pass;          // keep existing if the field is left blank
  saveConfig();
  mqttConfigDirty = true;                       // mqttTask reconnects on core 0
  logLine("MQTT config updated (enable=" + String(en ? "yes" : "no") + ", host=" + mqttHost + ")");
}


void ctlStop() {
  if (mode == MODE_TEST) wCode = testSavedWCode;  // restore spoofed weather
  closeGif();
  haClearAllNotifs();
  haWidget.active         = false;
  celebEndsAt             = 0;
  celebWake               = false;
  celebBrightnessOverride = 0;
  imageEndsAt             = 0;
  imageCaption            = "";
  imageWake               = false;
  imageBrightnessOverride = 0;
  scrollText              = "";
  mode = MODE_CLOCK;
  mqttStateDirty = true;
}

bool ctlSetLoc(const String &lat, const String &lon) {
  String la = lat; la.trim();
  String lo = lon; lo.trim();
  float flat = la.toFloat(), flon = lo.toFloat();
  if (!la.length() || !lo.length() || flat < -90 || flat > 90 || flon < -180 || flon > 180)
    return false;
  strlcpy(cfgLat, la.c_str(), sizeof(cfgLat));
  strlcpy(cfgLon, lo.c_str(), sizeof(cfgLon));
  saveConfig();
  weatherNow = true;                           // weatherTask refetches right away
  logLine("location updated -> " + la + "," + lo);
  return true;
}

bool ctlSetWifi(const String &ssid, const String &pass) {
  String s = ssid; s.trim();
  if (!s.length()) return false;
  cfgWifiSsid = s;
  cfgWifiPass = pass;
  saveConfig();
  wifiRetryNow = true;                         // wifiManagerTick() reconnects on core 1
  logLine("WiFi creds updated -> '" + cfgWifiSsid + "'");
  return true;
}


void ctlSetTimezone(const String &tz) {
  if (!tz.length()) return;
  cfgTimezone = tz;
  setenv("TZ", cfgTimezone.c_str(), 1);
  tzset();
  time_t now = time(nullptr);
  localtime_r(&now, &tmNow);
  struct tm gmt;
  gmtime_r(&now, &gmt);
  tzOffsetSec = (tmNow.tm_hour - gmt.tm_hour) * 3600 + (tmNow.tm_min - gmt.tm_min) * 60;
  if (tmNow.tm_mday > gmt.tm_mday || (tmNow.tm_mday == 1 && gmt.tm_mday > 1)) tzOffsetSec += 86400;
  else if (tmNow.tm_mday < gmt.tm_mday || (gmt.tm_mday == 1 && tmNow.tm_mday > 1)) tzOffsetSec -= 86400;
  saveConfig();
  logLine("Timezone set: " + cfgTimezone + (tmNow.tm_isdst > 0 ? " [Summer/DST]" : " [Winter/Standard]"));
}

void ctlSetTz(int seconds) {
  tzOffsetSec = constrain(seconds, -12 * 3600, 14 * 3600);
  int hrs = -tzOffsetSec / 3600;
  int mins = abs((tzOffsetSec % 3600) / 60);
  char buf[32];
  if (mins) snprintf(buf, sizeof(buf), "UTC%+d:%02d", hrs, mins);
  else snprintf(buf, sizeof(buf), "UTC%+d", hrs);
  ctlSetTimezone(String(buf));
}

void ctlSetTimeFmt(bool is24) {
  use24h = is24;
  saveConfig();
  logLine(String("time format set: ") + (use24h ? "24h" : "12h"));
}

void ctlSetRotation(int rot) {
  if (rot == 0 || rot == 90 || rot == 180 || rot == 270) {
    displayRotation = rot;
    dma->setRotation(displayRotation / 90);
    saveConfig();
    logLine("display rotation set: " + String(displayRotation));
  }
}

void ctlSetLang(int lang) {
  cfgLang = lang;
  saveConfig();
  logLine("language set: " + String(lang == 1 ? "DE" : "EN"));
}


/* ---- read-only views shared by HTTP (must run on core 1) ---- */

String ctlListGifsJson() {
  String out = "[";
  File root = LittleFS.open("/");
  File f = root.openNextFile();
  bool first = true;
  while (f) {
    String nm = f.name();
    if (nm.endsWith(".gif")) {
      if (!first) out += ",";
      out += "\"" + nm + "\"";
      first = false;
    }
    f = root.openNextFile();
  }
  out += "]";
  return out;
}

String ctlStatusJson() {
  JsonDocument d;
  d["ssid"]     = cfgWifiSsid;
  d["lat"]      = cfgLat;
  d["lon"]      = cfgLon;
  d["tz"]       = tzOffsetSec;
  d["timezone"] = cfgTimezone;
  d["24h"]      = use24h;
  d["rot"]      = displayRotation;
  d["lang"]     = cfgLang;
  d["bright"]   = userBrightness;
  d["interval"] = charEveryMs / 60000UL;
  d["mode"]     = (int)mode;
  d["heap"]     = ESP.getFreeHeap() / 1024;
  d["ip"]       = WiFi.localIP().toString();
  d["wifi"]     = (WiFi.status() == WL_CONNECTED)
                    ? "connected, IP " + WiFi.localIP().toString()
                    : String(portalActive ? "hotspot mode — enter your WiFi above"
                                          : "disconnected");
  d["mqttEn"]   = mqttEnable;
  d["mqttHost"] = mqttHost;
  d["mqttPort"] = mqttPort;
  d["mqttUser"] = mqttUser;
  d["cdepth"]   = panelColorDepth;
  String out;
  serializeJson(d, out);
  return out;
}

String ctlLogsText() {
  String out;
  if (logBuf) {
    if (logMutex) xSemaphoreTake(logMutex, portMAX_DELAY);
    for (int i = 0; i < LOG_LINES; i++) {
      const char *l = logBuf[(logHead + i) % LOG_LINES];
      if (l[0]) { out += l; out += '\n'; }
    }
    if (logMutex) xSemaphoreGive(logMutex);
  }
  if (!out.length()) out = "(no logs yet)";
  return out;
}
