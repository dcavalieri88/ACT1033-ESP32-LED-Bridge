#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <NimBLEDevice.h>
#include <Update.h>
#include <time.h>
#include <ctype.h>
#include <string.h>
#include <vector>
#include <string>
#include <esp_wifi.h>
#include <map>
#include "wifi_logic.h"
#include "ble_logic.h"
#include "automation_logic.h"
#include "png_logic.h"
#include "train_logic.h"
#include "auth_logic.h"
#include "orientation_logic.h"
#include <SHA2Builder.h>
#include <esp_random.h>
#include <esp_system.h>
#ifdef MATTER_EXPERIMENTAL
#include <Matter.h>
#endif

// PannelloLED Bridge v0.3.5
// Freenove ESP32-S3-WROOM-1 N16R8 -> Wi-Fi/NTP/web + BLE iPixel + Govee H5075.
// Rendering: framebuffer RGB 64x16 -> PNG RGBA compresso DEFLATE
// (stesso formato di Android ARGB_8888) -> comando immagine tipo 2.

#ifdef MATTER_EXPERIMENTAL
static const char *FW_VERSION = "0.3.5-matter";
#else
static const char *FW_VERSION = "0.3.5";
#endif
static const int PW = 64;
static const int PH = 16;
static const char *TZ_ROME = "CET-1CEST,M3.5.0,M10.5.0/3";
static const char *WEATHER_URL =
    "https://api.open-meteo.com/v1/forecast?latitude=45.317&longitude=8.858"
    "&current=temperature_2m,weather_code,is_day"
    "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
    "&timezone=Europe%2FRome&forecast_days=1";
static const char *RFI_URL =
    "https://iechub.rfi.it/ArriviPartenze/ArrivalsDepartures/Monitor?placeId=3053&arrivals=False";

Preferences prefs;
WebServer server(80);
DNSServer dnsServer;
bool setupMode = false;
bool wifiConnected = false;
String wifiSsid;
struct KnownNetwork { String ssid; String password; };
static const int MAX_KNOWN_NETWORKS = 5;
KnownNetwork knownNetworks[MAX_KNOWN_NETWORKS];
int knownNetworkCount = 0;
WifiScanStateLogic wifiScanState;
std::vector<WifiScanItem> wifiScanCache;
uint32_t wifiScanCacheMs = 0;
String wifiScanError;
bool wifiScanBlePaused = false;
uint32_t bootMs = 0;
static bool authBootCounterPending=false;
static void intentionalRestart(){prefs.begin("bridge",false);prefs.putBool("authIntentional",true);prefs.putUChar("authBootCount",0);prefs.end();ESP.restart();}
uint32_t lastWifiCheckMs = 0;

struct WeatherData {
  bool valid = false;
  float temp = 0, tempMin = 0, tempMax = 0;
  int code = -1;
  bool isDay = true;
  int precip = -1;
  uint32_t fetchedMs = 0;
  String error;
} weather;

struct HomeData {
  bool valid = false;
  float temp = 0, humidity = 0;
  int battery = -1;
  int rssi = 0;
  String name;
  uint32_t seenMs = 0;
} homeData;

struct TrainData {
  String number, destination, time, platform;
  int direction = -1;  // 0 Rogoredo, 1 Mortara/Alessandria
  int minutes = 0;
  int delay = 0;
  bool delayKnown = false;
  bool cancelled = false;
};
TrainData trains[4];  // 2 per direzione, alternati
int trainCount = 0;
uint32_t trainsFetchedMs = 0;
String trainsError;
uint32_t lastWeatherAttemptMs = 0;
uint32_t lastTrainsAttemptMs = 0;

// ---------- util ----------
static String htmlEscape(const String &s) {
  return String(htmlEscapeWifi(std::string(s.c_str(), s.length())).c_str());
}
static uint32_t crc32Calc(const uint8_t *data, size_t len, uint32_t crc = 0xFFFFFFFFu) {
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(crc & 1));
  }
  return crc;
}
static uint32_t crc32Final(const uint8_t *data, size_t len) {
  return crc32Calc(data, len) ^ 0xFFFFFFFFu;
}
static bool __attribute__((unused)) timeValid() { return time(nullptr) > 1700000000; }
static bool localTm(struct tm &out) {
  time_t now = time(nullptr);
  if (now <= 1700000000) return false;
  localtime_r(&now, &out);
  return true;
}
static String fmt1(float v) {
  char buf[24];
  snprintf(buf, sizeof(buf), "%.1f", v);
  String s(buf); s.replace('.', ',');
  return s;
}
static String ageText(uint32_t ms) {
  if (!ms) return "mai";
  uint32_t sec = (millis() - ms) / 1000;
  if (sec < 60) return String(sec) + " s fa";
  if (sec < 3600) return String(sec / 60) + " min fa";
  return String(sec / 3600) + " h fa";
}

// ---------- automazioni: temporizzatori pannello + fasce treni ----------
static const int MAX_SCHEDULE_RULES = 4;
static ScheduleRule panelRules[MAX_SCHEDULE_RULES];
static ScheduleRule trainRules[MAX_SCHEDULE_RULES];
static bool panelTimerEnabled = false;
static bool panelOverrideActive = false;
static bool panelOverrideBaseScheduled = false;
static bool panelScheduledOn = false;
static bool automationTimeKnown = false;
static uint32_t lastAutomationTickMs = 0;
static ScreenToggles screenToggles;

static ScheduleRule defaultPanelRule() {
  ScheduleRule r; r.enabled = true; r.daysMask = 0x7F;
  r.startMin = 7*60; r.endMin = 23*60; return r;
}
static ScheduleRule defaultTrainRule() {
  ScheduleRule r; r.enabled = true; r.daysMask = 0x1F;  // lun-ven
  r.startMin = 5*60+45; r.endMin = 8*60+45; r.holidayMode = HOLIDAY_EXCLUDE;
  return r;
}
static int32_t packRule(const ScheduleRule &r) {
  return (r.enabled ? 1 : 0) | ((int32_t)r.daysMask << 1) |
         ((int32_t)r.startMin << 8) | ((int32_t)r.endMin << 19) |
         ((int32_t)(r.holidayMode & 3) << 30);
}
static ScheduleRule unpackRule(int32_t v, const ScheduleRule &fallback) {
  if (v < 0) return fallback;
  ScheduleRule r;
  r.enabled = v & 1;
  r.daysMask = (v >> 1) & 0x7F;
  r.startMin = (v >> 8) & 0x7FF;
  r.endMin = (v >> 19) & 0x7FF;
  r.holidayMode = (v >> 30) & 3; if (r.holidayMode > 2) r.holidayMode = HOLIDAY_ALWAYS;
  if (r.startMin > 1439 || r.endMin > 1439) return fallback;
  return r;
}
static void loadAutomations() {
  for (int i = 0; i < MAX_SCHEDULE_RULES; i++) {
    panelRules[i] = i == 0 ? defaultPanelRule() : ScheduleRule();
    trainRules[i] = i == 0 ? defaultTrainRule() : ScheduleRule();
    if (i > 0) { panelRules[i].daysMask = 0x7F; panelRules[i].startMin = 7*60; panelRules[i].endMin = 23*60;
                 trainRules[i].daysMask = 0x1F; trainRules[i].startMin = 5*60+45; trainRules[i].endMin = 8*60+45; trainRules[i].holidayMode = HOLIDAY_EXCLUDE; }
  }
  prefs.begin("bridge", true);
  panelTimerEnabled = prefs.getBool("ptimerOn", false);
  screenToggles = unpackScreenToggles(prefs.getInt("scrMask", -1));
  for (int i = 0; i < MAX_SCHEDULE_RULES; i++) {
    panelRules[i] = unpackRule(prefs.getInt(("prule" + String(i)).c_str(), -1), panelRules[i]);
    trainRules[i] = unpackRule(prefs.getInt(("trule" + String(i)).c_str(), -1), trainRules[i]);
  }
  prefs.end();
}
static void saveAutomations() {
  prefs.begin("bridge", false);
  prefs.putBool("ptimerOn", panelTimerEnabled);
  prefs.putInt("scrMask", packScreenToggles(screenToggles));
  for (int i = 0; i < MAX_SCHEDULE_RULES; i++) {
    prefs.putInt(("prule" + String(i)).c_str(), packRule(panelRules[i]));
    prefs.putInt(("trule" + String(i)).c_str(), packRule(trainRules[i]));
  }
  prefs.end();
}
static bool nowCivil(CivilDate &date, int &minute, struct tm &t) {
  if (!localTm(t)) return false;
  date = CivilDate{t.tm_year + 1900, t.tm_mon + 1, t.tm_mday};
  minute = t.tm_hour * 60 + t.tm_min;
  return true;
}
static bool trainsDisplayActive() {
  CivilDate d; int m; struct tm t;
  if (!nowCivil(d, m, t)) return false;
  return anyRuleActiveAt(trainRules, MAX_SCHEDULE_RULES, d, m);
}
static String transitionText(const ScheduleRule *rules, bool &known, bool &target) {
  CivilDate d; int m; struct tm t;
  known = nowCivil(d, m, t);
  target = false;
  if (!known) return "ora non sincronizzata";
  int mins = minutesToNextTransition(rules, MAX_SCHEDULE_RULES, d, m, target);
  if (mins < 0) return "nessuna transizione programmata";
  struct tm when = t;
  when.tm_min += mins; when.tm_sec = 0;
  mktime(&when);
  char buf[64];
  static const char *days[] = {"lun","mar","mer","gio","ven","sab","dom"};
  int wd = (when.tm_wday + 6) % 7;
  snprintf(buf, sizeof(buf), "%s %02d/%02d %02d:%02d", days[wd],
           when.tm_mday, when.tm_mon + 1, when.tm_hour, when.tm_min);
  return String(buf);
}

// ---------- reti Wi-Fi note (max 5, password mai esposte) ----------
static void saveKnownNetworks() {
  prefs.begin("bridge", false);
  prefs.putInt("netCount", knownNetworkCount);
  for (int i = 0; i < MAX_KNOWN_NETWORKS; i++) {
    String ks = "net" + String(i) + "ssid";
    String kp = "net" + String(i) + "pass";
    if (i < knownNetworkCount) {
      prefs.putString(ks.c_str(), knownNetworks[i].ssid);
      prefs.putString(kp.c_str(), knownNetworks[i].password);
    } else {
      prefs.remove(ks.c_str());
      prefs.remove(kp.c_str());
    }
  }
  // Compatibilità downgrade: la prima rete resta anche nelle chiavi 0.1.0.
  if (knownNetworkCount > 0) {
    prefs.putString("ssid", knownNetworks[0].ssid);
    prefs.putString("pass", knownNetworks[0].password);
  } else {
    prefs.remove("ssid");
    prefs.remove("pass");
  }
  prefs.end();
}
static void loadKnownNetworks() {
  knownNetworkCount = 0;
  prefs.begin("bridge", true);
  int count = prefs.getInt("netCount", 0);
  for (int i = 0; i < count && knownNetworkCount < MAX_KNOWN_NETWORKS; i++) {
    String ssid = prefs.getString(("net" + String(i) + "ssid").c_str(), "");
    String pass = prefs.getString(("net" + String(i) + "pass").c_str(), "");
    if (ssid.length() && ssid.length() <= 32 && pass.length() <= 63) {
      knownNetworks[knownNetworkCount++] = {ssid, pass};
    }
  }
  String legacySsid = prefs.getString("ssid", "");
  String legacyPass = prefs.getString("pass", "");
  prefs.end();
  if (knownNetworkCount == 0 && legacySsid.length() && legacySsid.length() <= 32 &&
      legacyPass.length() <= 63) {
    knownNetworks[0] = {legacySsid, legacyPass};
    knownNetworkCount = 1;
    saveKnownNetworks();  // migrazione 0.1.0 -> elenco reti
    Serial.println("[WIFI] rete esistente migrata nell'elenco reti note");
  }
}
static bool addOrUpdateKnownNetwork(const String &ssid, const String &password) {
  if (!ssid.length() || ssid.length() > 32 || password.length() > 63) return false;
  std::vector<KnownNetworkLogic> nets;
  for (int i = 0; i < knownNetworkCount; i++)
    nets.push_back({std::string(knownNetworks[i].ssid.c_str(), knownNetworks[i].ssid.length()),
                    std::string(knownNetworks[i].password.c_str(), knownNetworks[i].password.length())});
  addOrUpdateKnownLogic(nets, std::string(ssid.c_str(), ssid.length()),
                        std::string(password.c_str(), password.length()), MAX_KNOWN_NETWORKS);
  knownNetworkCount = min<int>(nets.size(), MAX_KNOWN_NETWORKS);
  for (int i = 0; i < knownNetworkCount; i++)
    knownNetworks[i] = {String(nets[i].ssid.c_str()), String(nets[i].password.c_str())};
  saveKnownNetworks();
  return true;
}
static void deleteKnownNetwork(int index) {
  if (index < 0 || index >= knownNetworkCount) return;
  for (int i = index; i + 1 < knownNetworkCount; i++) knownNetworks[i] = knownNetworks[i + 1];
  knownNetworkCount--;
  saveKnownNetworks();
}
static std::vector<WifiScanItem> currentScanResults() {
  std::vector<WifiScanItem> raw;
  int n = WiFi.scanComplete();
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    raw.push_back({std::string(ssid.c_str(), ssid.length()), WiFi.RSSI(i),
                   WiFi.channel(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN});
  }
  return dedupeSortWifi(raw);
}

static void pauseBleScanForWifi();
static void resumeBleScanAfterWifi();
static bool wifiScanIsRunning() {
  return wifiScanState.phase == WIFI_SCAN_RUNNING_PHASE;
}
static void stopWifiScanHardware() {
  // scanDelete() Arduino pulisce solo bit/risultati: senza stop ESP-IDF una
  // scansione incastrata resta attiva e il riavvio fallisce con WIFI_STATE.
  esp_wifi_scan_stop();
  WiFi.scanDelete();
}
static bool startWifiScanAttempt() {
  stopWifiScanHardware();
  pauseBleScanForWifi();
  // AP+STA condivide la radio col captive portal e col BLE: dwell attivo
  // 60-160 ms/canale invece di 100-300, abbastanza per beacon/probe response
  // e con assenze dal canale AP molto piu' brevi.
  WiFi.setScanActiveMinTime(60);
  WiFi.setScanTimeout(WIFI_SCAN_TIMEOUT_MS + 3000);
  int started = WiFi.scanNetworks(true, false, false, 160);
  wifiScanState.phase = WIFI_SCAN_RUNNING_PHASE;
  wifiScanState.startedMs = millis();
  Serial.printf("[WIFI] scan avviato tentativo=%d esito=%d\n",
                wifiScanState.retries + 1, started);
  return started == WIFI_SCAN_RUNNING;
}
static void finishWifiScanError(bool timeout) {
  stopWifiScanHardware();
  wifiScanState.phase = timeout ? WIFI_SCAN_TIMEOUT_PHASE : WIFI_SCAN_ERROR_PHASE;
  wifiScanError = timeout ? "timeout" : "failed";
  resumeBleScanAfterWifi();
  Serial.printf("[WIFI] scan %s dopo %d tentativi\n",
                timeout ? "timeout" : "fallito", wifiScanState.retries + 1);
}
static void requestWifiScan(bool forceRefresh) {
  if (wifiScanIsRunning()) return;
  if (!forceRefresh && wifiScanState.phase == WIFI_SCAN_DONE_PHASE &&
      wifiScanCacheFresh(wifiScanCacheMs, millis())) return;
  wifiScanState.retries = 0;
  wifiScanError = "";
  if (!startWifiScanAttempt()) {
    // Avvio rifiutato subito: stesso percorso FAILED, con un retry automatico.
    wifiScanState.retries = 1;
    if (!startWifiScanAttempt()) finishWifiScanError(false);
  }
}
static void pollWifiScan() {
  if (!wifiScanIsRunning()) return;
  int complete = WiFi.scanComplete();
  WifiScanAction action = wifiScanDecision(wifiScanState, complete, millis());
  if (action == WIFI_SCAN_WAIT) return;
  if (action == WIFI_SCAN_COMPLETE) {
    wifiScanCache = currentScanResults();
    wifiScanCacheMs = millis();
    WiFi.scanDelete();
    wifiScanState.phase = WIFI_SCAN_DONE_PHASE;
    wifiScanError = "";
    resumeBleScanAfterWifi();
    Serial.printf("[WIFI] scan completato: %u reti\n",
                  (unsigned)wifiScanCache.size());
    return;
  }
  bool timeout = complete == WIFI_SCAN_RUNNING;
  if (action == WIFI_SCAN_RETRY) {
    wifiScanState.retries++;
    Serial.printf("[WIFI] scan %s: riavvio automatico\n",
                  timeout ? "oltre timeout" : "FAILED");
    if (!startWifiScanAttempt()) finishWifiScanError(timeout);
    return;
  }
  finishWifiScanError(timeout);
}
static const char *wifiScanPhaseName() {
  switch (wifiScanState.phase) {
    case WIFI_SCAN_RUNNING_PHASE: return "scanning";
    case WIFI_SCAN_DONE_PHASE: return "done";
    case WIFI_SCAN_ERROR_PHASE: return "error";
    case WIFI_SCAN_TIMEOUT_PHASE: return "timeout";
    default: return "idle";
  }
}

// ---------- framebuffer / font ----------
struct Color { uint8_t r, g, b; };
static const Color BLACK{0,0,0}, WHITE{255,255,255}, CYAN{0,220,255},
    AMBER{255,176,0}, RED{255,60,60}, GREEN{60,220,110}, YELLOW{255,210,0},
    ORANGE{255,140,0}, BLUE{40,140,255}, LIGHT{200,215,230}, GREY{110,125,150};
uint8_t fb[PH][PW][3];

static void fbClear() { memset(fb, 0, sizeof(fb)); }
static void fbPixel(int x, int y, Color c) {
  if (x < 0 || x >= PW || y < 0 || y >= PH) return;
  fb[y][x][0] = c.r; fb[y][x][1] = c.g; fb[y][x][2] = c.b;
}
static void fbRect(int x, int y, int w, int h, Color c) {
  for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) fbPixel(xx, yy, c);
}

