/**********************************************************************
 *  DIGIFRAME  —  64x64 HUB75 Smart Clock
 *  ESP32-S3 (N16R8)  +  P2.5 64x64 HUB75 panel
 *
 *  FEATURES
 *   - NTP clock + Open-Meteo weather (no API key needed) + living ambient scene
 *   - Automatic night mode (dim glow after midnight)
 *   - On-device dashboard (http://digiframe.local): GIF upload, WiFi,
 *     brightness, messages, logs
 *   - WiFi setup mode: if WiFi can't connect, the clock starts its own
 *     hotspot and shows a QR code on the panel — scan to join, then the
 *     config page opens (captive portal) to enter your WiFi. When the
 *     stored network comes back, it reconnects automatically.
 *   - Telegram bot remote control with tap-able button menus (/menu):
 *       /msg <text>        scroll a message for ~10 minutes
 *       /pin <text>        scroll a message until Stop
 *       /play <name>       play a stored GIF on loop (or tap ▶ Play GIF)
 *       /list  /del <name>
 *       /brightness <1-255> (or tap 💡 Brightness)
 *       /event add MM-DD <type> <message>   /event del MM-DD   /events
 *       /celebrate  /test  /stop  /status  /help
 *     (GIF upload is done on the dashboard, not through Telegram)
 *   - Special days: give a date a TYPE (custom / birthday) and a message; at
 *     00:00 the clock auto-runs the themed celebration (fireworks or cake +
 *     rotating banner) all day long. Manual preview via /celebrate.
 *   - Home Assistant integration over MQTT (optional): brightness, message,
 *     celebrate/stop, plus temperature/mode sensors, via MQTT discovery.
 *
 *  FILES (Arduino IDE shows these as tabs; include order matters)
 *   config.h        user config + pin map (compile-time defaults)
 *   globals.h       globals, cross-core queue, background tasks, colors
 *   gif_player.h    GIF decode callbacks + open/close + character pack
 *   events_store.h  special days + persisted config on LittleFS
 *   weather.h       Open-Meteo fetch + weather icons
 *   scene.h         clock face + ambient scene
 *   scroll.h        scrolling text renderer
 *   party.h         celebration (special-day) mode + test mode
 *   control.h       shared control layer (HTTP + MQTT call the same ctl*)
 *   web_portal.h    Dashboard + HTTP API routes
 *   mqtt_ha.h       Home Assistant integration via MQTT (optional)
 *   qr_display.h    on-panel QR codes for setup mode
 *   wifi_manager.h  WiFi connect, hotspot fallback, auto-reconnect
 *
 *  LIBRARIES (Arduino IDE -> Library Manager unless noted)
 *   - "ESP32 HUB75 LED MATRIX PANEL DMA Display" (mrfaptastic)
 *   - "Adafruit GFX Library"
 *   - "AnimatedGIF" (Larry Bank)
 *   - "ArduinoJson"
 *   - "PubSubClient" (Nick O'Leary)
 *   (QR codes use the espressif__qrcode component bundled with the core)
 *
 *  BOARD SETTINGS (Tools menu)
 *   Board: "ESP32S3 Dev Module"
 *   Flash Size: 16MB | PSRAM: "OPI PSRAM"
 *   Partition Scheme: "Custom" (uses this sketch's partitions.csv —
 *     4MB OTA app slots + ~7.9MB ffat data for LittleFS)
 *
 *  CLI BUILD (see FLASHING.md)
 *   arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=custom,CDCOnBoot=cdc --output-dir build firmware/DigiFrame
 *
 *  FILES to place on LittleFS (upload via the dashboard, or once via
 *  the "ESP32 Sketch Data Upload" plugin):
 *   /cake.gif       64x64 animation used by the "birthday" celebration type
 *   /idle.gif       optional cute idle animation
 *********************************************************************/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <time.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <AnimatedGIF.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>

#include "config.h"
#include "globals.h"
#include "utf8_emoji.h"
#include "gif_player.h"
#include "events_store.h"
#include "weather.h"
#include "ha_features.h"
#include "scene.h"
#include "scroll.h"
#include "party.h"
#include "control.h"
#include "web_portal.h"
#include "mqtt_ha.h"
#include "qr_display.h"
#include "wifi_manager.h"

/* Boot-time memory probe. Internal (non-PSRAM) DRAM is the binding resource
   on this board — WiFi, the panel's DMA framebuffer and every TLS session
   compete for it, and PSRAM cannot substitute (see config.h). Allocators
   that need a *contiguous* block care about `largest`, not the total, so
   print both around anything big in setup(). */
