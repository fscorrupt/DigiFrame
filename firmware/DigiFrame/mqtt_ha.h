/* DigiFrame — Home Assistant integration over MQTT (optional) */
#pragma once
#include <PubSubClient.h>

/**********************  12e. HOME ASSISTANT (MQTT)  ******************/
/* When enabled with a broker host set, the clock connects to MQTT, announces
 * itself to Home Assistant via MQTT discovery, and exposes: brightness
 * (number), a message text box, celebrate/stop buttons, and temperature/mode
 * sensors. Runs on core 0 (mqttTask); every command is marshalled to core 1
 * through postAction() -> control.h, exactly like the Web Portal.
 * Off by default (MQTT_ENABLE=false), so non-HA users are unaffected. */

WiFiClient   mqttNet;
PubSubClient mqttClient(mqttNet);
String       mqttBase;                 // "digiframe/<id>"
String       mqttIdStr;                // "<id>" (from the MAC)

String mqttMakeId() {
  uint8_t mac[6] = {0};
  WiFi.macAddress(mac);
  char b[20];
  snprintf(b, sizeof(b), "digiframe_%02x%02x", mac[4], mac[5]);
  return String(b);
}

static const char *mqttModeName(Mode m) {
  switch (m) {
    case MODE_CLOCK:     return "clock";
    case MODE_MSG:       return "message";
    case MODE_GIF:       return "gif";
    case MODE_CELEBRATE: return "celebrate";
    case MODE_TEST:      return "test";
    case MODE_SETUP:     return "setup";
    case MODE_WIDGET:    return "widget";
    case MODE_IMAGE:     return "image";
  }
  return "unknown";
}

/* shared HA "device" block + availability topic, added to each discovery doc */
static void mqttPubDisco(const char *comp, const char *obj, JsonDocument &cfg) {
  cfg["avty_t"] = mqttBase + "/status";
  JsonObject dev = cfg["dev"].to<JsonObject>();
  dev["ids"].to<JsonArray>().add(mqttIdStr);
  dev["name"] = "DigiFrame";
  dev["mdl"]  = "ESP32-S3 HUB75 Smart Clock";
  dev["mf"]   = "DigiFrame";
  dev["sw"]   = FW_VERSION;
  if (WiFi.status() == WL_CONNECTED) {
    dev["cu"] = "http://" + WiFi.localIP().toString() + "/";
  }
  String topic = "homeassistant/" + String(comp) + "/" + mqttIdStr + "/" + obj + "/config";
  String out;
  serializeJson(cfg, out);
  mqttClient.publish(topic.c_str(), out.c_str(), true);   // retained
}

