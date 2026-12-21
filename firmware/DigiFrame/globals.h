/* DigiFrame — globals, cross-core command queue, background tasks, colors */
#pragma once

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <new>

/**********************  3. GLOBALS  **********************************/
class CaptureMatrixPanel : public MatrixPanel_I2S_DMA {
  uint16_t *backShadow  = nullptr;
  uint16_t *frontShadow = nullptr;

  inline void shadowFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
    if (!backShadow || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > PANEL_W ? PANEL_W : (x + w);
    int y1 = (y + h) > PANEL_H ? PANEL_H : (y + h);
    for (int py = y0; py < y1; py++) {
      uint16_t *row = backShadow + py * PANEL_W;
      for (int px = x0; px < x1; px++) row[px] = c;
    }
  }

public:
  CaptureMatrixPanel(const HUB75_I2S_CFG &opts) : MatrixPanel_I2S_DMA(opts) {
    size_t sz = (size_t)PANEL_W * PANEL_H * sizeof(uint16_t);
    backShadow  = (uint16_t*)ps_calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
    frontShadow = (uint16_t*)ps_calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
    if (!backShadow)  backShadow  = (uint16_t*)calloc(1, sz);
    if (!frontShadow) frontShadow = (uint16_t*)calloc(1, sz);
  }
  ~CaptureMatrixPanel() override {
    if (backShadow)  free(backShadow);
    if (frontShadow) free(frontShadow);
  }

  using MatrixPanel_I2S_DMA::drawFastVLine;
  using MatrixPanel_I2S_DMA::drawFastHLine;
  using MatrixPanel_I2S_DMA::fillRect;

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (backShadow && x >= 0 && x < PANEL_W && y >= 0 && y < PANEL_H) {
      backShadow[y * PANEL_W + x] = color;
    }
    MatrixPanel_I2S_DMA::drawPixel(x, y, color);
  }
  void fillScreen(uint16_t color) override {
    if (backShadow) {
      for (int i = 0; i < PANEL_W * PANEL_H; i++) backShadow[i] = color;
    }
    MatrixPanel_I2S_DMA::fillScreen(color);
  }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override {
    shadowFillRect(x, y, w, 1, color);
    MatrixPanel_I2S_DMA::drawFastHLine(x, y, w, color);
  }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) override {
    shadowFillRect(x, y, 1, h, color);
    MatrixPanel_I2S_DMA::drawFastVLine(x, y, h, color);
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
    shadowFillRect(x, y, w, h, color);
    MatrixPanel_I2S_DMA::fillRect(x, y, w, h, color);
  }
  inline void flipDMABuffer() {
    if (backShadow && frontShadow) {
      memcpy(frontShadow, backShadow, (size_t)PANEL_W * PANEL_H * sizeof(uint16_t));
    }
    MatrixPanel_I2S_DMA::flipDMABuffer();
  }
  const uint16_t* getFrontShadow() const { return frontShadow; }
};

CaptureMatrixPanel *dma = nullptr;
AnimatedGIF        *gifPtr = nullptr;
#define GIF_CANVAS_BYTES ((size_t)PANEL_W * PANEL_H * sizeof(uint16_t))
uint16_t           *gifCanvas = nullptr;

/* ---- runtime config: seeded from config.h defines, overridden by
        /config.json on LittleFS (editable from the web dashboard) ---- */
String cfgWifiSsid   = WIFI_SSID;
String cfgWifiPass   = WIFI_PASS;
String ntpServer     = "pool.ntp.org";
/* weather location — fixed char buffers (not String) because the web
   handler (core 1) writes while weatherTask (core 0) reads; a short
   strlcpy race is harmless, a String heap realloc race is not. */