static void heapReport(const char *where) {
  Serial.printf("[heap] %-22s internal free %6u  largest %6u | psram free %7u\n",
                where,
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  Serial.flush();
  delay(20);        // USB-CDC: let the line drain in case the next call abort()s
}

static const char* resetReasonStr(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "Power-on";
    case ESP_RST_EXT:       return "External pin reset";
    case ESP_RST_SW:        return "Software reset";
    case ESP_RST_PANIC:     return "Software panic / exception";
    case ESP_RST_INT_WDT:   return "Interrupt watchdog reset";
    case ESP_RST_TASK_WDT:  return "Task watchdog reset";
    case ESP_RST_WDT:       return "Other watchdog reset";
    case ESP_RST_DEEPSLEEP: return "Deep sleep wake";
    case ESP_RST_BROWNOUT:  return "Brownout (voltage sag / power drop)";
    case ESP_RST_SDIO:      return "SDIO reset";
    default:                return "Unknown";
  }
}

/**********************  13. SETUP  ***********************************/
void setup() {
  Serial.begin(115200);
  delay(300);
  logMutex    = xSemaphoreCreateMutex();
  actionMutex = xSemaphoreCreateMutex();
  initPsramGlobals();
  bootResetReason = String(resetReasonStr(esp_reset_reason()));
  logLine("Boot reset reason: " + bootResetReason);

  /* ---- filesystem + persisted config (may override WiFi/TG creds) ----
     NB: the fatflash partition scheme labels the data partition "ffat"
     (not the LittleFS default "spiffs") — pass the label explicitly or
     the mount fails and nothing (config/GIFs) ever persists. */
  if (!LittleFS.begin(true, "/littlefs", 10, "ffat"))
    Serial.println("LittleFS mount failed!");
  loadConfig();
  loadEvents();
  loadCalendar();
  seedDefaultGifs();          // one-time copy of the embedded default pack
  heapReport("after LittleFS");

  /* ---- matrix ---- */
  int8_t r1 = R1_PIN, g1 = G1_PIN, b1 = B1_PIN;
  int8_t r2 = R2_PIN, g2 = G2_PIN, b2 = B2_PIN;
  if (colorOrder == 1) { // RBG
      g1 = B1_PIN; b1 = G1_PIN;
      g2 = B2_PIN; b2 = G2_PIN;
  } else if (colorOrder == 2) { // GRB
      r1 = G1_PIN; g1 = R1_PIN;
      r2 = G2_PIN; g2 = R2_PIN;
  } else if (colorOrder == 3) { // GBR
      r1 = G1_PIN; g1 = B1_PIN; b1 = R1_PIN;
      r2 = G2_PIN; g2 = B2_PIN; b2 = R2_PIN;
  } else if (colorOrder == 4) { // BRG
      r1 = B1_PIN; g1 = R1_PIN; b1 = G1_PIN;
      r2 = B2_PIN; g2 = R2_PIN; b2 = G2_PIN;
  } else if (colorOrder == 5) { // BGR
      r1 = B1_PIN; b1 = R1_PIN;
      r2 = B2_PIN; b2 = R2_PIN;
  }

  HUB75_I2S_CFG::i2s_pins pins = {
    r1, g1, b1,
    r2, g2, b2,
    A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
    LAT_PIN, OE_PIN, CLK_PIN
  };
  HUB75_I2S_CFG cfg(PANEL_W, PANEL_H, 1, pins);
  cfg.latch_blanking = 2;          // helps ghosting on some P2.5 panels
  cfg.clkphase = false;            // flip if you see column shift
  cfg.double_buff = true;          // back-buffer drawing; flip atomically → zero tearing/flicker
  cfg.setPixelColorDepthBits(panelColorDepth);   // internal-DRAM budget — runtime configurable
  dma = new CaptureMatrixPanel(cfg);
  dma->begin();
  applyThemeColors();
  msgColor = C_MSG;
  heapReport("after dma->begin()");
  dma->setBrightness8(min((uint8_t)30, userBrightness)); // gentle boot brightness to avoid brownout spike
  dma->setRotation(displayRotation / 90);
  dma->fillScreen(0);
  dma->setTextSize(1);
  dma->setTextColor(C_TIME);
  dma->setCursor(1, 12);
  dma->print("HELLO");

  /* ---- wifi (falls back to hotspot + on-screen QR portal) ---- */
  if (wifiConnect(20000)) {
    logLine("WiFi OK, IP " + WiFi.localIP().toString());
    dma->setBrightness8(userBrightness);
  } else {
    logLine("WiFi FAILED — starting setup hotspot");
    startPortal();
  }

  /* ---- time — SNTP with POSIX timezone & automatic DST rules ---- */
  configTzTime(cfgTimezone.c_str(), "pool.ntp.org", "time.google.com");
  if (WiFi.status() == WL_CONNECTED) {
    time_t now = 0;
    uint32_t t0 = millis();
    while (now < 8 * 3600 && millis() - t0 < 15000) { now = time(nullptr); delay(200); }
    localtime_r(&now, &tmNow);
    logLine("Time sync: " + String(now > 8 * 3600 ? "OK" : "FAILED"));
  }
  /* ---- local dashboard: http://digiframe.local / http://192.168.4.1 ---- */
  setupWeb();
  if (WiFi.status() == WL_CONNECTED && MDNS.begin("digiframe"))
    MDNS.addService("http", "tcp", 80);

  /* ---- first weather ---- */
  if (WiFi.status() == WL_CONNECTED) fetchWeather();
  if (gifPtr) gifPtr->begin(LITTLE_ENDIAN_PIXELS);

  xTaskCreatePinnedToCore(weatherTask, "weather",  4096, NULL, 1, &weatherTaskHandle, 0);
  xTaskCreatePinnedToCore(mqttTask,    "mqtt",     6144, NULL, 1, &mqttTaskHandle,    0);

  heapReport("end of setup()");
  Serial.println("DigiFrame ready.");
}