void mqttPublishDiscovery() {
  { JsonDocument d; d["name"] = "Display"; d["uniq_id"] = mqttIdStr + "_display";
    d["cmd_t"] = mqttBase + "/power/set"; d["stat_t"] = mqttBase + "/power";
    d["pl_on"] = "ON"; d["pl_off"] = "OFF";
    d["bri_cmd_t"] = mqttBase + "/brightness/set"; d["bri_stat_t"] = mqttBase + "/brightness";
    d["bri_scl"] = 255; d["on_cmd_type"] = "first"; d["icon"] = "mdi:led-strip-variant";
    mqttPubDisco("light", "display", d); }
  { JsonDocument d; d["name"] = "Brightness"; d["uniq_id"] = mqttIdStr + "_bright";
    d["cmd_t"] = mqttBase + "/brightness/set"; d["stat_t"] = mqttBase + "/brightness";
    d["min"] = 1; d["max"] = 255; mqttPubDisco("number", "brightness", d); }
  { JsonDocument d; d["name"] = "Night Mode"; d["uniq_id"] = mqttIdStr + "_nightmode";
    d["cmd_t"] = mqttBase + "/nightmode/set"; d["stat_t"] = mqttBase + "/nightmode";
    JsonArray opts = d["options"].to<JsonArray>(); opts.add("Auto"); opts.add("On"); opts.add("Off");
    mqttPubDisco("select", "nightmode", d); }
  { JsonDocument d; d["name"] = "Message"; d["uniq_id"] = mqttIdStr + "_msg";
    d["cmd_t"] = mqttBase + "/message/set"; d["stat_t"] = mqttBase + "/message";
    mqttPubDisco("text", "message", d); }
  { JsonDocument d; d["name"] = "Play GIF"; d["uniq_id"] = mqttIdStr + "_playgif";
    d["cmd_t"] = mqttBase + "/playgif/set"; d["stat_t"] = mqttBase + "/playgif";
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add("Off");
    File root = LittleFS.open("/");
    File f = root.openNextFile();
    while (f) {
      String nm = f.name();
      if (nm.startsWith("/")) nm = nm.substring(1);
      if (nm.endsWith(".gif")) opts.add(nm);
      f = root.openNextFile();
    }
    mqttPubDisco("select", "playgif", d); }
  { JsonDocument d; d["name"] = "Theme Preset"; d["uniq_id"] = mqttIdStr + "_theme";
    d["cmd_t"] = mqttBase + "/theme/set"; d["stat_t"] = mqttBase + "/theme";
    d["icon"] = "mdi:palette";
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add("Custom"); opts.add("Pastel"); opts.add("Cyberpunk"); opts.add("Warm");
    opts.add("Ocean"); opts.add("Forest"); opts.add("Alarm"); opts.add("Christmas");
    mqttPubDisco("select", "theme", d); }
  { JsonDocument d; d["name"] = "Scene Event"; d["uniq_id"] = mqttIdStr + "_scene";
    d["cmd_t"] = mqttBase + "/scene/set"; d["icon"] = "mdi:movie-open-star";
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add("Random"); opts.add("Fox"); opts.add("Cat"); opts.add("Bunny");
    opts.add("Penguin"); opts.add("Frog"); opts.add("Ghost"); opts.add("Duck");
    opts.add("Robot"); opts.add("Buddy"); opts.add("Chase"); opts.add("Duo");
    opts.add("Bike"); opts.add("F1"); opts.add("Rocket"); opts.add("Hero");
    opts.add("DragonBall"); opts.add("Shenlong"); opts.add("Wizard");
    opts.add("Snitch");
    mqttPubDisco("select", "scene", d); }
  { JsonDocument d; d["name"] = "Random Cameos"; d["uniq_id"] = mqttIdStr + "_cameos";
    d["cmd_t"] = mqttBase + "/cameos/set"; d["stat_t"] = mqttBase + "/cameos";
    d["pl_on"] = "ON"; d["pl_off"] = "OFF"; d["icon"] = "mdi:animation-play";
    mqttPubDisco("switch", "cameos", d); }
  { JsonDocument d; d["name"] = "Countdown"; d["uniq_id"] = mqttIdStr + "_countdown";
    d["cmd_t"] = mqttBase + "/countdown/set"; d["stat_t"] = mqttBase + "/countdown";
    d["icon"] = "mdi:calendar-clock";
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add("Auto"); opts.add("Christmas"); opts.add("New Year"); opts.add("Custom"); opts.add("Off");
    mqttPubDisco("select", "countdown", d); }
  { JsonDocument d; d["name"] = "Celebrate"; d["uniq_id"] = mqttIdStr + "_celebrate";
    d["cmd_t"] = mqttBase + "/celebrate/set"; mqttPubDisco("button", "celebrate", d); }
  { JsonDocument d; d["name"] = "Back to clock"; d["uniq_id"] = mqttIdStr + "_stop";
    d["cmd_t"] = mqttBase + "/stop/set"; mqttPubDisco("button", "stop", d); }
  { JsonDocument d; d["name"] = "Reboot"; d["uniq_id"] = mqttIdStr + "_reboot";
    d["cmd_t"] = mqttBase + "/reboot/set"; d["dev_cla"] = "restart"; d["ent_cat"] = "config";
    mqttPubDisco("button", "reboot", d); }
  { JsonDocument d; d["name"] = "Temperature"; d["uniq_id"] = mqttIdStr + "_temp";
    d["stat_t"] = mqttBase + "/temperature"; d["unit_of_meas"] = "°C";
    d["dev_cla"] = "temperature"; mqttPubDisco("sensor", "temperature", d); }
  { JsonDocument d; d["name"] = "Mode"; d["uniq_id"] = mqttIdStr + "_mode";
    d["stat_t"] = mqttBase + "/mode"; mqttPubDisco("sensor", "mode", d); }
  { JsonDocument d; d["name"] = "Night Mode Active"; d["uniq_id"] = mqttIdStr + "_night_active";
    d["stat_t"] = mqttBase + "/night_active"; d["pl_on"] = "ON"; d["pl_off"] = "OFF";
    d["icon"] = "mdi:weather-night"; mqttPubDisco("binary_sensor", "night_active", d); }
  { JsonDocument d; d["name"] = "WiFi Signal"; d["uniq_id"] = mqttIdStr + "_rssi";
    d["stat_t"] = mqttBase + "/rssi"; d["unit_of_meas"] = "dBm";
    d["dev_cla"] = "signal_strength"; d["ent_cat"] = "diagnostic";
    mqttPubDisco("sensor", "rssi", d); }
  { JsonDocument d; d["name"] = "Free Heap"; d["uniq_id"] = mqttIdStr + "_heap";
    d["stat_t"] = mqttBase + "/heap"; d["unit_of_meas"] = "kB";
    d["ent_cat"] = "diagnostic"; d["icon"] = "mdi:memory";
    mqttPubDisco("sensor", "heap", d); }
  { JsonDocument d; d["name"] = "Uptime"; d["uniq_id"] = mqttIdStr + "_uptime";
    d["stat_t"] = mqttBase + "/uptime"; d["unit_of_meas"] = "s";
    d["dev_cla"] = "duration"; d["ent_cat"] = "diagnostic";
    mqttPubDisco("sensor", "uptime", d); }
  { JsonDocument d; d["name"] = "Reset Reason"; d["uniq_id"] = mqttIdStr + "_reset_reason";
    d["stat_t"] = mqttBase + "/reset_reason"; d["ent_cat"] = "diagnostic";
    d["icon"] = "mdi:restart-alert";
    mqttPubDisco("sensor", "reset_reason", d); }
  logLine("MQTT: HA discovery published");
}