char cfgLat[16]      = LATITUDE;
char cfgLon[16]      = LONGITUDE;
String cfgTimezone   = DEFAULT_TIMEZONE; // POSIX timezone string with automatic DST rules
int  tzOffsetSec     = TZ_OFFSET_SEC;   // UTC offset in seconds (runtime-configurable)
bool use24h          = (TIME_FORMAT == 24);
int  displayRotation = ROTATION;
int  cfgLang         = LANGUAGE;
/* ---- Home Assistant / MQTT (off by default; editable at runtime) ---- */
bool   mqttEnable = MQTT_ENABLE;
String mqttHost   = MQTT_HOST;
int    mqttPort   = MQTT_PORT;
String mqttUser   = MQTT_USER;
String mqttPass   = MQTT_PASS;
volatile bool mqttConfigDirty = false;  // set by web/BLE (core 1), applied by mqttTask (core 0)
volatile bool mqttDiscoveryDirty = false; // triggers HA discovery republish
volatile bool weatherNow   = false;  // web handler asks for an immediate refetch
bool          portalActive = false;  // setup hotspot + captive portal active
volatile bool wifiRetryNow = false;  // web handler asks for an immediate STA (re)connect
int           colorOrder      = 0;      // 0=RGB, 1=RBG (swap G↔B), 2=GRB, 3=GBR, 4=BRG, 5=BGR
#define swapColors (colorOrder == 1)   // legacy alias: true = swap G and B lines (colorOrder 1)
int           panelColorDepth = PANEL_COLOR_DEPTH; // bits per channel (3-8, default in config.h)
volatile bool isNightMode     = false;  // updated once per second in loop()

uint8_t       cfgNightStart = 0;     // 0-23 (default 00:00)
uint8_t       cfgNightEnd   = 7;     // 0-23 (default 07:00)
uint8_t       cfgNightDays  = 127;   // bitmask 0=Sun..6=Sat (127 = all days)
uint8_t       cfgNightStart2 = 0;    // 0-23 (default 00:00)
uint8_t       cfgNightEnd2   = 7;    // 0-23 (default 07:00)
uint8_t       cfgNightDays2  = 0;    // bitmask 0=Sun..6=Sat (0 = disabled)
uint8_t       cfgNightOverride = 0;  // 0=Auto, 1=Force ON, 2=Force OFF

/* holiday & custom countdown settings (persisted in /config.json) */
String        cfgCdMode  = "auto";   // "off", "auto", "xmas", "newyear", "custom"
String        cfgCdDate  = "";       // "YYYY-MM-DD" for custom countdown
String        cfgCdLabel = "";       // e.g. "Urlaub", "Ferien"

/* defined in later headers, called from the tasks below */
void fetchWeather();
void startCelebration(const String &type, const String &message);
void closeGif();

/* ---- cross-core command queue: the MQTT and Web tasks run on core 0,
        but only core 1 can safely update the screen state/LittleFS.
        Core 0 queues commands here; loop() on core 1 pops and executes
        them safely. All UI handlers on core 0 MUST perform their actions
        through postAction(), never call the ctl* functions directly. ---- */
enum ActionCmd {
  CMD_NONE, CMD_PLAY_GIF, CMD_MSG, CMD_PIN, CMD_STOP, CMD_CELEBRATE,
  CMD_BRIGHTNESS, CMD_BRIGHTNESS_TEMP, CMD_TEST, CMD_NIGHTMODE,
  CMD_POWER, CMD_NOTIFY_JSON, CMD_WIDGET_JSON, CMD_INDICATOR_JSON,
  CMD_SENSORS_JSON, CMD_PAGE_JSON, CMD_TIMER_JSON, CMD_THEME, CMD_CAMEOS,
  CMD_SCENE_EVENT, CMD_COUNTDOWN_MODE, CMD_OTA_URL, CMD_REBOOT
};
struct ActionRequest {
  ActionCmd  cmd     = CMD_NONE;
  String   strArg  = "";       // primary string (name / text / json / preset)
  String   strArg2 = "";       // secondary string (pass / lon / type)
  int      intArg  = 0;        // numeric (brightness / slot / bool)
};
#define ACTION_Q_SIZE 12
ActionRequest actionQueue[ACTION_Q_SIZE];
int actionQHead  = 0;
int actionQTail  = 0;
int actionQCount = 0;

/* ---- FreeRTOS task handles and mutexes ---- */
TaskHandle_t weatherTaskHandle = NULL;
TaskHandle_t mqttTaskHandle    = NULL;
SemaphoreHandle_t logMutex = NULL;
SemaphoreHandle_t actionMutex = NULL;