// Font pixel 5x7 dell'app Android (grado = anello, per scrivere C°).
// Tabella compatta: ogni glifo 7 righe, bit piu' significativo = sinistra.
struct Glyph { char c; uint8_t w; uint8_t rows[7]; };
static const Glyph GLYPHS[] = {
 {'A',5,{14,17,17,31,17,17,17}},{'B',5,{30,17,17,30,17,17,30}},
 {'C',5,{15,16,16,16,16,16,15}},{'D',5,{30,17,17,17,17,17,30}},
 {'E',5,{31,16,16,30,16,16,31}},{'F',5,{31,16,16,30,16,16,16}},
 {'G',5,{15,16,16,23,17,17,14}},{'H',5,{17,17,17,31,17,17,17}},
 {'I',5,{31,4,4,4,4,4,31}},{'J',5,{31,1,1,1,1,17,14}},
 {'K',5,{17,18,20,24,20,18,17}},{'L',5,{16,16,16,16,16,16,31}},
 {'M',5,{17,27,21,21,17,17,17}},{'N',5,{17,25,21,19,17,17,17}},
 {'O',5,{14,17,17,17,17,17,14}},{'P',5,{30,17,17,30,16,16,16}},
 {'Q',5,{14,17,17,17,21,18,13}},{'R',5,{30,17,17,30,20,18,17}},
 {'S',5,{15,16,16,14,1,1,30}},{'T',5,{31,4,4,4,4,4,4}},
 {'U',5,{17,17,17,17,17,17,14}},{'V',5,{17,17,17,17,17,10,4}},
 {'W',5,{17,17,17,21,21,27,17}},{'X',5,{17,10,4,4,4,10,17}},
 {'Y',5,{17,10,4,4,4,4,4}},{'Z',5,{31,1,2,4,8,16,31}},
 {'0',5,{14,19,21,25,17,17,14}},{'1',5,{4,12,4,4,4,4,31}},
 {'2',5,{14,17,1,2,4,8,31}},{'3',5,{30,1,1,14,1,1,30}},
 {'4',5,{2,6,10,18,31,2,2}},{'5',5,{31,16,30,1,1,17,14}},
 {'6',5,{14,16,16,30,17,17,14}},{'7',5,{31,1,2,4,4,4,4}},
 {'8',5,{14,17,17,14,17,17,14}},{'9',5,{14,17,17,15,1,1,14}},
 {'%',5,{25,26,1,2,4,11,19}},{'/',5,{1,1,2,4,8,16,16}},
 {'-',3,{0,0,0,7,0,0,0}},{'+',3,{0,2,2,7,2,2,0}},
 {':',3,{0,2,0,0,0,2,0}},{',',3,{0,0,0,0,0,2,4}},
 {'.',3,{0,0,0,0,0,0,2}},{'\'',3,{2,2,4,0,0,0,0}},
 {' ',3,{0,0,0,0,0,0,0}},{'>',5,{16,8,4,2,4,8,16}},
 {'<',5,{2,4,8,16,8,4,2}},{'!',3,{2,2,2,2,2,0,2}},
 {'?',5,{14,17,1,2,4,0,4}},{'(',3,{1,2,2,2,2,2,1}},
 {')',3,{4,2,2,2,2,2,4}},
};
// Carattere speciale interno per il grado.
static const Glyph DEGREE_GLYPH = {'~',3,{7,5,7,0,0,0,0}};

static const Glyph *findGlyph(char c) {
  if (c == '~') return &DEGREE_GLYPH;
  for (auto &g : GLYPHS) if (g.c == c) return &g;
  return nullptr;
}
// Normalizza testo per il pannello: maiuscole, accenti rimossi, ° -> '~'.
static String panelText(const String &in) {
  String out;
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c == 0xC2 && i + 1 < in.length() && (uint8_t)in[i+1] == 0xB0) { out += '~'; i++; continue; }
    if (c == 0xC3 && i + 1 < in.length()) {
      uint8_t d = (uint8_t)in[i+1]; i++;
      if (d >= 0x80 && d <= 0x85) out += 'A';
      else if (d >= 0x88 && d <= 0x8B) out += 'E';
      else if (d >= 0x8C && d <= 0x8F) out += 'I';
      else if (d >= 0x92 && d <= 0x96) out += 'O';
      else if (d >= 0x99 && d <= 0x9C) out += 'U';
      else if (d >= 0xA0 && d <= 0xA5) out += 'A';
      else if (d >= 0xA8 && d <= 0xAB) out += 'E';
      else if (d >= 0xAC && d <= 0xAF) out += 'I';
      else if (d >= 0xB2 && d <= 0xB6) out += 'O';
      else if (d >= 0xB9 && d <= 0xBC) out += 'U';
      else out += ' ';
      continue;
    }
    if (c >= 0x80) continue;
    out += (char)toupper(c);
  }
  return out;
}
static int textWidth(const String &t, int scaleX) {
  int w = 0;
  for (size_t i = 0; i < t.length(); i++) {
    const Glyph *g = findGlyph(t[i]);
    int gw = g ? g->w : 5;
    if (i) w += scaleX;
    w += gw * scaleX;
  }
  return w;
}
static void drawText(const String &t, int x, int y, Color c, int scaleX = 1, int scaleY = 1) {
  int cx = x;
  for (size_t i = 0; i < t.length(); i++) {
    const Glyph *g = findGlyph(t[i]);
    int gw = g ? g->w : 5;
    if (g) {
      for (int gy = 0; gy < 7; gy++) {
        uint8_t bits = g->rows[gy];
        for (int gx = 0; gx < gw; gx++) {
          if (!(bits & (1 << (gw - 1 - gx)))) continue;
          fbRect(cx + gx * scaleX, y + gy * scaleY, scaleX, scaleY, c);
        }
      }
    }
    cx += (gw + 1) * scaleX;
  }
}
static void drawCentered(const String &t, int y, Color c, int scaleX = 1, int scaleY = 1) {
  int w = textWidth(t, scaleX);
  drawText(t, max(0, (PW - w) / 2), y, c, scaleX, scaleY);
}
static void drawBigCentered(const String &t, Color c, int availX = 0, int availW = PW) {
  int sx = textWidth(t, 2) <= availW ? 2 : 1;
  int w = textWidth(t, sx);
  drawText(t, availX + max(0, (availW - w) / 2), 1, c, sx, 2);
}
static Color iconColor(char p) {
  switch (p) {
    case 'Y': return YELLOW; case 'O': return ORANGE; case 'W': return WHITE;
    case 'G': return LIGHT; case 'D': return GREY; case 'B': return BLUE;
    case 'C': return Color{120,220,255}; case 'L': return Color{160,220,255};
    case 'R': return Color{255,70,60};
    default: return BLACK;
  }
}
static void drawIcon(const char *const *rows, int n, int ox = 0) {
  for (int y = 0; y < n && y < PH; y++) {
    const char *row = rows[y];
    for (int x = 0; row[x]; x++) if (row[x] != '.') fbPixel(ox + x, y, iconColor(row[x]));
  }
}

// ---------- icone (stesse pixel-art dell'app Android) ----------
static const char *ICON_SUN[]={".......Y........",".Y.....Y.....Y..","..Y...YYY...Y...","...Y.YYYYY.Y....","....YYYYYYY.....",".Y.YYOOOOOYY.Y..","..YYOOOOOOOYY...","YYYOOOOOOOOOYYY.","YYYOOOOOOOOOYYY.","..YYOOOOOOOYY...",".Y.YYOOOOOYY.Y..","....YYYYYYY.....","...Y.YYYYY.Y....","..Y...YYY...Y...",".Y.....Y.....Y..",".......Y........"};
static const char *ICON_MOON[]={"......WW....Y...","....WWWW........","...WWWW...Y.....","..WWW...........","..WW......Y.....",".WW.............",".WW....Y........",".WW.............",".WW.............",".WW......Y......","..WW............","..WWW.....Y.....","...WWWW.........","....WWWW...Y....","......WW........","................"};
static const char *ICON_PARTLY[]={"................","................","..Y..Y..........",".Y.YYY.Y........","..YYYYY.........",".YOOOOOY........","..OOOOO...GG....","...YYY..GGGGGG..","......GGWWWWWWG.","....GWWWWWWWWWG.","...GWWWWWWWWWWG.","..GWWWWWWWWWWWG.","..GGGGGGGGGGGGG.","................","................","................"};
static const char *ICON_CLOUD[]={"................","................","................","................",".....GGGG.......","...GGWWWWGG.....","..GWWWWWWWWG....",".GWWWWWWWWWWG...","GWWWWWWWWWWWWG..","GWWWWWWWWWWWWG..",".GGGGGGGGGGGGG..","................","................","................","................","................"};
static const char *ICON_FOG[]={".....GGGG.......","...GGWWWWGG.....","..GWWWWWWWWG....",".GWWWWWWWWWWG...","GWWWWWWWWWWWWG..",".GGGGGGGGGGGGG..","................","..CCCCCCCCCC....","................",".CCCCCCCCCCCC...","................","..CCCCCCCCCC....","................",".CCCCCCCCCCCC...","................","................"};
static const char *ICON_DRIZZLE[]={".....GGGG.......","...GGWWWWGG.....","..GWWWWWWWWG....",".GWWWWWWWWWWG...","GWWWWWWWWWWWWG..",".GGGGGGGGGGGGG..","................","...C...C...C....","................","..C...C...C.....","................","...C...C...C....","................","..C...C...C.....","................","................"};
static const char *ICON_RAIN[]={".....GGGG.......","...GGWWWWGG.....","..GWWWWWWWWG....",".GWWWWWWWWWWG...","GWWWWWWWWWWWWG..",".GGGGGGGGGGGGG..","................","..B....B....B...",".B....B....B....",".B....B....B....","B....B....B.....","................","..B....B....B...",".B....B....B....",".B....B....B....","B....B....B....."};
static const char *ICON_SHOWERS[]={".....GGGG.......","...GGWWWWGG.....","..GWWWWWWWWG....",".GWWWWWWWWWWG...","GWWWWWWWWWWWWG..",".GGGGGGGGGGGGG..","................",".BB...BB...BB...",".BB...BB...BB...","BB...BB...BB....","BB...BB...BB....","................",".BB...BB...BB...",".BB...BB...BB...","BB...BB...BB....","BB...BB...BB...."};
static const char *ICON_SNOW[]={".....GGGG.......","...GGWWWWGG.....","..GWWWWWWWWG....",".GWWWWWWWWWWG...","GWWWWWWWWWWWWG..",".GGGGGGGGGGGGG..","................","..W.W..W.W..W...","...W....W....W..","..W.W..W.W..W...","................",".W.W..W.W..W....","..W....W....W...",".W.W..W.W..W....","................","................"};
static const char *ICON_THUNDER[]={".....DDDD.......","...DDGGGGDD.....","..DGGGGGGGGD....",".DGGGGGGGGGGD...","DGGGGGGGGGGGGD..",".DDDDDDDDDDDDD..",".......YY.......","......YY........",".....YY.........","....YYYYYY......",".......YY.......","......YY........",".....YY.........","....YY..........","...YY...........","................"};
static const char *ICON_HAIL[]={".....DDDD.......","...DDGGGGDD.....","..DGGGGGGGGD....",".DGGGGGGGGGGD...","DGGGGGGGGGGGGD..",".DDDDDDDDDDDDD..",".......YY.......","..W...YY...W....",".....YY.........",".W..YYYYYY..W...",".......YY.......","..W...YY...W....",".....YY.........",".W..YY......W...","...YY...........","................"};
static const char *ICON_THERMOMETER[]={"......WW........",".....WRRW.......",".....WRRW.......",".....WRRW.......",".....WRRW.......",".....WRRW.......",".....WRRW.......","....WWRRWW......","....WRRRRW......","...WRRRRRRW.....","...WRRWRRRW.....","...WRRRRRRW.....","...WRRRRRRW.....","....WRRRRW......",".....WWWW.......","................"};
static const char *ICON_HOME[]={".......O........","......OOO.......",".....OOOOO......","....OOOOOOO.....","...OOOOOOOOO....","..OOOOOOOOOOO...",".OOOOOOOOOOOOO..","..W.........W...","..W.........W...","..W.........W...","..W...OOO...W...","..W...OOO...W...","..W...OOO...W...","..W...OOO...W...","..WWWWWWWWWWW...","................"};
static const char *ICON_HOME_DROP[]={"....C...","...CCC..","...CCC..","..CCCCC.","..CCCCC.",".CLCCCCC","CLCCCCCC","CLCCCCCC","CLCCCCCC","CCCCCCCC","CCCCCCCC","CCCCCCCC",".CCCCCC.",".CCCCCC.","..CCCC..","........"};

static const char *const *weatherIcon(int code, bool isDay) {
  switch (code) {
    case 0: return isDay ? ICON_SUN : ICON_MOON;
    case 1: case 2: return isDay ? ICON_PARTLY : ICON_MOON;
    case 3: return ICON_CLOUD;
    case 45: case 48: return ICON_FOG;
    case 51: case 53: case 55: case 56: case 57: return ICON_DRIZZLE;
    case 61: case 63: case 65: case 66: case 67: return ICON_RAIN;
    case 71: case 73: case 75: case 77: case 85: case 86: return ICON_SNOW;
    case 80: case 81: case 82: return ICON_SHOWERS;
    case 95: return ICON_THUNDER;
    case 96: case 99: return ICON_HAIL;
    default: return ICON_CLOUD;
  }
}
static String weatherShort(int code, bool isDay) {
  switch (code) {
    case 0: case 1: return isDay ? "SERENO" : "NOTTE";
    case 2: return "POCO NUV";
    case 3: return "NUVOLOSO";
    case 45: case 48: return "NEBBIA";
    case 51: case 53: case 55: return "PIOVIGGINE";
    case 56: case 57: case 66: case 67: return "GELATA";
    case 61: case 63: case 65: return "PIOGGIA";
    case 71: case 73: case 75: case 77: case 85: case 86: return "NEVE";
    case 80: case 81: case 82: return "ROVESCI";
    case 95: return "TEMPORALE";
    case 96: case 99: return "GRANDINE";
    default: return "METEO";
  }
}
static String weatherLong(int code) {
  switch (code) {
    case 0: return "Sereno"; case 1: return "Quasi sereno"; case 2: return "Poco nuvoloso";
    case 3: return "Nuvoloso"; case 45: case 48: return "Nebbia";
    case 51: case 53: case 55: return "Pioviggine";
    case 56: case 57: return "Pioviggine gelata";
    case 61: case 63: case 65: return "Pioggia";
    case 66: case 67: return "Pioggia gelata";
    case 71: case 73: case 75: case 77: return "Neve";
    case 80: case 81: case 82: return "Rovesci";
    case 85: case 86: return "Rovesci di neve";
    case 95: return "Temporale"; case 96: case 99: return "Temporale con grandine";
    default: return "Meteo";
  }
}

// ---------- schermate ----------
static void screenDate() {
  fbClear();
  struct tm t;
  if (!localTm(t)) { drawCentered("ORA?", 1, AMBER, 2, 2); return; }
  static const char *wd[] = {"DOM","LUN","MAR","MER","GIO","VEN","SAB"};
  char buf[24];
  snprintf(buf, sizeof(buf), "%s %02d/%02d", wd[t.tm_wday], t.tm_mday, t.tm_mon + 1);
  drawBigCentered(buf, WHITE);
}
static void screenTime() {
  fbClear();
  struct tm t;
  if (!localTm(t)) { drawCentered("NTP...", 1, AMBER, 2, 2); return; }
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  drawBigCentered(buf, CYAN);
}
static bool weatherFresh() {
  return weather.valid && millis() - weather.fetchedMs < 3UL * 3600UL * 1000UL;
}
static void screenWeatherTemp() {
  fbClear(); drawIcon(weatherIcon(weather.code, weather.isDay), 16);
  String s = String((int)lroundf(weather.temp)) + "C~";
  drawBigCentered(s, WHITE, 17, PW - 17);
}
static void screenWeatherCond() {
  fbClear();
  drawBigCentered(weatherShort(weather.code, weather.isDay), Color{120,220,255});
}
static void screenWeatherMinMax() {
  fbClear();
  String a = "MIN " + String((int)lroundf(weather.tempMin)) + "C~";
  String b = "MAX " + String((int)lroundf(weather.tempMax)) + "C~";
  drawCentered(a, 0, Color{120,220,255}, 1, 1);
  drawCentered(b, 9, ORANGE, 1, 1);
}
static void screenWeatherRain() {
  fbClear(); drawIcon(ICON_RAIN, 16);  // pioggia = nuvola con gocce
  String s = weather.precip >= 0 ? String(weather.precip) + "%" : "--%";
  drawBigCentered(s, Color{120,220,255}, 18, PW - 18);
}
static bool homeFresh() {
  return homeData.valid && millis() - homeData.seenMs < 10UL * 60UL * 1000UL;
}
static void screenHomeTemp() {
  fbClear(); drawIcon(ICON_THERMOMETER, 16);
  drawBigCentered(fmt1(homeData.temp) + "C~", WHITE, 17, PW - 17);
}
static void screenHomeHumidity() {
  fbClear();
  drawIcon(ICON_HOME, 16, 0);
  drawIcon(ICON_HOME_DROP, 16, 16);  // umidita' casa = casa + goccia affianco
  drawBigCentered(fmt1(homeData.humidity) + "%", Color{120,220,255}, 25, PW - 25);
}
static void screenHomeBattery() {
  fbClear();
  int level = homeData.battery;
  Color fill = level < 0 ? GREY : level <= 20 ? RED : level <= 50 ? YELLOW : GREEN;
  for (int x = 1; x <= 13; x++) { fbPixel(x, 3, WHITE); fbPixel(x, 12, WHITE); }
  for (int y = 3; y <= 12; y++) { fbPixel(1, y, WHITE); fbPixel(13, y, WHITE); }
  for (int y = 6; y <= 9; y++) { fbPixel(14, y, WHITE); fbPixel(15, y, WHITE); }
  if (level > 0) {
    int filled = max(1, (int)lroundf(min(100, level) * 11.0f / 100.0f));
    for (int x = 2; x < 2 + filled && x <= 12; x++)
      for (int y = 4; y <= 11; y++) fbPixel(x, y, fill);
  }
  drawBigCentered(level >= 0 ? String(level) + "%" : "--%", fill, 17, PW - 17);
}
static bool trainsInWindow() { return trainsDisplayActive(); }
static bool trainsFresh() {
  return trainCount > 0 && millis() - trainsFetchedMs < 15UL * 60UL * 1000UL;
}
static void screenTrain(int idx) {
  fbClear();
  if (idx < 0 || idx >= trainCount) return;
  const TrainData &tr = trains[idx];
  String dest = trainShortDest(std::string(tr.destination.c_str())).c_str();
  // Riga 1: destinazione + binario. Riga 2: orario protagonista in
  // bianco + stato. Codice treno solo in pagina Stato.
  String platform = tr.platform.length() ? tr.platform : "-";
  String top = dest + " B" + platform;
  drawText(top, max(0, (PW - textWidth(top, 1)) / 2), 0, AMBER, 1, 1);
  String status; Color sc;
  if (tr.cancelled) { status = "SOPPR"; sc = RED; }
  else if (tr.delay > 0) {
    status = "+" + String(tr.delay) + "MIN";
    if (textWidth(tr.time + " " + status, 1) > PW)
      status = "+" + String(tr.delay) + "M";
    sc = tr.delay <= 5 ? YELLOW : RED;
  } else { status = "OK"; sc = GREEN; }
  int total = textWidth(tr.time, 1) + textWidth(" ", 1) + 1 + textWidth(status, 1);
  int x = max(0, (PW - total) / 2);
  drawText(tr.time, x, 9, WHITE, 1, 1);
  drawText(status, x + textWidth(tr.time, 1) + textWidth(" ", 1) + 1, 9, sc, 1, 1);
}
static bool christmasSeason() {
  struct tm t;
  return localTm(t) && t.tm_mon == 11 && t.tm_mday >= 24 && t.tm_mday <= 26;
}
static Color christmasColor(char p) {
  switch (p) {
    case 'W': return WHITE;
    case 'Y': return Color{255,210,0};
    case 'G': return Color{0,160,60};
    case 'g': return Color{60,220,110};
    case 'R': return Color{255,45,45};
    case 'B': return Color{50,130,255};
    case 'O': return Color{255,170,0};
    case 'P': return Color{220,90,255};
    case 'T': return Color{150,85,35};
    case 'S': return Color{190,225,255};
    default: return BLACK;
  }
}
static const char *CHRISTMAS_TREE_ROWS[] = {
  "..............W.......W.........Y........W...............W......",
  "..W............................YYY..........W...................",
  "....................W.........gGGGg..........................W..",
  "........W...................gGRGGGGGg.............W.............",
  "..........................gGGGGOGGGBGGg.........................",
  ".................W.........PGGGGGGGOGg......................W...",
  "....W...................gGGGGGGGGRGOGGOGg......W................",
  ".....................gGGGBGGGGGRGGGOGGGGGGGg....................",
  "...........W...........gGOGGGGGGGGGGGGGGPg............W.........",
  "....................gGGGGGGGOGGGGGGGBGGGOGGGR...................",
  ".................gGGGGRGGGGGGGPGGGGGGGGGOOGGGGGg................",
  "......W...........gGGGGGGGBGGGGGGGGRGGGGGGGGOBg...........W.....",
  ".............W.gGGGGOGGGGGGGGRGGGGGGGGPGGGGGOGGRGg.W............",
  "..................RRYRR.......TTTTT........BBYBB................",
  "..................RRYRR.......TTTTT........BBYBB................",
  "S.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS.SS"
};
static void screenChristmasTree() {
  fbClear();
  for (int y = 0; y < 16; y++) {
    const char *row = CHRISTMAS_TREE_ROWS[y];
    for (int x = 0; row[x] && x < PW; x++)
      if (row[x] != '.') fbPixel(x, y, christmasColor(row[x]));
  }
}
static int christmasScrollOffset() {
  int w = textWidth("BUON NATALE", 2);
  int span = w + PW + 16;
  return (int)(((millis() / 250) * 2) % span) - PW;
}
static void screenChristmasScroll() {
  fbClear();
  drawText("BUON NATALE", -christmasScrollOffset(), 1, Color{255,45,45}, 2, 2);
}
static String christmasCountdown() {
  struct tm t;
  if (!localTm(t) || t.tm_mon != 11 || t.tm_mday != 24) return "";
  int minutesLeft = (24 * 60) - (t.tm_hour * 60 + t.tm_min);
  int hoursLeft = (minutesLeft + 59) / 60;
  if (hoursLeft <= 1) return "MENO DI 1 ORA";
  return "MANCANO " + String(hoursLeft) + " ORE";
}
static void screenChristmasCountdown() {
  fbClear();
  drawBigCentered(christmasCountdown(), Color{60,220,110});
}
static void screenChristmasFrame() {
  fbClear();
  Color colors[] = {WHITE, Color{255,210,0}, Color{255,45,45}, Color{60,220,110}};
  for (int x = 0; x < PW; x += 2) {
    Color c = colors[(x / 2) % 4];
    fbPixel(x, 0, c); fbPixel(x, PH - 1, c);
  }
  for (int y = 2; y < PH - 2; y += 2) {
    Color c = colors[(y / 2) % 4];
    fbPixel(0, y, c); fbPixel(PW - 1, y, c);
  }
  const int stars[][2] = {{2,2},{PW-3,2},{2,PH-3},{PW-3,PH-3}};
  for (auto &star : stars) {
    fbPixel(star[0], star[1], Color{255,210,0});
    fbPixel(star[0]-1, star[1], WHITE); fbPixel(star[0]+1, star[1], WHITE);
    fbPixel(star[0], star[1]-1, WHITE); fbPixel(star[0], star[1]+1, WHITE);
  }
  drawCentered("BUON NATALE", 5, Color{255,190,0}, 1, 1);
}
static String quickText;
static bool rotationPaused = false;
static bool matterTrainsForce = false;  // solo Matter: mostra treni fuori fascia
static bool panelOn = true;
static int brightnessVal = 60;
static bool panelRotated180 = false;  // presa USB sul lato opposto
static void forceRedraw();
static void screenQuick(int offset) {
  fbClear();
  String t = panelText(quickText);
  if (!t.length()) return;  // niente CIAO! a sorpresa: testo vuoto = nessun invio
  int w = textWidth(t, 2);
  if (w <= PW) drawText(t, (PW - w) / 2, 1, WHITE, 2, 2);
  else drawText(t, -offset, 1, WHITE, 2, 2);
}