void mqttPublishState(bool force) {
  static uint32_t last = 0;
  if (!force && millis() - last < 10000) return;
  last = millis();
  mqttClient.publish((mqttBase + "/power").c_str(), displayPower ? "ON" : "OFF", true);
  mqttClient.publish((mqttBase + "/brightness").c_str(), String(userBrightness).c_str(), true);
  const char* nm[] = {"Auto", "On", "Off"};
  mqttClient.publish((mqttBase + "/nightmode").c_str(), nm[constrain(cfgNightOverride, 0, 2)], true);
  mqttClient.publish((mqttBase + "/mode").c_str(), mqttModeName(mode), true);
  mqttClient.publish((mqttBase + "/message").c_str(), scrollText.c_str(), true);
  String gifState = "Off";
  if (mode == MODE_GIF && currentGifPath.length() > 0) {
    gifState = currentGifPath.startsWith("/") ? currentGifPath.substring(1) : currentGifPath;
  }
  mqttClient.publish((mqttBase + "/playgif").c_str(), gifState.c_str(), true);
  mqttClient.publish((mqttBase + "/theme").c_str(), currentThemePreset.c_str(), true);
  mqttClient.publish((mqttBase + "/cameos").c_str(), charEveryMs > 0 ? "ON" : "OFF", true);
  const char* cdState = "Auto";
  if      (cfgCdMode == "off")     cdState = "Off";
  else if (cfgCdMode == "xmas")    cdState = "Christmas";
  else if (cfgCdMode == "newyear") cdState = "New Year";
  else if (cfgCdMode == "custom")  cdState = "Custom";
  mqttClient.publish((mqttBase + "/countdown").c_str(), cdState, true);
  mqttClient.publish((mqttBase + "/night_active").c_str(), isNightMode ? "ON" : "OFF", true);
  mqttClient.publish((mqttBase + "/rssi").c_str(), String(WiFi.RSSI()).c_str(), true);
  mqttClient.publish((mqttBase + "/heap").c_str(), String(ESP.getFreeHeap() / 1024).c_str(), true);
  mqttClient.publish((mqttBase + "/uptime").c_str(), String(millis() / 1000UL).c_str(), true);
  mqttClient.publish((mqttBase + "/reset_reason").c_str(), bootResetReason.c_str(), true);
  float outT = getDisplayOutdoorTemp();
  if (!isnan(outT))
    mqttClient.publish((mqttBase + "/temperature").c_str(), String(outT, 1).c_str(), true);
}