void postAction(ActionCmd cmd, String s1 = "", String s2 = "", int i1 = 0) {
  if (actionMutex && xSemaphoreTake(actionMutex, portMAX_DELAY)) {
    if (actionQCount >= ACTION_Q_SIZE) {
      // Drop oldest entry so the latest command is never lost
      actionQHead = (actionQHead + 1) % ACTION_Q_SIZE;
      actionQCount--;
    }
    actionQueue[actionQTail].cmd     = cmd;
    actionQueue[actionQTail].strArg  = s1;
    actionQueue[actionQTail].strArg2 = s2;
    actionQueue[actionQTail].intArg  = i1;
    actionQTail = (actionQTail + 1) % ACTION_Q_SIZE;
    actionQCount++;
    xSemaphoreGive(actionMutex);
  }
}

bool popAction(ActionRequest &out) {
  bool got = false;
  if (actionMutex && xSemaphoreTake(actionMutex, 0) == pdTRUE) {
    if (actionQCount > 0) {
      out = actionQueue[actionQHead];
      actionQueue[actionQHead] = ActionRequest();
      actionQHead = (actionQHead + 1) % ACTION_Q_SIZE;
      actionQCount--;
      got = true;
    }
    xSemaphoreGive(actionMutex);
  }
  return got;
}

enum Mode { MODE_CLOCK, MODE_MSG, MODE_GIF, MODE_CELEBRATE, MODE_TEST, MODE_SETUP, MODE_WIDGET, MODE_IMAGE };
Mode mode = MODE_CLOCK;

/* ---- display power, debounced config persist, diagnostics, HA states ---- */
bool          displayPower        = true;
bool          displayBlanked      = false;
volatile bool configDirty         = false;
uint32_t      configDirtyAt       = 0;
void markConfigDirty() { configDirty = true; configDirtyAt = millis(); }

volatile bool mqttStateDirty      = false;
String        bootResetReason     = "Unknown";
String        currentThemePreset  = "Custom";

uint32_t      celebEndsAt             = 0;
bool          celebWake               = false;
uint8_t       celebBrightnessOverride = 0;

uint16_t      msgColor                = 0;
uint16_t      msgBgColor              = 0;
uint16_t      msgBorderColor          = 0;
bool          msgHasBg                = false;
bool          msgHasBorder            = false;
bool          msgBlink                = false;
bool          msgWake                 = false;
uint8_t       msgBrightnessOverride   = 0;

uint32_t      imageEndsAt             = 0;
String        imageCaption            = "";
bool          imageWake               = false;
uint8_t       imageBrightnessOverride = 0;

String   scrollText     = "";
int      scrollX        = 0;
uint32_t msgEndsAt      = 0;          // millis when /msg expires (0 = pinned)
String   currentGifPath = "";
bool     gifOpen        = false;
bool     gifIsUserPlay  = false;   // true = /play or /celebrate, false = cameo (plays once)
File     fsGifFile;

/* ---- celebration (special-day) mode: merged party + special days ---- */
String   lastCelebDate  = "";         // "MM-DD" already celebrated today
String   celebMsg       = "";
String   celebType      = "custom";   // "custom" | "birthday" — drives the visual theme
uint8_t  celebPhase     = 0;          // 0 = visual, 1 = message banner
uint32_t celebPhaseAt   = 0;

/* ---- /test mode: cycles through every screen type ---- */
uint8_t  testStep       = 0;
uint32_t testStepAt     = 0;
int      testSavedWCode = -1;
String   testChat       = "";

float    wTemp          = NAN;
int      wCode          = -1;
uint32_t lastWeatherAt  = 0;
uint32_t lastBotAt      = 0;
uint32_t lastSecondAt   = 0;
uint32_t lastIdleAt     = 0;
uint8_t  userBrightness = DAY_BRIGHTNESS;
struct tm tmNow;

WebServer web(80);                    // local dashboard at http://digiframe.local