// ---------- PNG RGBA compresso (come Android ARGB_8888) ----------
// 0.2.0 mandava PNG RGB zlib stored ~3,2 KB: comandi brevi ok, frame
// immagine mai mostrati. Ora DEFLATE reale, frame di poche centinaia
// di byte come l'app Android verificata sul pannello.
static std::vector<uint8_t> encodePng() {
  // Unica rotazione, all'uscita: tutto il rendering resta logico normale.
  // Nessun comando orientamento nativo iPixel (non verificato su ACT1033):
  // testo rapido e schermate sono framebuffer, quindi ruotano pixel-perfect.
  if (!panelRotated180) return encodePngRgba(&fb[0][0][0], PW, PH);
  static uint8_t rotated[PH][PW][3];
  rotateRgb180(&fb[0][0][0], &rotated[0][0][0], PW, PH);
  return encodePngRgba(&rotated[0][0][0], PW, PH);
}

// ---------- BLE pannello + Govee ----------
static NimBLEClient *panelClient = nullptr;
static NimBLERemoteCharacteristic *panelWrite = nullptr;
static volatile bool panelConnected = false;
static volatile bool panelFound = false;
static NimBLEAddress panelAddress;
static String panelName;
static int panelRssi = 0;
static volatile uint32_t ackSeq = 0;
static volatile int panelType = -1;
static uint32_t lastPanelConnectAttemptMs = 0;
static uint32_t panelConnectedSinceMs = 0;
static String panelError;       // ultimo errore reale, mai sovrascritto da onDisconnect
static String panelPhase = "in attesa del pannello";
static volatile int panelMtu = 0;
static volatile uint32_t panelConnectCount = 0;
static volatile uint32_t panelDisconnectCount = 0;
static volatile uint32_t panelLastDurationMs = 0;
static volatile int panelLastDisconnectReason = 0;
static volatile int panelConsecutiveFailures = 0;
static volatile uint32_t panelNextRetryMs = 0;
static volatile bool panelFirstFramePending = false;
// Diagnostica ultimo frame immagine, separata da panelError (info/ora).
static volatile uint32_t frameOkCount = 0;
static volatile uint32_t frameFailCount = 0;
static volatile int lastFramePngBytes = 0;
static volatile int lastFrameBytes = 0;
static volatile bool lastFrameWriteOk = false;
static volatile bool lastFrameAck = false;
static volatile uint32_t lastFrameMs = 0;
static volatile uint32_t lastFrameAtMs = 0;
static String lastFrameError;
static volatile bool panelFailureCountedForAttempt = false;
static volatile uint32_t panelAttemptStartedMs = 0;
// Discovery GATT completa: conservata anche dopo disconnect per screenshot.
// Solo UUID e proprieta', mai indirizzo completo.
static String panelDiscoverySummary = "non ancora eseguita";
static String panelServiceUuids;
static String panelCharacteristicUuids;
static volatile int panelServiceCount = 0;
static volatile int panelDiscoveryAttempts = 0;
static volatile int panelDiscoveryLastError = 0;
static volatile bool panelDiscoveryOk = false;
static volatile bool panelBonded = false;
static volatile bool panelEncrypted = false;
static volatile bool panelAuthenticated = false;
static volatile int panelSecurityKeySize = 0;
static volatile int panelConnIntervalMs = 0;
static volatile int panelConnTimeoutMs = 0;
// Diagnostica BLE visibile in Stato/API (niente MAC completi).
static volatile uint32_t bleAdvCount = 0;
static volatile uint32_t bleLastAdvMs = 0;
static volatile int bleUniqueRecent = 0;
static volatile uint32_t bleScanStartedMs = 0;
static volatile uint32_t bleScanEndedMs = 0;
static volatile int bleScanEndReason = 0;
static volatile uint32_t bleScanRestarts = 0;
static uint32_t lastBleWatchdogMs = 0;
static volatile uint32_t panelSeenCount = 0;
static volatile uint32_t panelLastSeenMs = 0;
static volatile int panelLastSeenRssi = 0;
static String panelSeenName;
static String panelAddressSuffix;
static volatile uint32_t goveeCandidateCount = 0;
static volatile uint32_t goveeDecodeOkCount = 0;
static volatile uint32_t goveeLastSeenMs = 0;
static volatile int goveeLastRssi = 0;
static String goveeLastName;
static String goveeAddressSuffix;
static String addressSuffix(const NimBLEAddress &addr) {
  String a = addr.toString().c_str();
  a.replace(":", "");
  return a.length() > 4 ? a.substring(a.length() - 4) : a;
}
// Registro dispositivi vicini: array fisso, protetto da mutex perche' la
// callback NimBLE gira su un task diverso da web/API.
static BleDeviceInfo bleDevices[BLE_DEVICE_CAP];
static SemaphoreHandle_t bleDevicesMutex = nullptr;
static void bleRegistryUpsert(uint64_t key, const String &name,
                              const String &suffix, int rssi, uint32_t now,
                              BleDeviceType type, int companyId, bool fa01) {
  if (!bleDevicesMutex) return;
  if (xSemaphoreTake(bleDevicesMutex, pdMS_TO_TICKS(20)) != pdTRUE) return;
  bleUpsertDevice(bleDevices, BLE_DEVICE_CAP, key, name.c_str(), suffix.c_str(),
                  rssi, now, type, companyId, fa01);
  xSemaphoreGive(bleDevicesMutex);
}
static int bleRegistrySnapshot(BleDeviceInfo *out, uint32_t now) {
  if (!bleDevicesMutex) return 0;
  BleDeviceInfo copy[BLE_DEVICE_CAP];
  if (xSemaphoreTake(bleDevicesMutex, pdMS_TO_TICKS(100)) != pdTRUE) return 0;
  blePruneDevices(bleDevices, BLE_DEVICE_CAP, now);
  memcpy(copy, bleDevices, sizeof(copy));
  xSemaphoreGive(bleDevicesMutex);
  return bleSnapshotDevices(copy, BLE_DEVICE_CAP, out, BLE_DEVICE_CAP, now);
}

static bool decodeGovee(const uint8_t *p, size_t len, float &temp, float &hum, int &batt) {
  GoveeReading r = decodeGoveeH5075(p, len);
  if (!r.valid) return false;
  temp = r.temp; hum = r.humidity; batt = r.battery;
  return true;
}
static bool decodeGoveeRaw(const uint8_t *p, size_t len, float &temp, float &hum, int &batt) {
  GoveeReading r = decodeGoveeRawAdvertisement(p, len);
  if (!r.valid) return false;
  temp = r.temp; hum = r.humidity; batt = r.battery;
  return true;
}

// Diagnostica/backoff pannello. panelError conserva la causa reale; il
// reason di disconnessione va in campi separati.
static void setPanelPhase(const String &phase) { panelPhase = phase; }
static void setPanelError(const String &error) {
  if (error.length()) panelError = error;
}
static uint32_t panelRetrySeed() {
  uint32_t seed = (uint32_t)panelAddress;
  return seed ? seed : 0x9EFA6BF4u;
}
static void schedulePanelRetry(bool countFailure) {
  if (countFailure && !panelFailureCountedForAttempt) {
    panelConsecutiveFailures = panelConsecutiveFailures + 1;
    panelFailureCountedForAttempt = true;
  }
  uint32_t delayMs = panelRetryDelayMs(panelConsecutiveFailures, panelRetrySeed());
  panelNextRetryMs = millis() + delayMs;
}
static void panelStabilityTick() {
  if (panelConnected && panelConnectedSinceMs &&
      millis() - panelConnectedSinceMs > 60000 && panelConsecutiveFailures > 0) {
    panelConsecutiveFailures = 0;
    panelNextRetryMs = 0;
  }
}

class ScanCallbacks : public NimBLEScanCallbacks {
  std::map<uint64_t, uint32_t> recentDevices;  // solo callback: conteggio unici ultimi 2 min
  uint32_t lastRecentPruneMs = 0;
  void onScanEnd(const NimBLEScanResults &results, int reason) override {
    (void)results;
    bleScanEndedMs = millis();
    bleScanEndReason = reason;
    Serial.printf("[BLE] scan terminato reason=%d, watchdog lo riavvia\n", reason);
  }
  void onResult(const NimBLEAdvertisedDevice *dev) override {
    uint32_t now = millis();
    bleAdvCount = bleAdvCount + 1;
    bleLastAdvMs = now;
    uint64_t key = (uint64_t)dev->getAddress() | ((uint64_t)dev->getAddress().getType() << 56);
    recentDevices[key] = now;
    if (recentDevices.size() > 96 || now - lastRecentPruneMs > 5000) {
      lastRecentPruneMs = now;
      for (auto it = recentDevices.begin(); it != recentDevices.end();) {
        if (now - it->second > BLE_DEVICE_MAX_AGE_MS) it = recentDevices.erase(it);
        else ++it;
      }
    }
    bleUniqueRecent = (int)recentDevices.size();

    String name = dev->getName().c_str();
    bool advertisesFa01 = false;
    for (uint8_t i = 0; i < dev->getServiceUUIDCount(); i++) {
      if (dev->getServiceUUID(i) == NimBLEUUID((uint16_t)0xFA01)) advertisesFa01 = true;
    }
    if (name.startsWith("LED_BLE_") || advertisesFa01) {
      panelSeenCount = panelSeenCount + 1;
      uint32_t prevPanelSeenMs = panelLastSeenMs;
      panelLastSeenMs = now;
      panelLastSeenRssi = dev->getRSSI();
      panelSeenName = name.length() ? name : String("(senza nome, FA01)");
      panelAddressSuffix = addressSuffix(dev->getAddress());
      if (!panelConnected) {
        // Tieni il candidato piu' recente/forte, senza cancellarlo ai fallimenti:
        // connectPanel() decide i retry in base a freschezza e ultimo tentativo.
        if (!panelFound || dev->getAddress() == panelAddress || dev->getRSSI() >= panelRssi ||
            !prevPanelSeenMs || now - prevPanelSeenMs > 30000) {
          panelAddress = dev->getAddress();
          panelName = panelSeenName;
          panelRssi = dev->getRSSI();
          panelFound = true;
        }
      }
    }

    // Govee H5075: nome e/o company 0xEC88 in manufacturer data, service data
    // o payload grezzo (come la ricerca aggressiva dell'app Android).
    bool isGoveeName = name.startsWith("GVH5075") || name.indexOf("H5075") >= 0;
    bool hasCompany = false;
    int companyId = -1;
    float t = 0, h = 0; int bat = -1; bool decoded = false;
    for (uint8_t i = 0; i < dev->getManufacturerDataCount() && !decoded; i++) {
      std::string md = dev->getManufacturerData(i);
      if (md.size() >= 2 && companyId < 0)
        companyId = (uint8_t)md[0] | ((uint16_t)(uint8_t)md[1] << 8);
      if (md.size() >= 2 && (((uint8_t)md[0] == 0x88 && (uint8_t)md[1] == 0xEC) ||
                             ((uint8_t)md[0] == 0xEC && (uint8_t)md[1] == 0x88))) hasCompany = true;
      if (isGoveeName || hasCompany)
        decoded = decodeGovee((const uint8_t*)md.data(), md.size(), t, h, bat);
    }
    for (uint8_t i = 0; i < dev->getServiceDataCount() && !decoded; i++) {
      std::string sd = dev->getServiceData(i);
      if (sd.size() >= 2 && (((uint8_t)sd[0] == 0x88 && (uint8_t)sd[1] == 0xEC) ||
                             ((uint8_t)sd[0] == 0xEC && (uint8_t)sd[1] == 0x88))) hasCompany = true;
      if (isGoveeName || hasCompany)
        decoded = decodeGovee((const uint8_t*)sd.data(), sd.size(), t, h, bat);
    }
    if (!decoded && (isGoveeName || hasCompany)) {
      const std::vector<uint8_t> &payload = dev->getPayload();
      decoded = decodeGoveeRaw(payload.data(), payload.size(), t, h, bat);
    }
    if (!hasCompany && !isGoveeName) {
      const std::vector<uint8_t> &payload = dev->getPayload();
      for (size_t i = 0; i + 1 < payload.size(); i++) {
        if ((payload[i] == 0x88 && payload[i+1] == 0xEC) ||
            (payload[i] == 0xEC && payload[i+1] == 0x88)) { hasCompany = true; break; }
      }
      if (hasCompany) decoded = decodeGoveeRaw(payload.data(), payload.size(), t, h, bat);
    }
    if (isGoveeName || hasCompany) {
      goveeCandidateCount = goveeCandidateCount + 1;
      goveeLastSeenMs = now;
      goveeLastRssi = dev->getRSSI();
      goveeLastName = name.length() ? name : String("(senza nome, 0xEC88)");
      goveeAddressSuffix = addressSuffix(dev->getAddress());
      if (decoded) {
        goveeDecodeOkCount = goveeDecodeOkCount + 1;
        // Preferisci GVH5075_XXXX se presente; altrimenti segnale piu' forte recente.
        bool preferred = name == "GVH5075_XXXX";
        bool currentPreferred = homeData.name == "GVH5075_XXXX";
        if (!homeData.valid || preferred || !currentPreferred ||
            now - homeData.seenMs > 60000) {
          homeData.valid = true;
          homeData.temp = t; homeData.humidity = h; homeData.battery = bat;
          homeData.rssi = dev->getRSSI();
          if (name.length()) homeData.name = name;
          homeData.seenMs = now;
        }
      }
    }
    BleDeviceType deviceType = BLE_TYPE_OTHER;
    if (name.startsWith("LED_BLE_") || advertisesFa01) deviceType = BLE_TYPE_PANEL;
    else if (isGoveeName || hasCompany) deviceType = BLE_TYPE_GOVEE;
    if (hasCompany && companyId < 0) companyId = 0xEC88;
    bleRegistryUpsert(key, name, addressSuffix(dev->getAddress()), dev->getRSSI(),
                      now, deviceType, companyId, advertisesFa01);
  }
} scanCallbacks;

class PanelClientCallbacks : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient *client, int reason) override {
    (void)client;
    uint32_t now = millis();
    if (panelConnectedSinceMs) panelLastDurationMs = now - panelConnectedSinceMs;
    panelConnected = false;
    panelWrite = nullptr;
    panelDisconnectCount = panelDisconnectCount + 1;
    panelLastDisconnectReason = reason;
    // Non sovrascrivere panelError: 534 dice solo che il modulo ha chiuso,
    // la causa utile e' fase/errore precedente.
    if (!panelError.length())
      panelError = String("disconnessione: ") + panelDisconnectReasonText(reason);
    setPanelPhase("disconnesso");
    if (panelLastDurationMs >= 60000) {
      panelConsecutiveFailures = 0;
      panelFailureCountedForAttempt = false;
      schedulePanelRetry(false);
    } else {
      schedulePanelRetry(true);
    }
    Serial.printf("[BLE] pannello disconnesso reason=%d (%s), durata=%lu ms, fase=%s\n",
                  reason, panelDisconnectReasonText(reason),
                  (unsigned long)panelLastDurationMs, panelPhase.c_str());
  }
} panelClientCallbacks;

static void panelNotify(NimBLERemoteCharacteristic *chr, uint8_t *data, size_t len, bool isNotify) {
  if (len >= 5 && data[0] == 0x05 && (data[4] == 0 || data[4] == 1 || data[4] == 3)) ackSeq = ackSeq + 1;
  if (len >= 11 && data[2] == 1 && data[3] == 0x80) panelType = data[4];
}