/* MQTT command -> core-1 action via the shared queue (never touch LittleFS/DMA here) */
void mqttCallback(char *topic, byte *payload, unsigned int len) {
  String t = topic;
  String v; v.reserve(len);
  for (unsigned int i = 0; i < len; i++) v += (char)payload[i];
  if      (t.endsWith("/brightness/set"))      postAction(CMD_BRIGHTNESS, "", "", (uint8_t)constrain(v.toInt(), 1, 255));
  else if (t.endsWith("/brightness_temp/set")) postAction(CMD_BRIGHTNESS_TEMP, "", "", (uint8_t)constrain(v.toInt(), 1, 255));
  else if (t.endsWith("/power/set")) {
    bool on = v.equalsIgnoreCase("ON") || v == "1" || v.equalsIgnoreCase("true");
    postAction(CMD_POWER, "", "", on ? 1 : 0);
  }
  else if (t.endsWith("/message/set"))         postAction(CMD_MSG, v);
  else if (t.endsWith("/playgif/set")) {
    if (v == "None" || v == "Off" || v == "") postAction(CMD_STOP);
    else postAction(CMD_PLAY_GIF, v);
  }
  else if (t.endsWith("/celebrate/set"))       postAction(CMD_CELEBRATE);
  else if (t.endsWith("/stop/set"))            postAction(CMD_STOP);
  else if (t.endsWith("/nightmode/set")) {
    uint8_t no = 0;
    if (v == "Auto") no = 0;
    else if (v == "On") no = 1;
    else if (v == "Off") no = 2;
    postAction(CMD_NIGHTMODE, "", "", no);
    mqttClient.publish((mqttBase + "/nightmode").c_str(), v.c_str(), true);
  }
  else if (t.endsWith("/notify"))              postAction(CMD_NOTIFY_JSON, v);
  else if (t.endsWith("/widget"))              postAction(CMD_WIDGET_JSON, v);
  else if (t.endsWith("/indicator/1"))         postAction(CMD_INDICATOR_JSON, v, "", 0);
  else if (t.endsWith("/indicator/2"))         postAction(CMD_INDICATOR_JSON, v, "", 1);
  else if (t.endsWith("/indicator/3"))         postAction(CMD_INDICATOR_JSON, v, "", 2);
  else if (t.endsWith("/indicator/4"))         postAction(CMD_INDICATOR_JSON, v, "", 3);
  else if (t.endsWith("/indicator"))           postAction(CMD_INDICATOR_JSON, v, "", -1);
  else if (t.endsWith("/sensors"))             postAction(CMD_SENSORS_JSON, v);
  else if (t.endsWith("/page"))                postAction(CMD_PAGE_JSON, v);
  else if (t.endsWith("/timer"))               postAction(CMD_TIMER_JSON, v);
  else if (t.endsWith("/theme/set"))           postAction(CMD_THEME, v);
  else if (t.endsWith("/cameos/set")) {
    bool on = v.equalsIgnoreCase("ON") || v == "1" || v.equalsIgnoreCase("true");
    postAction(CMD_CAMEOS, "", "", on ? 1 : 0);
  }
  else if (t.endsWith("/scene/set"))           postAction(CMD_SCENE_EVENT, v);
  else if (t.endsWith("/countdown/set"))       postAction(CMD_COUNTDOWN_MODE, v);
  else if (t.endsWith("/reboot/set"))          postAction(CMD_REBOOT);
  logLine("MQTT cmd: " + t + " = " + (v.length() > 60 ? v.substring(0, 60) + "..." : v));
}