/* ---- in-memory log ring buffer (PSRAM), viewable from the dashboard ---- */
#define LOG_LINES    80
#define LOG_LINE_LEN 140
char (*logBuf)[LOG_LINE_LEN] = nullptr;
int      logHead = 0;
uint32_t logSeq  = 0;

void initPsramGlobals() {
  if (!gifPtr) {
    void *mem = ps_malloc(sizeof(AnimatedGIF));
    if (!mem) mem = malloc(sizeof(AnimatedGIF));
    if (mem) gifPtr = new (mem) AnimatedGIF();
  }
  if (!gifCanvas) {
    gifCanvas = (uint16_t*)ps_calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
    if (!gifCanvas) gifCanvas = (uint16_t*)calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
  }
  if (!logBuf) {
    logBuf = (char (*)[LOG_LINE_LEN])ps_calloc(LOG_LINES, LOG_LINE_LEN);
    if (!logBuf) logBuf = (char (*)[LOG_LINE_LEN])calloc(LOG_LINES, LOG_LINE_LEN);
  }
}

void logLine(const String &s) {
  uint32_t sec = millis() / 1000;
  if (logBuf) {
    if (logMutex) xSemaphoreTake(logMutex, portMAX_DELAY);
    snprintf(logBuf[logHead], LOG_LINE_LEN, "[%lu:%02lu] %s",
             (unsigned long)(sec / 60), (unsigned long)(sec % 60), s.c_str());
    logBuf[logHead][LOG_LINE_LEN - 1] = '\0';
    logHead = (logHead + 1) % LOG_LINES;
    logSeq++;
    if (logMutex) xSemaphoreGive(logMutex);
  }
  Serial.println(s);                  // also to Serial if a cable is attached
}
File     webUpload;
uint32_t charEveryMs    = 10UL * 60000UL;   // random character cameo interval

/* ---- background task: weather fetch on core 0 ---- */
void weatherTask(void *pv) {
  vTaskDelay(pdMS_TO_TICKS(2000));        // let setup() finish first
  uint32_t lastFetch = 0;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED &&
        (weatherNow || !lastFetch || millis() - lastFetch > 20UL * 60000UL)) {
      weatherNow = false;
      fetchWeather();
      lastFetch = millis();
    }
    vTaskDelay(pdMS_TO_TICKS(5000));      // short tick so weatherNow applies fast
  }
}

/**********************  4. COLORS  ***********************************/
struct ThemeColors {
  String hourHex = "#ffb3de";
  String minHex = "#ffb3de";
  String colonHex = "#ffb3de";
  String secHex = "#ffb3de";
  String dateHex = "#c8beff";
  String tempHex = "#add8ff";
  String calTimeHex = "#ffffff";
  
  uint16_t hour = 0;
  uint16_t minute = 0;
  uint16_t colon = 0;
  uint16_t seconds = 0;
  uint16_t date = 0;
  uint16_t temp = 0;
  uint16_t calTime = 0;
};
ThemeColors theme;

uint16_t hexToRGB565(String hex) {
  if (hex.startsWith("#")) hex = hex.substring(1);
  long num = strtol(hex.c_str(), NULL, 16);
  uint8_t r = num >> 16;
  uint8_t g = (num >> 8) & 0xFF;
  uint8_t b = num & 0xFF;
  // dma->color565 might crash if called before dma is initialized
  // safe fallback if dma is nullptr
  if (dma) return dma->color565(r, g, b);
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void applyThemeColors() {
  theme.hour = hexToRGB565(theme.hourHex);
  theme.minute = hexToRGB565(theme.minHex);
  theme.colon = hexToRGB565(theme.colonHex);
  theme.seconds = hexToRGB565(theme.secHex);
  theme.date = hexToRGB565(theme.dateHex);
  theme.temp = hexToRGB565(theme.tempHex);
  theme.calTime = hexToRGB565(theme.calTimeHex);
}

#define C_TIME   theme.hour          // fallback for legacy code
#define C_TEMP   theme.temp
#define C_DATE   theme.date
#define C_MSG    dma->color565(255, 210, 150)   // warm peach
#define C_ACCENT dma->color565(255,  80, 120)    // neutral highlight (seconds head, sparkles)