static void startBleScan() {
  if (wifiScanBlePaused) return;
  NimBLEScan *scan = NimBLEDevice::getScan();
  // wantDuplicates=true: callback a ogni advertisement (aggiornamenti Govee
  // continui e freschezza pannello), filtro duplicati controller disattivo.
  #ifdef MATTER_EXPERIMENTAL
  scan->setCallbacks(scanCallbacks, true);
#else
  scan->setScanCallbacks(&scanCallbacks, true);
#endif
  scan->setActiveScan(true);   // scan response: nome LED_BLE/GVH5075 come app Android
  // Discovery 50% duty; a pannello collegato 25% duty: Govee resta
  // ascoltato senza rubare troppa radio a connessione BLE e Wi-Fi.
  scan->setInterval(panelConnected ? 160 : 100);
  scan->setWindow(panelConnected ? 40 : 50);
  scan->setDuplicateFilter(0);
  scan->setMaxResults(0);      // solo callback, niente accumulo risultati in RAM
  if (!scan->isScanning()) {
    if (scan->start(0, false)) {
      bleScanStartedMs = millis();
      bleScanRestarts = bleScanRestarts + 1;
    } else {
      Serial.println("[BLE] avvio scan fallito, watchdog riprova");
    }
  }
}
static void pauseBleScanForWifi() {
  // Solo discovery BLE in pausa per pochi secondi: una connessione pannello
  // gia' stabilita non viene chiusa. Riduce contesa radio AP+STA/BLE.
  wifiScanBlePaused = true;
  NimBLEScan *scan = NimBLEDevice::getScan();
  if (scan && scan->isScanning()) scan->stop();
}
static void resumeBleScanAfterWifi() {
  wifiScanBlePaused = false;
  startBleScan();
}
static void bleWatchdog() {
  if (wifiScanBlePaused) return;
  if (millis() - lastBleWatchdogMs < 2000) return;
  lastBleWatchdogMs = millis();
  if (!NimBLEDevice::getScan()->isScanning()) startBleScan();
}

static bool writePanel(const uint8_t *data, size_t len, bool paceChunks = false) {
  if (!panelConnected || !panelWrite || !panelClient) return false;
  int mtu = panelClient->getMTU();
  size_t chunk = mtu > 23 ? min<size_t>(244, (size_t)mtu - 3) : 20;
  for (size_t off = 0; off < len; off += chunk) {
    size_t n = min(chunk, len - off);
    // writeValue(...,true) attende la risposta ATT come Android attende
    // onCharacteristicWrite; la pausa breve tra chunk immagine da'
    // respiro al controller JieLi del pannello.
    if (!panelWrite->writeValue(data + off, n, true)) return false;
    if (paceChunks && off + n < len) delay(5);
  }
  return true;
}
static bool waitAck(uint32_t before, uint32_t timeoutMs) {
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    if (ackSeq != before) return true;
    delay(5);
  }
  return ackSeq != before;
}
static bool sendPanelCommand(const std::vector<uint8_t> &cmd, uint32_t ackTimeoutMs = 2500) {
  uint32_t before = ackSeq;
  if (!writePanel(cmd.data(), cmd.size())) return false;
  return waitAck(before, ackTimeoutMs);
}
static bool sendFramebufferOnce(const std::vector<uint8_t> &frame, int pngBytes) {
  uint32_t startMs = millis();
  uint32_t before = ackSeq;
  lastFramePngBytes = pngBytes;
  lastFrameBytes = (int)frame.size();
  lastFrameAtMs = startMs;
  lastFrameWriteOk = writePanel(frame.data(), frame.size(), true);
  lastFrameAck = lastFrameWriteOk && waitAck(before, 8000);
  lastFrameMs = millis() - startMs;
  if (lastFrameAck) {
    frameOkCount = frameOkCount + 1;
    lastFrameError = "";
    if (panelError == "nessun ACK immagine" ||
        panelError == "scrittura immagine fallita") panelError = "";
  } else {
    frameFailCount = frameFailCount + 1;
    lastFrameError = lastFrameWriteOk ? "nessun ACK immagine"
                                      : "scrittura immagine fallita";
    setPanelError(lastFrameError);
  }
  Serial.printf("[FRAME] png=%d frame=%u scrittura=%s ack=%s %u ms ok=%u fail=%u\n",
                pngBytes, (unsigned)frame.size(),
                lastFrameWriteOk ? "ok" : "fallita",
                lastFrameAck ? "si" : "no", (unsigned)lastFrameMs,
                (unsigned)frameOkCount, (unsigned)frameFailCount);
  return lastFrameAck;
}
static bool sendFramebuffer() {
  if (!panelConnected || !panelOn) return false;
  std::vector<uint8_t> png = encodePng();
  std::vector<uint8_t> frame;
  frame.reserve(png.size() + 15);
  uint16_t totalLen = (uint16_t)(png.size() + 13 + 2);
  frame.push_back(totalLen & 255); frame.push_back(totalLen >> 8);
  frame.push_back(2); frame.push_back(0); frame.push_back(0);  // tipo immagine, prima finestra
  uint32_t n = png.size();
  for (int i = 0; i < 4; i++) frame.push_back((n >> (8*i)) & 255);
  uint32_t crc = crc32Final(png.data(), png.size());
  for (int i = 0; i < 4; i++) frame.push_back((crc >> (8*i)) & 255);
  frame.push_back(0); frame.push_back(0);  // marker, slot 0 = solo mostra
  frame.insert(frame.end(), png.begin(), png.end());
  if (panelFirstFramePending) setPanelPhase("primo frame");
  bool ok = sendFramebufferOnce(frame, (int)png.size());
  if (!ok && panelConnected) {
    // Un singolo ACK mancato non chiude la connessione: un retry limitato.
    delay(700);
    if (panelConnected) ok = sendFramebufferOnce(frame, (int)png.size());
  }
  if (ok && panelFirstFramePending) {
    panelFirstFramePending = false;
    setPanelPhase("connesso");
  }
  return ok;
}

static void applyPanelSettings() {
  if (!panelConnected) return;
  setPanelPhase("luminosita'/accensione");
  if (!sendPanelCommand({5,0,4,0x80,(uint8_t)constrain(brightnessVal,1,100)}))
    setPanelError("comando luminosita' senza ACK");
  if (!sendPanelCommand({5,0,7,1,(uint8_t)(panelOn ? 1 : 0)}))
    setPanelError("comando accensione/spegnimento senza ACK");
}

static void setPanelPower(bool on) {
  if (panelOn == on) return;
  panelOn = on;
  prefs.begin("bridge", false); prefs.putBool("panelOn", panelOn); prefs.end();
  if (panelConnected)
    sendPanelCommand({5,0,7,1,(uint8_t)(panelOn ? 1 : 0)});
  if (panelOn) forceRedraw();
  Serial.printf("[AUTO] pannello %s\n", panelOn ? "acceso" : "spento");
}
// Temporizzatore: dentro fascia acceso, fuori spento. Override manuale
// vale fino alla prossima transizione programmata, poi automazione riprende.
// Ora non sincronizzata: nessuna azione alla cieca.
static void automationTick(bool force = false) {
  if (!force && millis() - lastAutomationTickMs < 1000) return;
  lastAutomationTickMs = millis();
  CivilDate d; int m; struct tm t;
  automationTimeKnown = nowCivil(d, m, t);
  if (!panelTimerEnabled || !automationTimeKnown) return;
  bool scheduled = anyRuleActiveAt(panelRules, MAX_SCHEDULE_RULES, d, m);
  if (panelOverrideActive && scheduled != panelOverrideBaseScheduled) {
    panelOverrideActive = false;  // transizione: automazione riprende
  }
  panelScheduledOn = scheduled;
  if (!panelOverrideActive) setPanelPower(scheduled);
}
static void manualPanelPower(bool on) {
  CivilDate d; int m; struct tm t;
  if (panelTimerEnabled && nowCivil(d, m, t)) {
    bool scheduled = anyRuleActiveAt(panelRules, MAX_SCHEDULE_RULES, d, m);
    panelScheduledOn = scheduled;
    if (on != scheduled) {
      panelOverrideActive = true;
      panelOverrideBaseScheduled = scheduled;
    } else {
      panelOverrideActive = false;
    }
  }
  setPanelPower(on);
}


static void recordPanelSecurity() {
  if (!panelClient || !panelClient->isConnected()) return;
  NimBLEConnInfo info = panelClient->getConnInfo();
  panelBonded = info.isBonded();
  panelEncrypted = info.isEncrypted();
  panelAuthenticated = info.isAuthenticated();
  panelSecurityKeySize = info.getSecKeySize();
  panelConnIntervalMs = (int)(info.getConnInterval() * 1.25f + 0.5f);
  panelConnTimeoutMs = info.getConnTimeout() * 10;
  panelMtu = panelClient->getMTU();
}

static void appendDiscoveryText(String &out, const String &item, size_t cap = 900) {
  if (!item.length()) return;
  if (out.length()) out += ", ";
  if (out.length() + item.length() <= cap) out += item;
  else if (out.length() < cap) out += "...";
}

// Enumera tutto il database GATT gia' scoperto, come Android
// discoverServices()+getServices(), invece di fidarsi solo della discovery
// filtrata per FA01. Seleziona FA02/FA03 solo se sono nello stesso servizio.
static bool inspectPanelServices(bool refreshCharacteristics,
                                 NimBLERemoteCharacteristic *&writeOut,
                                 NimBLERemoteCharacteristic *&notifyOut) {
  writeOut = nullptr;
  notifyOut = nullptr;
  if (!panelClient || !panelClient->isConnected()) return false;
  const std::vector<NimBLERemoteService*> &services = panelClient->getServices(false);
  panelServiceCount = (int)services.size();
  panelServiceUuids = "";
  panelCharacteristicUuids = "";

  struct FoundService {
    NimBLERemoteService *service = nullptr;
    NimBLERemoteCharacteristic *write = nullptr;
    NimBLERemoteCharacteristic *notify = nullptr;
    std::string serviceUuid;
    std::string writeUuid;
    std::string notifyUuid;
  };
  std::vector<FoundService> found;
  found.reserve(services.size());

  for (auto *svc : services) {
    if (!svc) continue;
    FoundService item;
    item.service = svc;
    item.serviceUuid = svc->getUUID().toString();
    appendDiscoveryText(panelServiceUuids, String(item.serviceUuid.c_str()));
    const std::vector<NimBLERemoteCharacteristic*> &chars =
        svc->getCharacteristics(refreshCharacteristics);
    for (auto *chr : chars) {
      if (!chr) continue;
      std::string uuid = chr->getUUID().toString();
      String detail(uuid.c_str());
      detail += "[";
      bool firstProp = true;
      auto addProp = [&](const char *name, bool enabled) {
        if (!enabled) return;
        if (!firstProp) detail += "/";
        detail += name;
        firstProp = false;
      };
      addProp("read", chr->canRead());
      addProp("write", chr->canWrite());
      addProp("writeNR", chr->canWriteNoResponse());
      addProp("notify", chr->canNotify());
      addProp("indicate", chr->canIndicate());
      if (firstProp) detail += "none";
      detail += "]";
      appendDiscoveryText(panelCharacteristicUuids, detail);
      if (!item.write && bleUuidMatchesShort(uuid.c_str(), 0xFA02)) {
        item.write = chr;
        item.writeUuid = uuid;
      }
      if (!item.notify && bleUuidMatchesShort(uuid.c_str(), 0xFA03)) {
        item.notify = chr;
        item.notifyUuid = uuid;
      }
    }
    found.push_back(item);
  }

  std::vector<PanelServiceCandidate> candidates;
  candidates.reserve(found.size());
  for (auto &item : found) {
    candidates.push_back(PanelServiceCandidate{
        item.serviceUuid.c_str(),
        item.write ? item.writeUuid.c_str() : nullptr,
        item.notify ? item.notifyUuid.c_str() : nullptr});
  }
  PanelServiceSelection selection =
      selectPanelService(candidates.data(), (int)candidates.size());
  if (!selection.valid) return false;
  writeOut = found[selection.serviceIndex].write;
  notifyOut = found[selection.serviceIndex].notify;
  return writeOut && notifyOut;
}

static bool discoverPanelPair(NimBLERemoteCharacteristic *&writeOut,
                              NimBLERemoteCharacteristic *&notifyOut) {
  writeOut = nullptr;
  notifyOut = nullptr;
  panelDiscoveryAttempts = 0;
  panelDiscoveryOk = false;
  panelDiscoveryLastError = 0;
  panelServiceCount = 0;
  panelServiceUuids = "";
  panelCharacteristicUuids = "";
  panelDiscoverySummary = "discovery completa in corso";

  auto finishAttempt = [&](const char *label, bool procedureOk, bool pairFound) {
    panelDiscoveryLastError = panelClient ? panelClient->getLastError() : 0;
    panelDiscoverySummary = String("tentativo ") + String(panelDiscoveryAttempts) +
        " " + label + (procedureOk ? " ok" : " fallita") +
        ", servizi " + String(panelServiceCount) +
        ", coppia FA02/FA03 " + (pairFound ? "trovata" : "non trovata") +
        ", errore NimBLE " + String(panelDiscoveryLastError);
    Serial.printf("[BLE] discovery pannello: %s; servizi=%s; caratteristiche=%s\n",
                  panelDiscoverySummary.c_str(), panelServiceUuids.c_str(),
                  panelCharacteristicUuids.c_str());
  };

  // Android: requestMtu(517), poi discoverServices() completa. NimBLE
  // connect() ha gia' scambiato MTU; breve pausa e database completo.
  delay(250);
  if (!panelClient->isConnected()) return false;
  recordPanelSecurity();
  setPanelPhase("discovery completa GATT");
  panelDiscoveryAttempts = 1;
  bool attributesOk = panelClient->discoverAttributes();
  bool pairFound = inspectPanelServices(false, writeOut, notifyOut);
  finishAttempt("discoverAttributes", attributesOk, pairFound);
  if (pairFound) { panelDiscoveryOk = true; return true; }

  if (!panelClient->isConnected()) return false;
  delay(500);
  setPanelPhase("refresh servizi GATT");
  panelDiscoveryAttempts = 2;
  const std::vector<NimBLERemoteService*> &refreshed = panelClient->getServices(true);
  bool refreshOk = !refreshed.empty();
  pairFound = inspectPanelServices(true, writeOut, notifyOut);
  finishAttempt("getServices(refresh)", refreshOk, pairFound);
  if (pairFound) { panelDiscoveryOk = true; return true; }

  if (!panelClient->isConnected()) return false;
  delay(1000);
  setPanelPhase("discovery FA01 completa/breve");
  panelDiscoveryAttempts = 3;
  NimBLERemoteService *svc = panelClient->getService(
      NimBLEUUID("0000fa01-0000-1000-8000-00805f9b34fb"));
  if (!svc) svc = panelClient->getService(NimBLEUUID((uint16_t)0xFA01));
  bool explicitOk = svc != nullptr;
  if (svc) {
    // Popola anche le caratteristiche del servizio esplicito prima
    // dell'enumerazione finale; prova UUID completo e breve.
    (void)svc->getCharacteristic(NimBLEUUID("0000fa02-0000-1000-8000-00805f9b34fb"));
    (void)svc->getCharacteristic(NimBLEUUID((uint16_t)0xFA02));
    (void)svc->getCharacteristic(NimBLEUUID("0000fa03-0000-1000-8000-00805f9b34fb"));
    (void)svc->getCharacteristic(NimBLEUUID((uint16_t)0xFA03));
  }
  pairFound = inspectPanelServices(false, writeOut, notifyOut);
  finishAttempt("FA01 UUID completo/breve", explicitOk, pairFound);
  panelDiscoveryOk = pairFound;
  return pairFound;
}

static void connectPanel() {
  if (panelConnected || !panelFound) return;
  uint32_t now = millis();
  if (!panelLastSeenMs || now - panelLastSeenMs > 20000) {
    setPanelPhase("in attesa di un advertisement fresco del pannello");
    return;
  }
  if (panelNextRetryMs && (int32_t)(now - panelNextRetryMs) < 0) {
    // Recupero anticipato solo se il pannello e' tornato vicino e fresco:
    // evita sia il loop stretto sia l'attesa inutile dopo averlo avvicinato.
    bool closeAndFresh = panelLastSeenRssi >= -65 && now - panelLastSeenMs < 2000 &&
                         lastPanelConnectAttemptMs &&
                         now - lastPanelConnectAttemptMs > 15000;
    if (!closeAndFresh) {
      setPanelPhase("pausa anti-loop prima del prossimo tentativo");
      return;
    }
    panelNextRetryMs = 0;
  }
  lastPanelConnectAttemptMs = now;
  panelAttemptStartedMs = now;
  panelFailureCountedForAttempt = false;
  panelError = "";
  setPanelPhase("connessione");
  NimBLEDevice::getScan()->stop();  // scan fermo durante handshake
  delay(80);
  if (panelClient) { NimBLEDevice::deleteClient(panelClient); panelClient = nullptr; }
  panelClient = NimBLEDevice::createClient();
  #ifdef MATTER_EXPERIMENTAL
  panelClient->setCallbacks(panelClientCallbacks);
#else
  panelClient->setClientCallbacks(&panelClientCallbacks, false);
#endif
  panelClient->setConnectTimeout(8000);
  // Intervallo 30-50 ms, latency 0, supervision timeout 6 s: piu' tollerante
  // a -78 dBm e coesistenza Wi-Fi. Niente bonding/security: il pannello
  // iPixel accetta connessione BLE aperta come dall'app Android.
  panelClient->setConnectionParams(24, 40, 0, 600, 80, 40);
  Serial.printf("[BLE] connessione a %s %s RSSI=%d\n", panelName.c_str(),
                panelAddress.toString().c_str(), panelRssi);
  if (!panelClient->connect(panelAddress)) {
    setPanelPhase("connessione fallita");
    setPanelError("visto ma connessione fallita (app telefono aperta, pannello occupato o segnale debole?)");
    schedulePanelRetry(true);
    startBleScan();
    return;
  }
  panelMtu = panelClient->getMTU();
  NimBLERemoteCharacteristic *wr = nullptr;
  NimBLERemoteCharacteristic *nt = nullptr;
  if (!discoverPanelPair(wr, nt)) {
    setPanelPhase("discovery GATT fallita");
    setPanelError(String("collegato ma coppia FA02/FA03 non trovata; ") +
                  panelDiscoverySummary);
    schedulePanelRetry(true);
    panelClient->disconnect();
    startBleScan();
    return;
  }
  setPanelPhase("subscribe FA03");
  bool subscribed = nt->subscribe(true, panelNotify);
  if (!subscribed && panelClient->isConnected()) {
    delay(500);
    subscribed = nt->subscribe(true, panelNotify);
  }
  if (!subscribed) {
    setPanelPhase("subscribe FA03 fallita");
    setPanelError("subscribe notifiche FA03 fallita dopo 2 tentativi; " +
                  panelDiscoverySummary);
    schedulePanelRetry(true);
    panelClient->disconnect();
    startBleScan();
    return;
  }
  panelWrite = wr;
  panelConnected = true;
  panelConnectedSinceMs = millis();
  panelConnectCount = panelConnectCount + 1;
  panelFirstFramePending = panelOn;
  setPanelPhase("info pannello");
  Serial.printf("[BLE] pannello collegato MTU=%d\n", panelMtu);
  struct tm t;
  if (localTm(t)) {
    if (!sendPanelCommand({8,0,1,0x80,(uint8_t)t.tm_hour,(uint8_t)t.tm_min,(uint8_t)t.tm_sec,0}, 4000))
      setPanelError("comando info/ora pannello senza ACK");
  }
  applyPanelSettings();
  setPanelPhase(panelFirstFramePending ? "connesso, attendo primo frame" : "connesso");
  startBleScan();  // scan ridotto: Govee anche a pannello collegato
  forceRedraw();  // primo frame forzato al prossimo rotationTick
}