bool mqttReconnect() {
  mqttNet.setTimeout(2000);
  mqttIdStr = mqttMakeId();
  mqttBase  = "digiframe/" + mqttIdStr;
  mqttClient.setServer(mqttHost.c_str(), mqttPort > 0 ? mqttPort : 1883);
  mqttClient.setBufferSize(2048);                 // HA discovery + rich JSON payloads
  mqttClient.setCallback(mqttCallback);
  String will = mqttBase + "/status";             // last-will marks us offline
  bool ok = mqttUser.length()
    ? mqttClient.connect(mqttIdStr.c_str(), mqttUser.c_str(), mqttPass.c_str(), will.c_str(), 0, true, "offline")
    : mqttClient.connect(mqttIdStr.c_str(), nullptr, nullptr, will.c_str(), 0, true, "offline");
  if (!ok) { logLine("MQTT connect failed rc=" + String(mqttClient.state())); return false; }
  logLine("MQTT connected to " + mqttHost);
  mqttClient.publish(will.c_str(), "online", true);
  mqttClient.subscribe((mqttBase + "/power/set").c_str());
  mqttClient.subscribe((mqttBase + "/brightness/set").c_str());
  mqttClient.subscribe((mqttBase + "/brightness_temp/set").c_str());
  mqttClient.subscribe((mqttBase + "/nightmode/set").c_str());
  mqttClient.subscribe((mqttBase + "/message/set").c_str());
  mqttClient.subscribe((mqttBase + "/playgif/set").c_str());
  mqttClient.subscribe((mqttBase + "/celebrate/set").c_str());
  mqttClient.subscribe((mqttBase + "/stop/set").c_str());
  mqttClient.subscribe((mqttBase + "/notify").c_str());
  mqttClient.subscribe((mqttBase + "/widget").c_str());
  mqttClient.subscribe((mqttBase + "/indicator").c_str());
  mqttClient.subscribe((mqttBase + "/indicator/+").c_str());
  mqttClient.subscribe((mqttBase + "/sensors").c_str());
  mqttClient.subscribe((mqttBase + "/page").c_str());
  mqttClient.subscribe((mqttBase + "/timer").c_str());
  mqttClient.subscribe((mqttBase + "/theme/set").c_str());
  mqttClient.subscribe((mqttBase + "/cameos/set").c_str());
  mqttClient.subscribe((mqttBase + "/scene/set").c_str());
  mqttClient.subscribe((mqttBase + "/countdown/set").c_str());
  mqttClient.subscribe((mqttBase + "/reboot/set").c_str());
  mqttPublishDiscovery();
  mqttPublishState(true);
  return true;
}

void mqttTask(void *pv) {
  vTaskDelay(pdMS_TO_TICKS(4000));       // let setup() + first WiFi settle
  uint32_t lastTry = 0;
  for (;;) {
    if (mqttConfigDirty) {               // config changed on the dashboard
      mqttConfigDirty = false;
      if (mqttClient.connected()) mqttClient.disconnect();
    }
    if (mqttEnable && mqttHost.length() && WiFi.status() == WL_CONNECTED) {
      if (!mqttClient.connected()) {
        if (millis() - lastTry > 30000) {  // 30s backoff prevents TCP timeout DOS
          mqttReconnect(); 
          lastTry = millis();            // record time AFTER blocking connect
        }
      } else {
        if (mqttDiscoveryDirty) {
          mqttDiscoveryDirty = false;
          mqttPublishDiscovery();
        }
        mqttClient.loop();
        bool force = mqttStateDirty;
        if (force) mqttStateDirty = false;
        mqttPublishState(force);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}