/**********************  14. MAIN LOOP  *******************************/
void loop() {
  web.handleClient();              // local dashboard / captive portal
  wifiManagerTick();               // portal DNS, STA retries, auto-recover

  uint32_t ms = millis();

  /* --- once per second: time, night mode, celebration trigger --- */
  if (ms - lastSecondAt >= 1000) {
    lastSecondAt = ms;
    time_t now = time(nullptr);
    localtime_r(&now, &tmNow);

    if (configDirty && ms - configDirtyAt >= 15000) {
      saveConfig();
    }
    haTickNotifications();

    // night mode (skipped during a celebration; setup QR must stay scannable).
    if (mode != MODE_CELEBRATE && mode != MODE_SETUP) {
      if (cfgNightOverride == 1) isNightMode = true;
      else if (cfgNightOverride == 2) isNightMode = false;
      else {
        // Auto schedule 1
        bool dayEnabled = (cfgNightDays & (1 << tmNow.tm_wday));
        bool inTime = false;
        if (cfgNightStart < cfgNightEnd) {
          inTime = (tmNow.tm_hour >= cfgNightStart && tmNow.tm_hour < cfgNightEnd);
        } else {
          inTime = (tmNow.tm_hour >= cfgNightStart || tmNow.tm_hour < cfgNightEnd);
        }

        // Auto schedule 2
        bool dayEnabled2 = (cfgNightDays2 & (1 << tmNow.tm_wday));
        bool inTime2 = false;
        if (cfgNightStart2 < cfgNightEnd2) {
          inTime2 = (tmNow.tm_hour >= cfgNightStart2 && tmNow.tm_hour < cfgNightEnd2);
        } else {
          inTime2 = (tmNow.tm_hour >= cfgNightStart2 || tmNow.tm_hour < cfgNightEnd2);
        }

        isNightMode = (dayEnabled && inTime) || (dayEnabled2 && inTime2);
      }
    } else {
      isNightMode = false;
    }

    // auto-start the celebration at 00:00 on a special day (not while in setup)
    String today = todayMMDD();
    if (!portalActive && today != lastCelebDate) {
      for (int i = 0; i < numEvents; i++) {
        if (events[i].date == today) {
          lastCelebDate = today;
          startCelebration(events[i].type, events[i].message);
          break;
        }
      }
    }
    // celebration day sanity: if an auto-started celebration is no longer
    // today's date (i.e. the day rolled over), return to clock.
    // lastCelebDate is only set by the auto-trigger, so a manual /celebrate
    // (lastCelebDate stays "") is never force-exited here.
    if (mode == MODE_CELEBRATE && lastCelebDate.length() && todayMMDD() != lastCelebDate) {
      closeGif(); mode = MODE_CLOCK;
      logLine("celebration auto-ended (date rolled over)");
    }
  }

  /* --- consume pending commands posted from core 0 (Web/MQTT) on
         core 1. Touching LittleFS/DMA is only safe here. --- */
  ActionRequest req;
  while (popAction(req)) {
    switch (req.cmd) {
      case CMD_PLAY_GIF:        ctlPlayGif(req.strArg);                       break;
      case CMD_MSG:             ctlSendMsg(req.strArg, false);                break;
      case CMD_PIN:             ctlSendMsg(req.strArg, true);                 break;
      case CMD_STOP:            ctlStop();                                    break;
      case CMD_CELEBRATE:       (req.strArg.length() || req.strArg2.length())
                                  ? startCelebration(req.strArg, req.strArg2)
                                  : ctlCelebrate();                           break;
      case CMD_TEST:            startTest(req.strArg);                        break;
      case CMD_BRIGHTNESS:      ctlSetBrightness(req.intArg, true);           break;
      case CMD_BRIGHTNESS_TEMP: ctlSetBrightness(req.intArg, false);          break;
      case CMD_NIGHTMODE:
        cfgNightOverride = req.intArg;
        markConfigDirty();
        mqttStateDirty = true;
        break;
      case CMD_POWER:           ctlSetPower(req.intArg != 0);                 break;
      case CMD_NOTIFY_JSON:     haHandleNotifyJson(req.strArg);               break;
      case CMD_WIDGET_JSON:     haHandleWidgetJson(req.strArg);               break;
      case CMD_INDICATOR_JSON:  haSetIndicatorJson(req.strArg, req.intArg);   break;
      case CMD_SENSORS_JSON:    haSetSensorsJson(req.strArg);                 break;
      case CMD_PAGE_JSON:       haHandlePageJson(req.strArg);                 break;
      case CMD_TIMER_JSON:      haHandleTimerJson(req.strArg);                break;
      case CMD_THEME:           ctlApplyThemePreset(req.strArg);              break;
      case CMD_CAMEOS:          ctlSetInterval(req.intArg ? 10 : 0);          break;
      case CMD_SCENE_EVENT:     triggerSceneEventByName(req.strArg);          break;
      case CMD_COUNTDOWN_MODE: {
        String m = req.strArg; m.trim(); m.toLowerCase();
        if      (m == "off")                           cfgCdMode = "off";
        else if (m == "xmas" || m == "christmas")      cfgCdMode = "xmas";
        else if (m == "newyear" || m == "new year")    cfgCdMode = "newyear";
        else if (m == "custom")                        cfgCdMode = "custom";
        else                                           cfgCdMode = "auto";
        markConfigDirty();
        mqttStateDirty = true;
        break;
      }
      case CMD_OTA_URL: {
        String url = req.strArg;
        if (!url.startsWith("https://github.com/fscorrupt/DigiFrame-HA/releases/download/") ||
            !url.endsWith(".bin") || url.indexOf("fullflash") >= 0) {
          logLine("OTA GH rejected URL: " + url);
          break;
        }
        closeGif();
        dma->fillScreen(0);
        dma->setTextSize(1);
        dma->setTextColor(dma->color565(90, 220, 255));
        dma->setCursor(6, 20); dma->print("GITHUB");
        dma->setCursor(6, 30); dma->print("OTA...");
        dma->flipDMABuffer();
        logLine("OTA GH start: " + url);
        WiFiClientSecure client;
        client.setInsecure();
        HTTPClient http;
        http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
        http.setTimeout(30000);
        if (http.begin(client, url)) {
          int code = http.GET();
          if (code == HTTP_CODE_OK) {
            int len = http.getSize();
            if (len > 0 && Update.begin(len)) {
              size_t written = Update.writeStream(http.getStream());
              if (written == (size_t)len && Update.end(true)) {
                logLine("OTA GH success (" + String(written) + " B), rebooting...");
                dma->fillScreen(0);
                dma->setTextColor(dma->color565(50, 235, 110));
                dma->setCursor(6, 25); dma->print("OTA OK!");
                dma->flipDMABuffer();
                http.end();
                delay(800);
                ESP.restart();
              } else {
                logLine("OTA GH write failed: " + String(Update.getError()));
                Update.abort();
              }
            } else {
              logLine("OTA GH Update.begin failed len=" + String(len));
            }
          } else {
            logLine("OTA GH HTTP " + String(code));
          }
          http.end();
        } else {
          logLine("OTA GH http.begin failed");
        }
        break;
      }
      case CMD_REBOOT:          logLine("Reboot via MQTT"); delay(200); ESP.restart(); break;
      default: break;
    }
  }

  /* --- effective display power & brightness (supports wake overrides) --- */
  bool woken = (mode == MODE_SETUP) ||
               (mode == MODE_CELEBRATE && (displayPower || celebWake)) ||
               (mode == MODE_MSG && msgWake) ||
               (mode == MODE_WIDGET && haWidget.wake) ||
               (mode == MODE_IMAGE && imageWake);

  if (!displayPower && !woken) {
    if (!displayBlanked) {
      dma->fillScreen(0); dma->flipDMABuffer();
      dma->fillScreen(0); dma->flipDMABuffer();
      dma->setBrightness8(0);
      displayBlanked = true;
    }
    return;
  }
  if (displayBlanked) displayBlanked = false;

  if (mode != MODE_SETUP) {
    uint8_t target = userBrightness;
    if (mode == MODE_MSG && msgBrightnessOverride > 0) target = msgBrightnessOverride;
    else if (mode == MODE_WIDGET && haWidget.brightness > 0) target = haWidget.brightness;
    else if (mode == MODE_CELEBRATE) target = celebBrightnessOverride ? celebBrightnessOverride : CELEBRATE_BRIGHTNESS;
    else if (mode == MODE_IMAGE && imageBrightnessOverride > 0) target = imageBrightnessOverride;
    else if (isNightMode && !woken) target = 1;
    dma->setBrightness8(target);
  }

  /* --- render by mode --- */
  switch (mode) {
    case MODE_CLOCK: {
      static uint32_t lastFace = 0;
      if (ms - lastFace > 66) {
        lastFace = ms;
        if (!haCarouselRenderIfActive(frameNo)) renderClock();
        else frameNo++;
      }
      // random character cameo: open the GIF and switch to MODE_GIF for one pass;
      // loop() drives playback naturally — no blocking busy-wait
      if (charEveryMs && ms - lastIdleAt > charEveryMs) {
        lastIdleAt = ms;
        String p = pickRandomChar();
        if (p.length() && openGif(p)) mode = MODE_GIF;  // returns to MODE_CLOCK when GIF ends
      }
      break;
    }
    case MODE_MSG:
      if (gifOpen && gifPtr) {
        int res = gifPtr->playFrame(true, NULL);
        blitGifCanvas();
        int err = gifPtr->getLastError();
        if (err != GIF_SUCCESS && err != GIF_EMPTY_FRAME) {
          logLine("GIF decode error...");
          closeGif();
        } else if (res == 0) {
          if (gifIsUserPlay) gifPtr->reset();
          else closeGif();
        }
      }
      if (renderScroll(msgColor, !gifOpen, msgHasBg, msgBgColor, msgHasBorder, msgBorderColor, msgBlink)) {
        drawIndicators(ms / 66, isNightMode);
        dma->flipDMABuffer();
      }
      if (msgEndsAt && ms > msgEndsAt) {
        scrollText = "";
        if (activeNotifIdx >= 0) {
          haNotifs[activeNotifIdx] = HaNotification();
          applyActiveNotification();
        } else if (gifOpen && gifIsUserPlay) {
          mode = MODE_GIF;
        } else {
          closeGif();
          mode = isHaWidgetActive() ? MODE_WIDGET : MODE_CLOCK;
          mqttStateDirty = true;
        }
      }
      break;
    case MODE_GIF:
      if (gifOpen && gifPtr) {
        int res = gifPtr->playFrame(true, NULL);
        blitGifCanvas();
        drawIndicators(ms / 66, isNightMode);
        dma->flipDMABuffer();
        int err = gifPtr->getLastError();
        if (err != GIF_SUCCESS && err != GIF_EMPTY_FRAME) {
          // A GIF that can't be decoded would otherwise loop forever on a
          // black screen — report it once and return to the clock.
          // (GIF_EMPTY_FRAME is harmless — some GIFs have blank frames.)
          logLine("GIF decode error err=" + String(err) + " (" + currentGifPath + ") -> clock");
          closeGif();
          mode = MODE_CLOCK;
        } else if (res == 0) {
          if (gifIsUserPlay) {
            gifPtr->reset();
          } else {
            closeGif();
            mode = MODE_CLOCK;
          }
        }
      } else mode = MODE_CLOCK;
      break;
    case MODE_CELEBRATE:
      runCelebration();
      break;
    case MODE_TEST:
      runTest();
      break;
    case MODE_SETUP:
      renderSetupQR();             // static QR; redraws only when it changes
      break;
    case MODE_WIDGET: {
      static uint32_t lastWidget = 0;
      if (ms - lastWidget > 66) {
        lastWidget = ms;
        frameNo++;
        renderWidget(frameNo);
      }
      break;
    }
    case MODE_IMAGE: {
      static uint32_t lastImg = 0;
      if (ms - lastImg > 66) {
        lastImg = ms;
        frameNo++;
        blitGifCanvas();
        if (imageCaption.length()) {
          dma->fillRect(0, PANEL_H - 9, PANEL_W, 9, 0);
          drawScrollableLine(1, PANEL_H - 8, PANEL_W - 2, imageCaption, dma->color565(255, 255, 255), frameNo, true);
        }
        drawIndicators(frameNo, isNightMode);
        dma->flipDMABuffer();
      }
      break;
    }
  }
}