// ---------- rete: meteo e treni ----------
// Stream limitato: HTTPClient::writeToStream decodifica chunked/content-length
// (leggere getStreamPtr() grezzo includeva le dimensioni chunk nel JSON).
class LimitedStringStream : public Stream {
 public:
  String &out; size_t maxLen; bool overflow = false;
  LimitedStringStream(String &o, size_t m) : out(o), maxLen(m) {}
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *buf, size_t len) override {
    if (out.length() + len > maxLen) { overflow = true; return 0; }
    out.concat((const char*)buf, len);
    return len;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};
static bool httpsGet(const char *url, String &body, size_t maxLen, String &error) {
  body = ""; error = "";
  WiFiClientSecure client;
  client.setInsecure();  // solo lettura dati pubblici meteo/treni, nessun segreto inviato
  client.setTimeout(8000);
  HTTPClient http;
  http.setConnectTimeout(6000);
  http.setTimeout(8000);
  http.setUserAgent(String("PannelloLED-Bridge/") + FW_VERSION);
  http.addHeader("Accept-Encoding", "identity");
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) { error = "URL non valido"; return false; }
  int code = http.GET();
  if (code != 200) {
    error = code > 0 ? "HTTP " + String(code)
                     : "rete " + HTTPClient::errorToString(code) + " (" + String(code) + ")";
    Serial.printf("[HTTP] %s -> %s\n", url, error.c_str());
    http.end();
    return false;
  }
  int declared = http.getSize();
  if (declared > (int)maxLen) {
    error = "risposta troppo grande (" + String(declared) + " byte)";
    http.end();
    return false;
  }
  body.reserve(declared > 0 ? min<size_t>(declared, maxLen) : 8192);
  LimitedStringStream sink(body, maxLen);
  int written = http.writeToStream(&sink);
  http.end();
  if (sink.overflow) {
    error = "risposta oltre limite " + String(maxLen) + " byte";
    body = "";
    return false;
  }
  if (written < 0) {
    error = "lettura " + HTTPClient::errorToString(written) + " (" + String(written) + ")";
    body = "";
    return false;
  }
  if (!body.length()) { error = "risposta vuota"; return false; }
  return true;
}
static void fetchWeather(bool force = false) {
  if (!wifiConnected) return;
  uint32_t now = millis();
  if (!force && weather.valid && now - weather.fetchedMs < 30UL*60UL*1000UL) return;
  if (!force && lastWeatherAttemptMs && now - lastWeatherAttemptMs < 5UL*60UL*1000UL) return;
  lastWeatherAttemptMs = now;
  String body, httpError;
  if (!httpsGet(WEATHER_URL, body, 65536, httpError)) {
    weather.error = "Open-Meteo: " + httpError;
    return;
  }
  JsonDocument doc;
  DeserializationError jsonError = deserializeJson(doc, body);
  if (jsonError || doc["current"]["temperature_2m"].isNull() ||
      doc["daily"]["temperature_2m_max"][0].isNull()) {
    weather.error = "JSON meteo non valido (" +
        String(jsonError ? jsonError.c_str() : "campi mancanti") + ", " +
        String(body.length()) + " byte)";
    return;
  }
  weather.temp = doc["current"]["temperature_2m"] | 0.0f;
  weather.code = doc["current"]["weather_code"] | -1;
  weather.isDay = (doc["current"]["is_day"] | 1) != 0;
  weather.tempMax = doc["daily"]["temperature_2m_max"][0] | 0.0f;
  weather.tempMin = doc["daily"]["temperature_2m_min"][0] | 0.0f;
  weather.precip = doc["daily"]["precipitation_probability_max"][0] | -1;
  weather.valid = true;
  weather.fetchedMs = millis();
  weather.error = "";
  Serial.printf("[METEO] %.1fC codice %d\n", weather.temp, weather.code);
}
static String cleanCell(String s) {
  String out;
  bool inTag = false;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '<') inTag = true;
    else if (c == '>') { inTag = false; out += ' '; }
    else if (!inTag) out += c;
  }
  out.replace("&nbsp;", " "); out.replace("&amp;", "&");
  out.replace("&lt;", "<"); out.replace("&gt;", ">");
  out.replace("&quot;", "\""); out.replace("&#39;", "'");
  // Collassa spazi.
  String r; bool lastSpace = true;
  for (size_t i = 0; i < out.length(); i++) {
    char c = out[i];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { if (!lastSpace) r += ' '; lastSpace = true; }
    else { r += c; lastSpace = false; }
  }
  r.trim();
  return r;
}
static bool parseTimeCell(const String &s, int &hh, int &mm) {
  if (s.length() < 4 || s.length() > 5) return false;
  int colon = s.indexOf(':');
  if (colon < 1 || colon > 2 || (int)s.length() - colon != 3) return false;
  for (size_t i = 0; i < s.length(); i++) if ((int)i != colon && !isdigit((uint8_t)s[i])) return false;
  hh = s.substring(0, colon).toInt();
  mm = s.substring(colon + 1).toInt();
  return hh >= 0 && hh < 24 && mm >= 0 && mm < 60;
}
static void fetchTrains(bool force = false) {
  if (!wifiConnected) return;
  // Monitoraggio tutto il giorno, pausa 00:00-05:00 salvo fascia display
  // in quell'orario o in partenza entro 10 minuti. Dentro/pre-fascia 90 s,
  // fuori fascia 15 min. Ora ignota: monitoraggio rado, nessuna pausa cieca.
  int refreshSec = 15 * 60;
  {
    CivilDate d; int m; struct tm t;
    if (nowCivil(d, m, t))
      refreshSec = trainRefreshSeconds(trainRules, MAX_SCHEDULE_RULES, d, m);
  }
  if (!force && refreshSec == 0) return;  // pausa notturna
  uint32_t now = millis();
  uint32_t freshMs = (uint32_t)(refreshSec > 0 ? refreshSec : 15 * 60) * 1000UL;
  uint32_t retryMs = refreshSec == 90 ? 60000UL : 5UL*60UL*1000UL;
  if (!force && trainsFetchedMs && now - trainsFetchedMs < freshMs) return;
  if (!force && lastTrainsAttemptMs && now - lastTrainsAttemptMs < retryMs) return;
  lastTrainsAttemptMs = now;
  String body, httpError;
  if (!httpsGet(RFI_URL, body, 524288, httpError)) { trainsError = "RFI: " + httpError; return; }
  String lower = body; lower.toLowerCase();
  TrainData found[16]; int count = 0;
  int pos = 0;
  while (count < 16) {
    int trStart = lower.indexOf("<tr", pos);
    if (trStart < 0) break;
    int trEnd = lower.indexOf("</tr>", trStart);
    if (trEnd < 0) break;
    String row = body.substring(trStart, trEnd);
    String rowLower = lower.substring(trStart, trEnd);
    pos = trEnd + 5;
    // Celle td/th.
    String cells[16]; int cellCount = 0;
    int cp = 0;
    while (cellCount < 16) {
      int td = rowLower.indexOf("<td", cp);
      int th = rowLower.indexOf("<th", cp);
      int cs = td < 0 ? th : (th < 0 ? td : min(td, th));
      if (cs < 0) break;
      int gt = rowLower.indexOf('>', cs);
      if (gt < 0) break;
      int ce = rowLower.indexOf("</t", gt);
      if (ce < 0) break;
      cells[cellCount++] = cleanCell(row.substring(gt + 1, ce));
      cp = ce + 4;
    }
    int timeIdx = -1, hh = 0, mm = 0;
    for (int i = 0; i < cellCount; i++) if (parseTimeCell(cells[i], hh, mm)) { timeIdx = i; break; }
    if (timeIdx < 1) continue;
    String dest = cells[timeIdx - 1];
    dest.toUpperCase();
    int dir = trainDirection(std::string(dest.c_str()));
    if (dir < 0) continue;  // solo linea Rogoredo-Mortara/Alessandria
    TrainData tr;
    tr.destination = dest;
    tr.direction = dir;
    char tb[8]; snprintf(tb, sizeof(tb), "%02d:%02d", hh, mm);
    tr.time = tb; tr.minutes = hh * 60 + mm;
    if (timeIdx >= 2) {
      String cand = cells[timeIdx - 2];
      bool digits = cand.length() >= 2 && cand.length() <= 6;
      for (size_t i = 0; i < cand.length(); i++) if (!isdigit((uint8_t)cand[i])) digits = false;
      if (digits) tr.number = cand;
    }
    String delayCell = timeIdx + 1 < cellCount ? cells[timeIdx + 1] : "";
    tr.platform = timeIdx + 2 < cellCount ? cells[timeIdx + 2] : "";
    if (tr.platform.length() > 6) tr.platform = tr.platform.substring(0, 6);
    tr.platform.trim();
    String info;
    for (int i = timeIdx + 1; i < cellCount; i++) { info += cells[i]; info += ' '; }
    String infoUp = info; infoUp.toUpperCase();
    tr.cancelled = infoUp.indexOf("SOPPRESS") >= 0 || infoUp.indexOf("CANCELL") >= 0 || infoUp.indexOf("ANNULL") >= 0;
    String delayUp = delayCell; delayUp.toUpperCase();
    if (delayUp.indexOf("ORARIO") >= 0) { tr.delay = 0; tr.delayKnown = true; }
    else {
      // Primo intero nella cella ritardo.
      for (size_t i = 0; i < delayCell.length(); i++) {
        if (isdigit((uint8_t)delayCell[i]) || (delayCell[i] == '-' && i + 1 < delayCell.length() && isdigit((uint8_t)delayCell[i+1]))) {
          tr.delay = delayCell.substring(i).toInt();
          tr.delayKnown = true;
          break;
        }
      }
    }
    found[count++] = tr;
  }
  std::vector<int> dirs;
  for (int i = 0; i < count; i++) dirs.push_back(found[i].direction);
  std::vector<int> sel = selectTrainIndices(dirs);  // 2+2 alternati
  if (sel.empty()) { trainsError = "tabellone RFI non leggibile o nessun treno di linea"; return; }
  for (size_t i = 0; i < sel.size(); i++) trains[i] = found[sel[i]];
  trainCount = sel.size();
  trainsFetchedMs = millis();
  trainsError = "";
  Serial.printf("[TRENI] %d treni selezionati su %d di linea\n", trainCount, count);
}

// ---------- rotazione ----------
static bool quickActive = false;
static uint32_t cycleStartMs = 0;
static String lastScreenKey;
static String availSignature;
static uint32_t lastQuickScrollMs = 0;
static uint32_t lastSendFailMs = 0;
static int quickOffset = 0;

struct Phase { int id; uint32_t dur; int trainIdx; };
static int buildPhases(Phase *phases) {
  int n = 0;
  if (screenToggles.dateTime) {
    phases[n++] = {0, 4000, -1};   // data
    phases[n++] = {1, 6000, -1};   // ora
  }
  if (screenToggles.trains && (trainsInWindow() || matterTrainsForce) && trainsFresh()) {
    for (int i = 0; i < trainCount; i++) phases[n++] = {10, 6000, i};
  }
  if (screenToggles.dateTime && christmasSeason()) {
    phases[n++] = {20, 8000, -1};
    phases[n++] = {21, 12000, -1};
    struct tm t;
    if (localTm(t) && t.tm_mday == 24) phases[n++] = {22, 8000, -1};
    phases[n++] = {23, 8000, -1};
  }
  if (screenToggles.weather && weatherFresh()) {
    phases[n++] = {2, 7000, -1};
    phases[n++] = {3, 7000, -1};
    phases[n++] = {4, 8000, -1};
    phases[n++] = {5, 7000, -1};
  }
  if (homeFresh()) {
    if (screenToggles.homeTemp) phases[n++] = {6, 7000, -1};
    if (screenToggles.homeHumidity) phases[n++] = {7, 7000, -1};
    // Batteria fissa: solo <=10%, anche con altre schermate casa spente.
    if (batteryScreenVisible(homeData.battery)) phases[n++] = {8, 6000, -1};
  }
  if (n == 0) phases[n++] = {1, 6000, -1};  // fallback: mai rotazione vuota
  return n;
}
static String screenKeyFor(const Phase &ph) {
  struct tm t; localTm(t);
  char buf[160];
  switch (ph.id) {
    case 0: snprintf(buf, sizeof(buf), "data-%04d-%02d-%02d", t.tm_year+1900, t.tm_mon+1, t.tm_mday); break;
    case 1: snprintf(buf, sizeof(buf), "ora-%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec); break;
    case 2: case 3: case 4: case 5:
      snprintf(buf, sizeof(buf), "meteo%d-%d-%d-%.0f-%.0f-%.0f-%d", ph.id, weather.code,
               weather.isDay, weather.temp, weather.tempMin, weather.tempMax, weather.precip); break;
    case 6: case 7: case 8:
      snprintf(buf, sizeof(buf), "casa%d-%.1f-%.1f-%d", ph.id, homeData.temp, homeData.humidity, homeData.battery); break;
    case 10: {
      const TrainData &tr = trains[ph.trainIdx];
      snprintf(buf, sizeof(buf), "treno-%s-%s-%s-%s-%d-%d", tr.destination.c_str(), tr.number.c_str(), tr.time.c_str(),
               tr.platform.c_str(), tr.delay, tr.cancelled);
      break;
    }
    case 20: snprintf(buf, sizeof(buf), "natale-albero"); break;
    case 21: snprintf(buf, sizeof(buf), "natale-scroll-%d", christmasScrollOffset()); break;
    case 22: snprintf(buf, sizeof(buf), "natale-count-%s", christmasCountdown().c_str()); break;
    case 23: snprintf(buf, sizeof(buf), "natale-cornice"); break;
    default: snprintf(buf, sizeof(buf), "fase%d", ph.id); break;
  }
  return buf;
}
static void renderPhase(const Phase &ph) {
  switch (ph.id) {
    case 0: screenDate(); break;
    case 1: screenTime(); break;
    case 2: screenWeatherTemp(); break;
    case 3: screenWeatherCond(); break;
    case 4: screenWeatherMinMax(); break;
    case 5: screenWeatherRain(); break;
    case 6: screenHomeTemp(); break;
    case 7: screenHomeHumidity(); break;
    case 8: screenHomeBattery(); break;
    case 10: screenTrain(ph.trainIdx); break;
    case 20: screenChristmasTree(); break;
    case 21: screenChristmasScroll(); break;
    case 22: screenChristmasCountdown(); break;
    case 23: screenChristmasFrame(); break;
    default: screenTime(); break;
  }
}
static void rotationTick() {
  if (!panelConnected || !panelOn) return;
  if (quickActive) {
    String t = panelText(quickText);
    int w = textWidth(t, 2);
    if (w > PW && millis() - lastQuickScrollMs > 250) {
      lastQuickScrollMs = millis();
      quickOffset += 2;
      if (quickOffset > w + 16) quickOffset = -PW;
      screenQuick(quickOffset);
      sendFramebuffer();
    }
    return;
  }
  if (rotationPaused) return;
  Phase phases[24];
  int n = buildPhases(phases);
  String sig;
  uint32_t cycle = 0;
  for (int i = 0; i < n; i++) { sig += String(phases[i].id) + ","; cycle += phases[i].dur; }
  if (sig != availSignature) { availSignature = sig; cycleStartMs = millis(); lastScreenKey = ""; }
  if (!cycleStartMs) cycleStartMs = millis();
  uint32_t inCycle = (millis() - cycleStartMs) % cycle;
  uint32_t cursor = 0;
  Phase current = phases[0];
  for (int i = 0; i < n; i++) {
    if (inCycle < cursor + phases[i].dur) { current = phases[i]; break; }
    cursor += phases[i].dur;
  }
  String key = screenKeyFor(current);
  if (key != lastScreenKey && millis() - lastSendFailMs > 3000) {
    renderPhase(current);
    if (sendFramebuffer()) lastScreenKey = key;
    else { lastScreenKey = ""; lastSendFailMs = millis(); }  // riprova dopo 3 s, senza inondare il pannello
  }
}
static void forceRedraw() { lastScreenKey = ""; availSignature = ""; }

// ---------- web locale ----------
#ifdef MATTER_EXPERIMENTAL
// ---------- Matter sperimentale 0.3.0 (Google Home) ----------
// Sequenza a fasi per la coesistenza BLE: Matter (CHIPoBLE) e NimBLE-Arduino
// condividono lo stesso host NimBLE e non possono inizializzarlo entrambi.
// Fase 1 (non ancora abbinato): parte solo Matter via Bluetooth, pannello in
// pausa. A commissioning completato il modulo si riavvia da solo.
// Fase 2 (abbinato): boot normale 0.2.2 con NimBLE pannello+Govee, poi Matter
// on-network via Wi-Fi (CHIPoBLE spento). Da provare su hardware reale.
static MatterDimmableLight matterPanel;
static MatterTemperatureSensor matterTemp;
static MatterHumiditySensor matterHum;
static MatterOnOffPlugin matterTrainsSw;
static MatterOnOffPlugin matterPauseSw;
static MatterOnOffPlugin matterNightSw;
static bool matterStarted = false;
static bool matterCommissioningBoot = false;
static volatile bool matterRebootPending = false;
static volatile int matterPendingPower = -1;
static volatile int matterPendingBrightness = -1;  // 1..100
static volatile int matterPendingTrains = -1;
static volatile int matterPendingPause = -1;
static volatile int matterPendingNight = -1;
static bool matterNightActive = false;
static int matterBrightnessBeforeNight = 60;
static uint32_t matterLastSyncMs = 0;
static uint32_t matterLastSensorMs = 0;
static String matterPairingCode;
static String matterQrUrl;

static void matterApplyBrightness(int value) {
  brightnessVal = constrain(value, 1, 100);
  prefs.begin("bridge", false); prefs.putInt("bright", brightnessVal); prefs.end();
  if (panelConnected) sendPanelCommand({5,0,4,0x80,(uint8_t)brightnessVal});
}
static void matterTick() {
  if (matterRebootPending) {
    prefs.begin("bridge", false); prefs.putBool("matterDone", true); prefs.end();
    Serial.println("[MATTER] commissioning completato: riavvio in modalita' normale");
    delay(1500);
    intentionalRestart();
  }
  if (!matterStarted) return;
  if (matterPendingPower >= 0) {
    bool on = matterPendingPower == 1; matterPendingPower = -1;
    manualPanelPower(on);
  }
  if (matterPendingBrightness >= 0) {
    int v = matterPendingBrightness; matterPendingBrightness = -1;
    matterApplyBrightness(v);
  }
  if (matterPendingTrains >= 0) {
    matterTrainsForce = matterPendingTrains == 1; matterPendingTrains = -1;
    lastTrainsAttemptMs = 0;  // aggiorna subito i treni
    forceRedraw();
    Serial.printf("[MATTER] treni forzati %s\n", matterTrainsForce ? "si" : "no");
  }
  if (matterPendingPause >= 0) {
    bool pause = matterPendingPause == 1; matterPendingPause = -1;
    rotationPaused = pause;
    if (!pause) { quickActive = false; forceRedraw(); }
    Serial.printf("[MATTER] pausa rotazione %s\n", pause ? "si" : "no");
  }
  if (matterPendingNight >= 0) {
    bool night = matterPendingNight == 1; matterPendingNight = -1;
    if (night && !matterNightActive) {
      matterBrightnessBeforeNight = brightnessVal > 10 ? brightnessVal : 60;
      matterApplyBrightness(10);
    } else if (!night && matterNightActive) {
      matterApplyBrightness(matterBrightnessBeforeNight);
    }
    matterNightActive = night;
    Serial.printf("[MATTER] modalita' notte %s\n", night ? "si" : "no");
  }
  uint32_t now = millis();
  if (now - matterLastSensorMs > 20000) {
    matterLastSensorMs = now;
    if (homeFresh()) {
      matterTemp.setTemperature(homeData.temp);
      matterHum.setHumidity(homeData.humidity);
    }
  }
  if (now - matterLastSyncMs > 2000) {
    matterLastSyncMs = now;
    // Allinea Google Home a cambi fatti da pagina locale/automazioni.
    if (matterPanel.getOnOff() != panelOn) matterPanel.setOnOff(panelOn);
    uint8_t level = (uint8_t)constrain((brightnessVal * 254 + 50) / 100, 1, 254);
    if (abs((int)matterPanel.getBrightness() - (int)level) > 2)
      matterPanel.setBrightness(level);
    if (matterPauseSw.getOnOff() != rotationPaused) matterPauseSw.setOnOff(rotationPaused);
    if (matterTrainsSw.getOnOff() != matterTrainsForce) matterTrainsSw.setOnOff(matterTrainsForce);
    if (matterNightSw.getOnOff() != matterNightActive) matterNightSw.setOnOff(matterNightActive);
  }
}
static void matterStartIfNeeded() {
  if (matterStarted || setupMode || !wifiConnected) return;
  if (!matterCommissioningBoot) {
    // Fase 2: on-network, CHIPoBLE spento per lasciare il BLE al pannello.
    Matter.selectNetwork(MATTER_NETWORK_WIFI, true);
  }
  Matter.setVendorName("ACT1033 ESP32 LED Bridge");
  Matter.setProductName("Pannello LED Bridge");
  Matter.setDeviceName("Pannello LED");
  Matter.setSoftwareVersionString(FW_VERSION);
  uint8_t level = (uint8_t)constrain((brightnessVal * 254 + 50) / 100, 1, 254);
  matterPanel.begin(panelOn, level);
  matterPanel.setTagList({MatterTags::Switches::createCustomTag("Pannello LED")});
  matterPanel.onChangeOnOff([](bool state) { matterPendingPower = state ? 1 : 0; return true; });
  matterPanel.onChangeBrightness([](uint8_t lvl) {
    matterPendingBrightness = constrain((lvl * 100 + 127) / 254, 1, 100);
    return true;
  });
  matterTemp.begin(homeData.valid ? homeData.temp : 20.0f);
  matterTemp.setTagList({MatterTags::Switches::createCustomTag("Temperatura casa")});
  matterHum.begin(homeData.valid ? homeData.humidity : 50.0);
  matterHum.setTagList({MatterTags::Switches::createCustomTag("Umidita casa")});
  matterTrainsSw.begin(false);
  matterTrainsSw.setTagList({MatterTags::Switches::createCustomTag("Treni sul pannello")});
  matterTrainsSw.onChange([](bool state) { matterPendingTrains = state ? 1 : 0; return true; });
  matterPauseSw.begin(false);
  matterPauseSw.setTagList({MatterTags::Switches::createCustomTag("Pausa pannello")});
  matterPauseSw.onChange([](bool state) { matterPendingPause = state ? 1 : 0; return true; });
  matterNightSw.begin(false);
  matterNightSw.setTagList({MatterTags::Switches::createCustomTag("Notte pannello")});
  matterNightSw.onChange([](bool state) { matterPendingNight = state ? 1 : 0; return true; });
  Matter.onEvent([](matterEvent_t event, const chip::DeviceLayer::ChipDeviceEvent *) {
    if (event == MATTER_COMMISSIONING_COMPLETE && matterCommissioningBoot)
      matterRebootPending = true;
  });
  if (matterCommissioningBoot) Matter.setBLEMemoryReleaseEnabled(true);
  Matter.begin();
  matterStarted = Matter.isStackStarted();
  if (!matterStarted) {
    Serial.println("[MATTER] avvio stack fallito");
    return;
  }
  matterPairingCode = Matter.getManualPairingCode();
  matterQrUrl = Matter.getOnboardingQRCodeUrl();
  Serial.printf("[MATTER] avviato, abbinato=%s codice=%s\n",
                Matter.isDeviceCommissioned() ? "si" : "no",
                matterPairingCode.c_str());
  Serial.printf("[MATTER] QR: %s\n", matterQrUrl.c_str());
  if (matterCommissioningBoot && Matter.isDeviceCommissioned())
    matterRebootPending = true;  // fabric gia' presente: passa a fase 2
}
#endif

static String statusJson() {
  struct tm t; bool hasTime = localTm(t);
  char timeBuf[40] = "";
  if (hasTime) snprintf(timeBuf, sizeof(timeBuf), "%02d/%02d/%04d %02d:%02d:%02d",
                        t.tm_mday, t.tm_mon+1, t.tm_year+1900, t.tm_hour, t.tm_min, t.tm_sec);
  JsonDocument doc;
  doc["version"] = FW_VERSION;
  doc["setup"] = setupMode;
  doc["wifi"] = wifiConnected;
  doc["ssid"] = wifiConnected ? wifiSsid : "";
  doc["ip"] = setupMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  doc["rssi"] = wifiConnected ? WiFi.RSSI() : 0;
  JsonArray saved = doc["savedNetworks"].to<JsonArray>();
  for (int i = 0; i < knownNetworkCount; i++) saved.add(knownNetworks[i].ssid);
  doc["time"] = timeBuf;
  doc["panelConnected"] = panelConnected;
  doc["panelName"] = panelName;
  doc["panelRssi"] = panelRssi;
  doc["panelType"] = panelType;
  doc["panelError"] = panelError;
  doc["panelSeenCount"] = panelSeenCount;
  doc["panelLastSeenAge"] = ageText(panelLastSeenMs);
  doc["panelLastSeenRssi"] = panelLastSeenRssi;
  doc["panelSeenName"] = panelSeenName;
  doc["panelAddressSuffix"] = panelAddressSuffix;
  JsonObject panel = doc["panel"].to<JsonObject>();
  panel["connected"] = panelConnected;
  panel["name"] = panelName;
  panel["phase"] = panelPhase;
  panel["mtu"] = panelMtu;
  panel["connectCount"] = panelConnectCount;
  panel["disconnectCount"] = panelDisconnectCount;
  panel["lastDurationMs"] = panelLastDurationMs;
  panel["connectedForMs"] = panelConnected && panelConnectedSinceMs
                               ? millis() - panelConnectedSinceMs : 0;
  panel["lastDisconnectReason"] = panelLastDisconnectReason;
  panel["lastDisconnectText"] = panelDisconnectReasonText(panelLastDisconnectReason);
  panel["lastError"] = panelError;
  panel["consecutiveFailures"] = panelConsecutiveFailures;
  panel["retryInSec"] = !panelConnected && panelNextRetryMs &&
                         (int32_t)(panelNextRetryMs - millis()) > 0
                           ? (int)((panelNextRetryMs - millis() + 999) / 1000) : 0;
  panel["firstFramePending"] = panelFirstFramePending;
  JsonObject fr = panel["frame"].to<JsonObject>();
  fr["okCount"] = frameOkCount;
  fr["failCount"] = frameFailCount;
  fr["lastPngBytes"] = lastFramePngBytes;
  fr["lastFrameBytes"] = lastFrameBytes;
  fr["lastWriteOk"] = lastFrameWriteOk;
  fr["lastAck"] = lastFrameAck;
  fr["lastMs"] = lastFrameMs;
  fr["lastAge"] = ageText(lastFrameAtMs);
  fr["lastError"] = lastFrameError;
  panel["discoveryOk"] = panelDiscoveryOk;
  panel["discoveryAttempts"] = panelDiscoveryAttempts;
  panel["discoveryLastError"] = panelDiscoveryLastError;
  panel["discoverySummary"] = panelDiscoverySummary;
  panel["serviceCount"] = panelServiceCount;
  panel["serviceUuids"] = panelServiceUuids;
  panel["characteristicUuids"] = panelCharacteristicUuids;
  panel["bonded"] = panelBonded;
  panel["encrypted"] = panelEncrypted;
  panel["authenticated"] = panelAuthenticated;
  panel["securityKeySize"] = panelSecurityKeySize;
  panel["connIntervalMs"] = panelConnIntervalMs;
  panel["connTimeoutMs"] = panelConnTimeoutMs;
  JsonObject ble = doc["ble"].to<JsonObject>();
  ble["scanning"] = NimBLEDevice::getScan()->isScanning();
  ble["advCount"] = bleAdvCount;
  ble["uniqueRecent"] = bleUniqueRecent;
  ble["lastAdvAge"] = ageText(bleLastAdvMs);
  ble["scanRestarts"] = bleScanRestarts;
  ble["scanEndReason"] = bleScanEndReason;
  ble["goveeCandidates"] = goveeCandidateCount;
  ble["goveeDecoded"] = goveeDecodeOkCount;
  ble["goveeLastName"] = goveeLastName;
  ble["goveeLastRssi"] = goveeLastRssi;
  ble["goveeLastAge"] = ageText(goveeLastSeenMs);
  ble["goveeAddressSuffix"] = goveeAddressSuffix;
  uint32_t nowMs = millis();
  BleDeviceInfo nearby[BLE_DEVICE_CAP];
  int nearbyCount = bleRegistrySnapshot(nearby, nowMs);
  ble["deviceCount"] = (bleLastAdvMs && nowMs - bleLastAdvMs <= BLE_DEVICE_MAX_AGE_MS)
                             ? bleUniqueRecent : 0;
  ble["displayedCount"] = nearbyCount;
  ble["lastAdvAgeSec"] = bleLastAdvMs ? (int)((nowMs - bleLastAdvMs) / 1000) : -1;
  JsonArray devices = ble["devices"].to<JsonArray>();
  for (int i = 0; i < nearbyCount; i++) {
    JsonObject d = devices.add<JsonObject>();
    d["name"] = nearby[i].name;
    d["rssi"] = nearby[i].rssi;
    d["ageSec"] = (int)((nowMs - nearby[i].lastSeenMs) / 1000);
    d["type"] = bleTypeName(nearby[i].type);
    d["addressSuffix"] = nearby[i].addressSuffix;
    if (nearby[i].companyId >= 0) {
      char company[8];
      snprintf(company, sizeof(company), "0x%04X", (unsigned)(nearby[i].companyId & 0xFFFF));
      d["companyId"] = company;
    }
    if (nearby[i].serviceFa01) d["service"] = "FA01";
  }
  doc["panelOn"] = panelOn;
  doc["brightness"] = brightnessVal;
  doc["orientation"] = panelRotated180 ? 180 : 0;
  doc["panelRotated180"] = panelRotated180;
  doc["paused"] = rotationPaused || quickActive;
  doc["quickText"] = quickActive ? quickText : "";
  JsonObject w = doc["weather"].to<JsonObject>();
  w["valid"] = weatherFresh();
  w["temp"] = weather.temp; w["min"] = weather.tempMin; w["max"] = weather.tempMax;
  w["condition"] = weatherLong(weather.code); w["precip"] = weather.precip;
  w["age"] = ageText(weather.fetchedMs); w["error"] = weather.error;
  JsonObject h = doc["home"].to<JsonObject>();
  h["valid"] = homeFresh(); h["name"] = homeData.name;
  h["temp"] = homeData.temp; h["humidity"] = homeData.humidity;
  h["battery"] = homeData.battery; h["rssi"] = homeData.rssi;
  h["batteryScreen"] = batteryScreenVisible(homeData.battery);
  h["age"] = ageText(homeData.seenMs);
  JsonObject tr = doc["trains"].to<JsonObject>();
  tr["window"] = trainsInWindow(); tr["fresh"] = trainsFresh();
  tr["age"] = ageText(trainsFetchedMs); tr["error"] = trainsError;
  {
    CivilDate d; int m; struct tm tt;
    bool known = nowCivil(d, m, tt);
    tr["holidayToday"] = known && isItalianHoliday(d);
    tr["holidayName"] = known && italianHolidayName(d) ? italianHolidayName(d) : "";
    bool tknown = false, ttarget = false;
    tr["nextTransition"] = transitionText(trainRules, tknown, ttarget);
    tr["nextTransitionOn"] = ttarget;
    int refreshSec = known ? trainRefreshSeconds(trainRules, MAX_SCHEDULE_RULES, d, m) : -1;
    tr["monitorPaused"] = refreshSec == 0;
    tr["refreshSec"] = refreshSec;
  }
  JsonObject au = doc["automations"].to<JsonObject>();
  au["timeKnown"] = automationTimeKnown;
  au["panelTimerEnabled"] = panelTimerEnabled;
  au["panelScheduledOn"] = panelScheduledOn;
  au["panelOverride"] = panelOverrideActive;
  {
    bool known = false, target = false;
    au["panelNextTransition"] = transitionText(panelRules, known, target);
    au["panelNextOn"] = target;
  }
  auto addRules = [&](const char *key, const ScheduleRule *rules) {
    JsonArray a = au[key].to<JsonArray>();
    for (int i = 0; i < MAX_SCHEDULE_RULES; i++) {
      JsonObject o = a.add<JsonObject>();
      o["enabled"] = rules[i].enabled;
      o["days"] = rules[i].daysMask;
      char buf[8];
      snprintf(buf, sizeof(buf), "%02d:%02d", rules[i].startMin/60, rules[i].startMin%60);
      o["start"] = buf;
      snprintf(buf, sizeof(buf), "%02d:%02d", rules[i].endMin/60, rules[i].endMin%60);
      o["end"] = buf;
      o["holidayMode"] = rules[i].holidayMode;
      o["excludeHolidays"] = rules[i].holidayMode == HOLIDAY_EXCLUDE;
    }
  };
  addRules("panelRules", panelRules);
  addRules("trainRules", trainRules);
  JsonObject scr = au["screens"].to<JsonObject>();
  scr["dateTime"] = screenToggles.dateTime;
  scr["weather"] = screenToggles.weather;
  scr["homeTemp"] = screenToggles.homeTemp;
  scr["homeHumidity"] = screenToggles.homeHumidity;
  scr["trains"] = screenToggles.trains;
  au["screensFallback"] = !anyScreenEnabled(screenToggles);
  JsonArray arr = tr["list"].to<JsonArray>();
  for (int i = 0; i < trainCount; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["number"] = trains[i].number; o["destination"] = trains[i].destination;
    o["time"] = trains[i].time; o["delay"] = trains[i].delay;
    o["delayKnown"] = trains[i].delayKnown; o["platform"] = trains[i].platform;
    o["cancelled"] = trains[i].cancelled; o["direction"] = trains[i].direction;
  }
#ifdef MATTER_EXPERIMENTAL
  JsonObject mt = doc["matter"].to<JsonObject>();
  mt["started"] = matterStarted;
  mt["commissioningBoot"] = matterCommissioningBoot;
  mt["commissioned"] = matterStarted && Matter.isDeviceCommissioned();
  mt["online"] = matterStarted && Matter.isOnline();
  mt["pairingCode"] = matterPairingCode;
  mt["qrUrl"] = matterQrUrl;
  mt["trainsForce"] = matterTrainsForce;
  mt["night"] = matterNightActive;
  mt["freeHeap"] = ESP.getFreeHeap();
  mt["freePsram"] = ESP.getFreePsram();
#endif
  String out; serializeJson(doc, out);
  return out;
}


#include "ui_page.h"

static const char UPDATE_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pannello LED · Aggiorna firmware</title><style>
*{box-sizing:border-box}
body{font-family:system-ui,-apple-system,"Segoe UI",sans-serif;color:#17233b;margin:0;padding:18px 14px 28px;
background:linear-gradient(160deg,#e3eefb 0%,#eef6f3 55%,#fdf3e3 100%);min-height:100vh}
main{max-width:720px;margin:auto}
section{background:rgba(255,255,255,.94);border:1px solid #d7e3f0;border-radius:20px;
padding:18px;margin:14px 0;box-shadow:0 6px 24px rgba(23,50,90,.08)}
h1{font-size:30px;margin:8px 0;letter-spacing:-.02em}
h2{font-size:20px;margin:0 0 12px;padding-left:10px;border-left:5px solid #0f766e}
.muted{color:#40536e}.ok{color:#067647;font-weight:700}.bad{color:#b42318;font-weight:700}
a{color:#175cd3;font-weight:600}
button{font-size:17px;padding:12px 16px;border-radius:12px;border:0;background:#0f766e;color:#fff;
font-weight:700;margin:6px 6px 6px 0;cursor:pointer;min-height:48px}
button.alt{background:#fff;color:#173a5e;border:1.5px solid #a9c0d8}
button:disabled{opacity:.45;cursor:not-allowed}
:focus-visible{outline:3px solid #2563eb;outline-offset:2px}
.file{display:block;background:#f4f8fc;border:2px dashed #a9c0d8;border-radius:14px;padding:16px;margin:14px 0;cursor:pointer}
.file input{display:block;width:100%;margin-top:10px;color:#17233b;font-size:16px}
.warn{background:#fffaeb;border:1.5px solid #dc6803;border-radius:14px;padding:13px;color:#7a2e0e;line-height:1.45}
.progressOuter{height:28px;background:#e4eaf2;border-radius:999px;overflow:hidden;margin:14px 0 8px;border:1px solid #c9d8ea}
#progressBar{height:100%;width:0%;background:#0f766e;transition:width .25s ease}
#progressBar.done{background:#12b76a}#progressBar.error{background:#f04438}
#phase{font-size:19px;font-weight:700}#detail{color:#40536e;min-height:24px}
.manual{display:none;margin-top:14px}.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
@media(max-width:520px){body{padding:12px 10px 24px}section{padding:15px}button{width:100%;margin-right:0}}
</style></head><body><main>
<p><a href="/">← Torna alla pagina principale</a></p>
<h1>Pannello LED</h1>
<p class="muted">Firmware attuale: <b id="currentVersion">caricamento…</b></p>
<section>
<h2>Aggiorna firmware</h2>
<p>Scegli il file firmware <b>.bin</b> per questa scheda ESP32-S3. Non caricare il file factory da questa pagina: per l’aggiornamento serve il file <b>OTA</b>.</p>
<label class="file"><b>File firmware</b>
<input id="firmware" type="file" accept=".bin,application/octet-stream">
<span id="fileInfo" class="muted">Nessun file scelto.</span></label>
<div class="warn"><b>Non spegnere la scheda e non chiudere questa pagina</b> durante caricamento, scrittura e riavvio. Al termine la scheda si riavvia da sola e questa pagina attende che torni online.</div>
<div class="progressOuter"><div id="progressBar" role="progressbar" aria-label="Avanzamento aggiornamento" aria-valuemin="0" aria-valuemax="100" aria-valuenow="0"></div></div>
<div id="phase" aria-live="polite">In attesa del file</div>
<div id="detail" aria-live="polite">Scegli il file .bin per abilitare l’aggiornamento.</div>
<div class="row"><button id="updateButton" type="button" disabled>Aggiorna firmware</button>
<a id="manualLink" class="manual" href="http://pannelloled.local/">Apri pannelloled.local</a></div>
</section>
</main><script>
const MIN_SIZE=100000,MAX_SIZE=3145728;
const fileInput=document.getElementById('firmware'),fileInfo=document.getElementById('fileInfo');
const button=document.getElementById('updateButton'),bar=document.getElementById('progressBar');
const phase=document.getElementById('phase'),detail=document.getElementById('detail');
const manualLink=document.getElementById('manualLink');
let busy=false,uploadComplete=false,pollTimer=null;
function mb(n){return (n/1048576).toFixed(2).replace('.',',')+' MB'}
function setProgress(pct,phaseText,detailText,state){
 pct=Math.max(0,Math.min(100,Math.round(pct)));
 bar.style.width=pct+'%';bar.setAttribute('aria-valuenow',pct);
 bar.className=state||'';phase.textContent=phaseText;detail.textContent=detailText;
}
function selectedFile(){return fileInput.files&&fileInput.files[0]}
function validateFile(){
 const f=selectedFile();manualLink.style.display='none';
 if(!f){fileInfo.textContent='Nessun file scelto.';button.disabled=true;
  setProgress(0,'In attesa del file','Scegli il file .bin per abilitare l’aggiornamento.');return false}
 fileInfo.textContent=f.name+' · '+mb(f.size);
 if(!/\.bin$/i.test(f.name)){button.disabled=true;
  setProgress(0,'File non valido','Il file deve avere estensione .bin.','error');return false}
 if(f.size<MIN_SIZE||f.size>MAX_SIZE){button.disabled=true;
  setProgress(0,'Dimensione non valida','Il firmware OTA deve essere tra '+mb(MIN_SIZE)+' e '+mb(MAX_SIZE)+'. Controlla di non aver scelto il file factory.','error');return false}
 button.disabled=busy;
 setProgress(0,'Pronto per aggiornare','Premi Aggiorna firmware. La scheda si riavvierà automaticamente alla fine.');
 return true;
}
fileInput.addEventListener('change',validateFile);
window.addEventListener('beforeunload',e=>{if(busy){e.preventDefault();e.returnValue=''}});
async function loadVersion(){
 try{let r=await fetch('/api/status?ts='+Date.now(),{cache:'no-store'});
  let s=await r.json();document.getElementById('currentVersion').textContent=s.version||'non disponibile';
 }catch(e){document.getElementById('currentVersion').textContent='non disponibile'}
}
function fail(message){
 busy=false;fileInput.disabled=false;button.disabled=!validateFile();
 setProgress(100,'Aggiornamento non riuscito',message+' Puoi correggere il file e riprovare.','error');
}
function successReturn(version){
 if(pollTimer)clearTimeout(pollTimer);
 let seconds=3;manualLink.style.display='inline';
 setProgress(100,'Aggiornamento completato',
  'La scheda è tornata online'+(version?' con firmware '+version:'')+'. Torno alla pagina principale tra '+seconds+' secondi…','done');
 let timer=setInterval(()=>{seconds--;
  if(seconds>0){detail.textContent='La scheda è tornata online'+(version?' con firmware '+version:'')+'. Torno alla pagina principale tra '+seconds+' secondi…'}
  else{clearInterval(timer);busy=false;location.assign('http://pannelloled.local/')}
 },1000);
}
async function fetchWithTimeout(url,options,timeout){
 const controller=new AbortController();const timer=setTimeout(()=>controller.abort(),timeout);
 try{return await fetch(url,Object.assign({},options||{},{signal:controller.signal,cache:'no-store'}))}
 finally{clearTimeout(timer)}
}
async function pollOnce(){
 try{
  let r=await fetchWithTimeout('/api/status?ts='+Date.now(),{},2500);
  if(r.status===401){location.assign('/login');return true}
  if(r.ok){let s=await r.json();successReturn(s.version);return true}
 }catch(e){}
 if(location.hostname!=='pannelloled.local'){
  try{
   await fetchWithTimeout('http://pannelloled.local/api/status?ts='+Date.now(),{mode:'no-cors'},2500);
   successReturn('');return true;
  }catch(e){}
 }
 return false;
}
function waitForReturn(uncertain){
 busy=true;fileInput.disabled=true;button.disabled=true;
 setProgress(100,uncertain?'Attesa conferma':'Riavvio in corso',
  uncertain?'Il caricamento è arrivato al 100%, ma la conferma si è interrotta. Attendo che la scheda torni online: non spegnerla.':
  'Aggiornamento completato. La scheda si sta riavviando: non spegnerla e non chiudere questa pagina.','done');
 const started=Date.now();
 async function poll(){
  if(Date.now()-started<5000){pollTimer=setTimeout(poll,1000);return}
  setProgress(100,'Attesa ritorno online',
   'La scheda si è riavviata e si sta ricollegando alla rete Wi-Fi. Attendo la risposta…','done');
  if(await pollOnce())return;
  if(Date.now()-started>120000){
   manualLink.style.display='inline';
   setProgress(100,'Attesa ritorno online',
    'La scheda non risponde ancora da questa pagina. Controlla di essere collegato alla stessa rete Wi-Fi, poi apri pannelloled.local con il link qui sotto. Continuo comunque a controllare.','done');
   pollTimer=setTimeout(poll,5000);
  }else pollTimer=setTimeout(poll,2000);
 }
 poll();
}
button.addEventListener('click',()=>{
 if(busy||!validateFile())return;
 const f=selectedFile();busy=true;uploadComplete=false;
 fileInput.disabled=true;button.disabled=true;manualLink.style.display='none';
 setProgress(0,'Caricamento','Invio di '+f.name+' alla scheda…');
 const xhr=new XMLHttpRequest();const form=new FormData();form.append('firmware',f,f.name);
 xhr.open('POST','/update');xhr.timeout=180000;
 xhr.upload.onprogress=e=>{
  if(!e.lengthComputable)return;
  let pct=e.loaded/e.total*100;
  if(pct>=100){uploadComplete=true;
   setProgress(100,'Scrittura e verifica sulla scheda','File ricevuto: la scheda sta scrivendo e verificando il firmware. Non spegnerla.')}
  else setProgress(pct,'Caricamento','Caricati '+mb(e.loaded)+' di '+mb(e.total)+' ('+Math.round(pct)+'%).');
 };
 xhr.onload=()=>{
  let data=null;try{data=JSON.parse(xhr.responseText)}catch(e){}
  if(xhr.status>=200&&xhr.status<300&&data&&data.ok){
   setProgress(100,'Aggiornamento completato','Firmware scritto e verificato. Ora la scheda si riavvia.','done');
   waitForReturn(false);
  }else{
   fail((data&&data.error)||('La scheda ha risposto con errore HTTP '+xhr.status+'.'));
  }
 };
 xhr.onerror=()=>{
  if(uploadComplete)waitForReturn(true);
  else fail('Connessione interrotta durante il caricamento.');
 };
 xhr.ontimeout=()=>{
  if(uploadComplete)waitForReturn(true);
  else fail('Tempo scaduto durante il caricamento.');
 };
 xhr.send(form);
});
loadVersion();validateFile();
</script></body></html>)HTML";

static bool otaFileValid = false;
static size_t otaBytes = 0;
static String otaError;
static const size_t OTA_MIN_SIZE = 100000;
static const size_t OTA_MAX_SIZE = 3145728;


// ---------- sicurezza accesso web ----------
static const uint32_t AUTH_SESSION_MS = 7UL*24UL*60UL*60UL*1000UL;
static const int AUTH_HASH_ITERATIONS = 20000;
static bool authConfigured=false;
static uint8_t authSalt[16]={0};
static uint8_t authHash[32]={0};
static uint32_t authFailures=0;
static uint32_t authLockedUntilMs=0;
struct AuthSession{uint8_t tokenHash[32];uint32_t expiresMs;bool used;};
static AuthSession authSessions[8]={};
static String authHex(const uint8_t*d,size_t n){static const char*h="0123456789abcdef";String o;o.reserve(n*2);for(size_t i=0;i<n;i++){o+=h[d[i]>>4];o+=h[d[i]&15];}return o;}
static bool authFromHex(const String&s,uint8_t*d,size_t n){if(s.length()!=n*2)return false;auto v=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;};for(size_t i=0;i<n;i++){int a=v(s[i*2]),b=v(s[i*2+1]);if(a<0||b<0)return false;d[i]=(a<<4)|b;}return true;}
static void authSha256(const uint8_t*d,size_t n,uint8_t out[32]){SHA256Builder h;h.begin();h.add(d,n);h.calculate();h.getBytes(out);}
static void authDerive(const String&password,const uint8_t salt[16],uint8_t out[32]){
  SHA256Builder h;h.begin();h.add(salt,16);h.add((const uint8_t*)password.c_str(),password.length());h.calculate();h.getBytes(out);
  for(int i=1;i<AUTH_HASH_ITERATIONS;i++){uint8_t buf[48];memcpy(buf,out,32);memcpy(buf+32,salt,16);authSha256(buf,sizeof(buf),out);}
}
static void authLoad(){
  prefs.begin("bridge",true);
  String salt=prefs.getString("authSalt",""),hash=prefs.getString("authHash","");
  prefs.end();
  authConfigured=authFromHex(salt,authSalt,16)&&authFromHex(hash,authHash,32);
}
static bool authSavePassword(const String&password){
  if(!authPasswordValid(password.length()))return false;
  esp_fill_random(authSalt,sizeof(authSalt));
  authDerive(password,authSalt,authHash);
  prefs.begin("bridge",false);
  prefs.putString("authSalt",authHex(authSalt,16));
  prefs.putString("authHash",authHex(authHash,32));
  prefs.end();authConfigured=true;authFailures=0;authLockedUntilMs=0;return true;
}
static bool authVerifyPassword(const String&password){
  if(!authConfigured||!authPasswordValid(password.length()))return false;
  uint8_t candidate[32];authDerive(password,authSalt,candidate);
  return authConstantEqual(candidate,authHash,32);
}
static String authCookieToken(){
  String cookie=server.header("Cookie");int pos=cookie.indexOf("pl_session=");
  if(pos<0)return "";pos+=11;int end=cookie.indexOf(';',pos);
  String token=end<0?cookie.substring(pos):cookie.substring(pos,end);token.trim();return token;
}
static int authSessionIndex(){
  String token=authCookieToken();if(token.length()!=64)return -1;
  uint8_t raw[32],hash[32];if(!authFromHex(token,raw,32))return -1;authSha256(raw,32,hash);
  uint32_t now=millis();
  for(int i=0;i<8;i++)if(authSessions[i].used&&authSessionValid(now,authSessions[i].expiresMs)&&authConstantEqual(hash,authSessions[i].tokenHash,32))return i;
  return -1;
}
static bool authIsLoggedIn(){return authConfigured&&authSessionIndex()>=0;}
static String authCreateSession(){
  uint8_t raw[32];esp_fill_random(raw,sizeof(raw));
  int slot=0;uint32_t oldest=UINT32_MAX;
  for(int i=0;i<8;i++){if(!authSessions[i].used||!authSessionValid(millis(),authSessions[i].expiresMs)){slot=i;break;}if((int32_t)(authSessions[i].expiresMs-oldest)<0){oldest=authSessions[i].expiresMs;slot=i;}}
  authSha256(raw,32,authSessions[slot].tokenHash);
  authSessions[slot].expiresMs=millis()+AUTH_SESSION_MS;authSessions[slot].used=true;
  return authHex(raw,32);
}
static void authSetSessionCookie(const String&token){
  server.sendHeader("Set-Cookie","pl_session="+token+"; Path=/; Max-Age=604800; HttpOnly; SameSite=Strict");
}
static void authClearCookie(){server.sendHeader("Set-Cookie","pl_session=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");}
static bool authSameOrigin(){
  String origin=server.header("Origin");if(!origin.length())return true;
  String host=server.header("Host");
  return origin=="http://"+host||origin=="https://"+host;
}
static bool authRequire(bool api=false){
  if(authIsLoggedIn()&&(api||server.method()!=HTTP_POST||authSameOrigin()))return true;
  if(api||server.method()==HTTP_POST){server.sendHeader("Cache-Control","no-store");server.send(401,"application/json","{\"ok\":false,\"error\":\"Accesso richiesto\",\"login\":\"/login\"}");}
  else{server.sendHeader("Location","/login",true);server.sendHeader("Cache-Control","no-store");server.send(302,"text/plain","");}
  return false;
}
static bool authRegisterFailure(){
  authFailures++;uint32_t lock=authLockoutMs(authFailures);
  if(lock)authLockedUntilMs=millis()+lock;
  return lock>0;
}
static void authSendJson(bool ok,const String&error="",int code=200){
  JsonDocument doc;doc["ok"]=ok;if(error.length())doc["error"]=error;
  String out;serializeJson(doc,out);server.sendHeader("Cache-Control","no-store");server.send(code,"application/json",out);
}
static const char LOGIN_HTML[] PROGMEM = R"LOGIN(
<!doctype html><html lang="it"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#eef3f7"><title>Pannello LED · Accesso</title><link rel="manifest" href="/manifest.webmanifest"><link rel="icon" href="/icon.webp">
<style>*{box-sizing:border-box}body{margin:0;min-height:100dvh;display:grid;place-items:center;padding:18px;background:#eef3f7;color:#14202e;font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}.card{width:min(430px,100%);background:#fff;border:1px solid #dde6ee;border-radius:22px;padding:28px;box-shadow:0 12px 36px rgba(20,32,46,.12);text-align:center}img{width:92px;height:92px;border-radius:22px;object-fit:cover}h1{margin:14px 0 6px;font-size:28px}p{color:#5c6b7a;line-height:1.45}label{display:block;text-align:left;font-weight:700;margin:16px 0 7px}input{width:100%;min-height:54px;border:1.5px solid #c6d3df;border-radius:13px;padding:12px;font:inherit;font-size:16px}button{width:100%;min-height:56px;margin-top:18px;border:0;border-radius:13px;background:#0b7a6e;color:#fff;font:inherit;font-weight:800;cursor:pointer}.err{display:none;background:#fdeceb;color:#b42318;border-radius:12px;padding:12px;margin-top:14px;font-weight:650}.hint{font-size:13px}@media(max-width:480px){.card{padding:22px 18px}}</style></head>
<body><main class="card"><img src="/icon.webp" alt="Icona Pannello LED"><h1 id="title">Pannello LED</h1><p id="intro">Inserisci la password per accedere.</p>
<form id="form"><label for="password" id="lab1">Password</label><input id="password" type="password" autocomplete="current-password" minlength="8" maxlength="128" required autofocus>
<div id="confirmBox" style="display:none"><label for="confirm">Ripeti la nuova password</label><input id="confirm" type="password" autocomplete="new-password" minlength="8" maxlength="128"></div>
<button id="submit" type="submit">Accedi</button><div class="err" id="error" role="alert"></div></form>
<p class="hint" id="hint">La sessione resta attiva 7 giorni su questo dispositivo.</p></main>
<script>
let setup=false;const $=s=>document.querySelector(s);
async function init(){try{let r=await fetch('/api/auth-state',{cache:'no-store'});let s=await r.json();setup=!s.configured;
if(setup){$('#title').textContent='Primo accesso';$('#intro').textContent='Crea la password che proteggerà pagina, comandi e aggiornamenti.';$('#lab1').textContent='Nuova password, almeno 8 caratteri';$('#password').autocomplete='new-password';$('#confirmBox').style.display='';$('#confirm').required=true;$('#submit').textContent='Crea password e accedi';$('#hint').textContent='Conservala: senza password servirà il recupero fisico con tre riavvii rapidi.'}
if(s.authenticated)location.replace('/');}catch(e){}}
$('#form').onsubmit=async e=>{e.preventDefault();let err=$('#error');err.style.display='none';
if(setup&&$('#password').value!==$('#confirm').value){err.textContent='Le due password non coincidono.';err.style.display='';return}
let body='password='+encodeURIComponent($('#password').value);
let r=await fetch(setup?'/setup-password':'/login',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});
let j={};try{j=await r.json()}catch(x){}
if(r.ok&&j.ok)location.replace('/');else{err.textContent=j.error||'Accesso non riuscito.';err.style.display='';$('#password').select()}};
init();
</script></body></html>)LOGIN";
static void authBootRecoveryCheck(){
  prefs.begin("bridge",false);
  bool intentional=prefs.getBool("authIntentional",false);
  uint8_t previous=prefs.getUChar("authBootCount",0);
  AuthBootDecision decision=authBootDecision(previous,intentional);
  prefs.putBool("authIntentional",false);
  if(decision.resetPassword){
    prefs.remove("authSalt");prefs.remove("authHash");prefs.putUChar("authBootCount",0);
    Serial.println("[AUTH] recupero fisico: password cancellata, impostazioni conservate");
  }else{
    prefs.putUChar("authBootCount",decision.nextCounter);
    authBootCounterPending=decision.nextCounter>0;
  }
  prefs.end();
}
static void authBootStableTick(){
  if(authBootCounterPending&&authBootStable(millis()-bootMs)){
    prefs.begin("bridge",false);prefs.putUChar("authBootCount",0);prefs.end();
    authBootCounterPending=false;
  }
}

static void setupWeb() {
  static const char *headers[]={"Cookie","Origin","Host"};
  server.collectHeaders(headers,3);
  server.on("/login",HTTP_GET,[](){
    if(authIsLoggedIn()){server.sendHeader("Location","/",true);server.send(302,"text/plain","");return;}
    server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html",LOGIN_HTML);
  });
  server.on("/api/auth-state",HTTP_GET,[](){
    JsonDocument doc;doc["configured"]=authConfigured;doc["authenticated"]=authIsLoggedIn();
    String out;serializeJson(doc,out);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",out);
  });
  server.on("/setup-password",HTTP_POST,[](){
    if(!authSameOrigin()){authSendJson(false,"Richiesta non valida.",403);return;}
    if(authConfigured){authSendJson(false,"Password già impostata.",409);return;}
    String password=server.arg("password");
    if(!authPasswordValid(password.length())){authSendJson(false,"La password deve avere almeno 8 caratteri.",400);return;}
    if(!authSavePassword(password)){authSendJson(false,"Password non salvata.",500);return;}
    authSetSessionCookie(authCreateSession());authSendJson(true);
  });
  server.on("/login",HTTP_POST,[](){
    if(!authSameOrigin()){authSendJson(false,"Richiesta non valida.",403);return;}
    if(!authConfigured){authSendJson(false,"Prima imposta la password.",409);return;}
    uint32_t now=millis();
    if(authLocked(now,authLockedUntilMs)){
      uint32_t sec=(authLockedUntilMs-now+999)/1000;
      server.sendHeader("Retry-After",String(sec));
      authSendJson(false,"Troppi tentativi. Riprova tra "+String(sec)+" secondi.",429);return;
    }
    if(!authVerifyPassword(server.arg("password"))){
      bool locked=authRegisterFailure();
      delay(350);
      if(locked){uint32_t sec=(authLockedUntilMs-millis()+999)/1000;server.sendHeader("Retry-After",String(sec));authSendJson(false,"Troppi tentativi. Riprova tra "+String(sec)+" secondi.",429);}
      else authSendJson(false,"Password non corretta.",401);
      return;
    }
    authFailures=0;authLockedUntilMs=0;
    authSetSessionCookie(authCreateSession());authSendJson(true);
  });
  server.on("/logout",HTTP_POST,[](){
    if(!authRequire(true))return;
    int i=authSessionIndex();if(i>=0)authSessions[i].used=false;
    authClearCookie();authSendJson(true);
  });
  server.on("/logout-all",HTTP_POST,[](){
    if(!authRequire(true))return;
    for(auto &session:authSessions)session.used=false;
    authClearCookie();authSendJson(true);
  });
  server.on("/change-password",HTTP_POST,[](){
    if(!authRequire(true))return;
    String current=server.arg("current"),next=server.arg("next");
    uint32_t nowMs=millis();
    if(authLocked(nowMs,authLockedUntilMs)){uint32_t sec=(authLockedUntilMs-nowMs+999)/1000;server.sendHeader("Retry-After",String(sec));authSendJson(false,"Troppi tentativi. Riprova tra "+String(sec)+" secondi.",429);return;}
    if(!authVerifyPassword(current)){authRegisterFailure();delay(350);authSendJson(false,"Password attuale non corretta.",401);return;}
    if(!authPasswordValid(next.length())){authSendJson(false,"La nuova password deve avere almeno 8 caratteri.",400);return;}
    int keep=authSessionIndex();
    if(!authSavePassword(next)){authSendJson(false,"Password non salvata.",500);return;}
    for(int i=0;i<8;i++)if(i!=keep)authSessions[i].used=false;
    authFailures=0;authLockedUntilMs=0;
    authSendJson(true);
  });
  server.on("/", HTTP_GET, []() { if(!authRequire())return; server.sendHeader("Cache-Control", "no-store"); server.send_P(200, "text/html", PAGE_HTML); });
  server.on("/manifest.webmanifest", HTTP_GET, []() { server.send_P(200, "application/manifest+json", MANIFEST_JSON); });
  server.on("/icon.webp", HTTP_GET, []() { server.sendHeader("Cache-Control", "public, max-age=86400"); server.send_P(200, "image/webp", (const char *)ICON_WEBP, ICON_WEBP_LEN); });
  server.on("/reboot", HTTP_POST, []() { if(!authRequire(true))return; server.send(200, "application/json", "{\"ok\":true}"); delay(500); intentionalRestart(); });
  server.on("/api/status", HTTP_GET, []() { if(!authRequire(true))return; server.send(200, "application/json", statusJson()); });
  server.on("/api/wifi-scan", HTTP_GET, []() { if(!authRequire(true))return;
    bool force = server.arg("refresh") == "1";
    pollWifiScan();
    requestWifiScan(force);
    pollWifiScan();
    uint32_t now = millis();
    JsonDocument doc;
    doc["scanning"] = wifiScanIsRunning();
    doc["state"] = wifiScanPhaseName();
    doc["elapsedSec"] = wifiScanIsRunning()
        ? (now - wifiScanState.startedMs) / 1000 : 0;
    doc["retry"] = wifiScanState.retries;
    doc["error"] = wifiScanError;
    doc["cached"] = wifiScanCacheMs != 0;
    doc["cacheAgeSec"] = wifiScanCacheMs ? (now - wifiScanCacheMs) / 1000 : -1;
    doc["cacheFresh"] = wifiScanCacheFresh(wifiScanCacheMs, now);
    JsonArray arr = doc["networks"].to<JsonArray>();
    // Cache restituita anche durante aggiornamento/errore: la pagina non
    // perde un elenco gia' valido mentre la nuova scansione e' in corso.
    for (auto &n : wifiScanCache) {
      JsonObject o = arr.add<JsonObject>();
      o["ssid"] = String(n.ssid.c_str());
      o["rssi"] = n.rssi;
      o["channel"] = n.channel;
      o["secure"] = n.secure;
    }
    String out; serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", out);
  });
  server.on("/wifi", HTTP_POST, []() { if(!authRequire(true))return;
    String ssid = server.arg("ssid");
    String pass = server.arg("password");
    // Niente trim: spazi e caratteri speciali possono far parte dell'SSID.
    if (!ssid.length() || ssid.length() > 32) {
      server.send(400, "text/plain", "Nome rete mancante o troppo lungo (max 32 byte)");
      return;
    }
    if (pass.length() > 63) {
      server.send(400, "text/plain", "Password troppo lunga (max 63 caratteri)");
      return;
    }
    if (!addOrUpdateKnownNetwork(ssid, pass)) {
      server.send(400, "text/plain", "Rete non salvabile");
      return;
    }
    String page = "<meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
      "<p>Rete <b>" + htmlEscape(ssid) + "</b> salvata. La scheda si riavvia e prova a collegarsi. "
      "Poi apri <b>pannelloled.local</b>. Se la password è sbagliata o la rete non è raggiungibile, "
      "ricomparirà <b>PannelloLED-Setup</b> senza cancellare le reti salvate.</p>";
    server.send(200, "text/html", page);
    delay(800);
    intentionalRestart();
  });
  server.on("/wifi-delete", HTTP_POST, []() { if(!authRequire(true))return;
    bool restart = false;
    if (server.arg("all") == "1") {
      knownNetworkCount = 0;
      saveKnownNetworks();
      restart = true;
    } else {
      int index = server.arg("index").toInt();
      if (index < 0 || index >= knownNetworkCount) {
        server.send(400, "application/json", "{\"ok\":false}");
        return;
      }
      restart = wifiConnected && knownNetworks[index].ssid == wifiSsid;
      deleteKnownNetwork(index);
    }
    server.send(200, "application/json", "{\"ok\":true}");
    if (restart) { delay(500); intentionalRestart(); }
  });
  server.on("/text", HTTP_POST, []() { if(!authRequire(true))return;
    String requested = server.arg("text");
    requested.trim();
    if (!requested.length()) {
      server.send(400, "application/json",
                  "{\"ok\":false,\"error\":\"testo vuoto: nessun invio\"}");
      return;
    }
    quickText = requested;
    if (!panelOn) manualPanelPower(true);  // override fino a prossima transizione
    quickActive = true;
    rotationPaused = false;
    quickOffset = 0;
    if (quickActive && panelConnected && panelOn) { screenQuick(0); sendFramebuffer(); }
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/brightness", HTTP_POST, []() { if(!authRequire(true))return;
    brightnessVal = constrain(server.arg("value").toInt(), 1, 100);
    prefs.begin("bridge", false); prefs.putInt("bright", brightnessVal); prefs.end();
    if (panelConnected) sendPanelCommand({5,0,4,0x80,(uint8_t)brightnessVal});
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/orientation", HTTP_POST, []() { if(!authRequire(true))return;
    int degrees = server.arg("degrees").toInt();
    if (!orientationDegreesValid(degrees)) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"orientamento non valido\"}");
      return;
    }
    panelRotated180 = degrees == 180;
    prefs.begin("bridge", false); prefs.putBool("rot180", panelRotated180); prefs.end();
    if (quickActive && panelConnected && panelOn) { screenQuick(quickOffset); sendFramebuffer(); }
    else forceRedraw();
    server.send(200, "application/json", panelRotated180 ? "{\"ok\":true,\"orientation\":180}" : "{\"ok\":true,\"orientation\":0}");
  });
  server.on("/power", HTTP_POST, []() { if(!authRequire(true))return;
    manualPanelPower(server.arg("on") != "0");
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/automations", HTTP_POST, []() { if(!authRequire(true))return;
    auto parseTime = [](const String &v, int &mins) {
      int hh = 0, mm = 0;
      if (!parseTimeCell(v, hh, mm)) return false;
      mins = hh * 60 + mm; return true;
    };
    ScheduleRule newPanel[MAX_SCHEDULE_RULES], newTrain[MAX_SCHEDULE_RULES];
    bool newTimer = server.arg("panelTimerEnabled") == "1";
    String error;
    for (int i = 0; i < MAX_SCHEDULE_RULES && !error.length(); i++) {
      for (int kind = 0; kind < 2; kind++) {
        String prefix = (kind == 0 ? "p" : "t") + String(i);
        ScheduleRule r;
        r.enabled = server.arg(prefix + "enabled") == "1";
        r.daysMask = constrain(server.arg(prefix + "days").toInt(), 0, 127);
        int sm = 0, em = 0;
        if (!parseTime(server.arg(prefix + "start"), sm) ||
            !parseTime(server.arg(prefix + "end"), em)) {
          error = "Orario non valido nella regola " + String(i + 1) +
                  (kind == 0 ? " pannello." : " treni.");
          break;
        }
        r.startMin = sm; r.endMin = em;
        r.holidayMode = constrain(server.arg(prefix + "hol").toInt(), 0, 2);
        if (r.enabled && r.daysMask == 0)
          error = "Regola " + String(i + 1) + ": scegli almeno un giorno.";
        else if (r.enabled && r.startMin == r.endMin)
          error = "Regola " + String(i + 1) + ": inizio e fine devono differire.";
        if (kind == 0) newPanel[i] = r; else newTrain[i] = r;
      }
    }
    if (!error.length() && newTimer) {
      bool any = false;
      for (auto &r : newPanel) if (r.enabled) any = true;
      if (!any) error = "Temporizzatore attivo ma nessuna regola pannello abilitata.";
    }
    if (error.length()) {
      JsonDocument doc; doc["ok"] = false; doc["error"] = error;
      String out; serializeJson(doc, out);
      server.send(400, "application/json", out);
      return;
    }
    panelTimerEnabled = newTimer;
    screenToggles.dateTime = server.arg("scrDateTime") == "1";
    screenToggles.weather = server.arg("scrWeather") == "1";
    screenToggles.homeTemp = server.arg("scrHomeTemp") == "1";
    screenToggles.homeHumidity = server.arg("scrHomeHumidity") == "1";
    screenToggles.trains = server.arg("scrTrains") == "1";
    for (int i = 0; i < MAX_SCHEDULE_RULES; i++) {
      panelRules[i] = newPanel[i]; trainRules[i] = newTrain[i];
    }
    panelOverrideActive = false;
    saveAutomations();
    automationTick(true);
    forceRedraw();
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/pause", HTTP_POST, []() { if(!authRequire(true))return;
    rotationPaused = true;
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/resume", HTTP_POST, []() { if(!authRequire(true))return;
    rotationPaused = false;
    quickActive = false;
    forceRedraw();
    server.send(200, "application/json", "{\"ok\":true}");
  });
#ifdef MATTER_EXPERIMENTAL
  server.on("/matter-reset", HTTP_POST, []() { if(!authRequire(true))return;
    prefs.begin("bridge", false); prefs.putBool("matterDone", false); prefs.end();
    if (matterStarted) Matter.decommission();
    server.send(200, "application/json", "{\"ok\":true}");
    delay(800);
    intentionalRestart();
  });
#endif
  server.on("/reset-wifi", HTTP_POST, []() { if(!authRequire(true))return;
    knownNetworkCount = 0;
    saveKnownNetworks();
    server.send(200, "application/json", "{\"ok\":true}");
    delay(500);
    intentionalRestart();
  });
  server.on("/update", HTTP_GET, []() { if(!authRequire())return;
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", UPDATE_HTML);
  });
  server.on("/update", HTTP_POST, []() { if(!authRequire(true))return;
    bool ok = otaFileValid && otaError.length() == 0 && !Update.hasError() && Update.isFinished();
    if (!ok && otaError.length() == 0) otaError = "Nessun file firmware valido ricevuto.";
    JsonDocument doc;
    doc["ok"] = ok;
    doc["error"] = ok ? "" : otaError;
    doc["bytes"] = otaBytes;
    doc["version"] = FW_VERSION;
    doc["reboot"] = ok;
    String out; serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(ok ? 200 : 400, "application/json", out);
    if (ok) {
      delay(1200);
      intentionalRestart();
    } else {
      rotationPaused = false;
      forceRedraw();
    }
  }, []() {
    HTTPUpload &up = server.upload();
    if (up.status == UPLOAD_FILE_START) {
      if(!authIsLoggedIn()||!authSameOrigin()){otaFileValid=false;otaBytes=0;otaError="Accesso richiesto.";return;}
      rotationPaused = true;
      otaFileValid = false;
      otaBytes = 0;
      otaError = "";
      String filename = up.filename;
      filename.toLowerCase();
      if (!filename.endsWith(".bin")) {
        otaError = "Il file deve avere estensione .bin.";
      } else if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        otaError = String("Impossibile iniziare l'aggiornamento: ") + Update.errorString();
      } else {
        otaFileValid = true;
      }
      Serial.printf("[OTA] inizio %s\n", up.filename.c_str());
    } else if (up.status == UPLOAD_FILE_WRITE) {
      if (!otaFileValid || otaError.length()) return;
      if (otaBytes + up.currentSize > OTA_MAX_SIZE) {
        otaError = "File troppo grande per lo slot OTA (max 3 MB). Controlla di non aver caricato il file factory.";
        Update.abort();
        return;
      }
      size_t written = Update.write(up.buf, up.currentSize);
      otaBytes += written;
      if (written != up.currentSize) {
        otaError = String("Scrittura firmware non riuscita: ") + Update.errorString();
        Update.abort();
      }
    } else if (up.status == UPLOAD_FILE_END) {
      if (!otaFileValid || otaError.length()) return;
      if (otaBytes < OTA_MIN_SIZE) {
        otaError = "File firmware troppo piccolo o incompleto.";
        Update.abort();
        return;
      }
      if (!Update.end(true)) {
        otaError = String("Verifica firmware non riuscita: ") + Update.errorString();
      } else {
        Serial.printf("[OTA] completato %u byte, riavvio\n", (unsigned)otaBytes);
      }
    } else if (up.status == UPLOAD_FILE_ABORTED) {
      if (otaError.length() == 0) otaError = "Caricamento interrotto.";
      if (otaFileValid) Update.abort();
    }
  });
  server.onNotFound([]() {
    if (setupMode) {
      server.sendHeader("Location", authIsLoggedIn()?"http://192.168.4.1/":"http://192.168.4.1/login", true);
      server.send(302, "text/plain", "");
    } else {
      server.send(404, "text/plain", "Non trovato");
    }
  });
  server.begin();
}

// ---------- avvio ----------
static void startSetupAp() {
  setupMode = true;
  wifiConnected = false;
  WiFi.mode(WIFI_AP_STA);  // AP configurazione + scansione reti contemporanea
  WiFi.setSleep(false);
  WiFi.softAP("PannelloLED-Setup");
  dnsServer.start(53, "*", WiFi.softAPIP());
  Serial.println("[WIFI] AP PannelloLED-Setup, apri http://192.168.4.1");
  // Se la scansione d'avvio ha gia' prodotto una cache fresca, la pagina la
  // mostra subito; altrimenti la ricerca parte prima ancora del primo poll.
  requestWifiScan(false);
}
void setup() {
  Serial.begin(115200);
  delay(300);
  bootMs = millis();
  Serial.printf("\nPannelloLED Bridge %s\n", FW_VERSION);
  authBootRecoveryCheck();
  authLoad();
  loadKnownNetworks();
  loadAutomations();
  prefs.begin("bridge", true);
  brightnessVal = prefs.getInt("bright", 60);
  panelOn = prefs.getBool("panelOn", true);
  panelRotated180 = prefs.getBool("rot180", false);
  prefs.end();

  bleDevicesMutex = xSemaphoreCreateMutex();
#ifdef MATTER_EXPERIMENTAL
  prefs.begin("bridge", true);
  matterCommissioningBoot = !prefs.getBool("matterDone", false);
  prefs.end();
  if (matterCommissioningBoot)
    Serial.println("[MATTER] fase abbinamento: BLE riservato a Matter, pannello in pausa");
#endif
  if (
#ifdef MATTER_EXPERIMENTAL
      !matterCommissioningBoot
#else
      true
#endif
  ) {
    NimBLEDevice::init("PannelloLED-Bridge");
    NimBLEDevice::setSecurityAuth(false, false, false);  // niente bonding col pannello iPixel
    NimBLEDevice::setMTU(517);
    startBleScan();
  }

  if (knownNetworkCount == 0) {
    startSetupAp();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
#ifdef MATTER_EXPERIMENTAL
    WiFi.enableIPv6(true);
#endif
    Serial.println("[WIFI] scansione reti note");
    WiFi.setScanActiveMinTime(60);
    WiFi.scanNetworks(false, false, false, 160);
    auto visible = currentScanResults();
    wifiScanCache = visible;
    wifiScanCacheMs = millis();
    wifiScanState.phase = WIFI_SCAN_DONE_PHASE;
    WiFi.scanDelete();
    // Ordine tentativi: reti note visibili dalla più forte, poi le altre salvate.
    int order[MAX_KNOWN_NETWORKS]; int orderCount = 0;
    bool used[MAX_KNOWN_NETWORKS] = {false,false,false,false,false};
    for (auto &seen : visible) {
      for (int i = 0; i < knownNetworkCount; i++) {
        if (!used[i] && knownNetworks[i].ssid == String(seen.ssid.c_str())) {
          order[orderCount++] = i; used[i] = true;
        }
      }
    }
    for (int i = 0; i < knownNetworkCount; i++) if (!used[i]) order[orderCount++] = i;

    for (int attempt = 0; attempt < orderCount && !wifiConnected; attempt++) {
      int i = order[attempt];
      wifiSsid = knownNetworks[i].ssid;
      WiFi.disconnect(false, false);
      delay(100);
      if (knownNetworks[i].password.length())
        WiFi.begin(wifiSsid.c_str(), knownNetworks[i].password.c_str());
      else
        WiFi.begin(wifiSsid.c_str());
      Serial.printf("[WIFI] tentativo %d/%d rete salvata %s\n", attempt + 1, orderCount, wifiSsid.c_str());
      uint32_t start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(250);
      wifiConnected = WiFi.status() == WL_CONNECTED;
    }
    if (wifiConnected) {
      setupMode = false;
      Serial.printf("[WIFI] collegato a %s IP %s RSSI %d\n", wifiSsid.c_str(),
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
      configTzTime(TZ_ROME, "pool.ntp.org", "time.google.com");
      if (MDNS.begin("pannelloled")) {
        MDNS.addService("http", "tcp", 80);
        Serial.println("[MDNS] http://pannelloled.local");
      }
    } else {
      wifiSsid = "";
      Serial.println("[WIFI] nessuna rete nota raggiungibile: AP configurazione, reti salvate conservate");
      startSetupAp();
    }
  }
  setupWeb();
  cycleStartMs = millis();
#ifdef MATTER_EXPERIMENTAL
  matterStartIfNeeded();
#endif
}

void loop() {
  authBootStableTick();
  if (setupMode) dnsServer.processNextRequest();
  server.handleClient();

  if (!setupMode && millis() - lastWifiCheckMs > 5000) {
    lastWifiCheckMs = millis();
    bool nowConnected = WiFi.status() == WL_CONNECTED;
    if (nowConnected && !wifiConnected) {
      wifiConnected = true;
      configTzTime(TZ_ROME, "pool.ntp.org", "time.google.com");
      MDNS.begin("pannelloled");
      MDNS.addService("http", "tcp", 80);
      forceRedraw();
    } else if (!nowConnected && wifiConnected) {
      wifiConnected = false;
      WiFi.reconnect();
    }
  }

  pollWifiScan();
  automationTick();
#ifdef MATTER_EXPERIMENTAL
  matterStartIfNeeded();
  matterTick();
#endif
  bleWatchdog();
  panelStabilityTick();
#ifdef MATTER_EXPERIMENTAL
  if (!matterCommissioningBoot && !panelConnected && !wifiScanIsRunning()) connectPanel();
#else
  if (!panelConnected && !wifiScanIsRunning()) connectPanel();
#endif
  if (wifiConnected) {
    fetchWeather(false);
    fetchTrains(false);
  }
  rotationTick();
  delay(20);
}
