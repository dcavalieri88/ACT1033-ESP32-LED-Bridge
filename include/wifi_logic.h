#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <cstdint>

struct WifiScanItem {
  std::string ssid;
  int rssi = -127;
  int channel = 0;
  bool secure = true;
};

inline std::vector<WifiScanItem> dedupeSortWifi(std::vector<WifiScanItem> in) {
  std::vector<WifiScanItem> out;
  for (const auto &item : in) {
    if (item.ssid.empty() || item.ssid.size() > 32) continue;
    auto it = std::find_if(out.begin(), out.end(), [&](const WifiScanItem &x) {
      return x.ssid == item.ssid;
    });
    if (it == out.end()) out.push_back(item);
    else if (item.rssi > it->rssi) *it = item;
  }
  std::sort(out.begin(), out.end(), [](const WifiScanItem &a, const WifiScanItem &b) {
    if (a.rssi != b.rssi) return a.rssi > b.rssi;
    return a.ssid < b.ssid;
  });
  return out;
}

inline std::string htmlEscapeWifi(const std::string &s) {
  std::string o;
  for (char c : s) {
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else if (c == '\'') o += "&#39;";
    else o += c;
  }
  return o;
}

inline std::string jsonEscapeWifi(const std::string &s) {
  std::string o;
  const char *hex = "0123456789abcdef";
  for (unsigned char c : s) {
    if (c == '"') o += "\\\"";
    else if (c == '\\') o += "\\\\";
    else if (c == '\b') o += "\\b";
    else if (c == '\f') o += "\\f";
    else if (c == '\n') o += "\\n";
    else if (c == '\r') o += "\\r";
    else if (c == '\t') o += "\\t";
    else if (c < 0x20) {
      o += "\\u00";
      o += hex[(c >> 4) & 15];
      o += hex[c & 15];
    } else o += (char)c;
  }
  return o;
}

struct KnownNetworkLogic {
  std::string ssid;
  std::string password;
};

inline void addOrUpdateKnownLogic(std::vector<KnownNetworkLogic> &nets,
                                  const std::string &ssid,
                                  const std::string &password,
                                  size_t maxNetworks = 5) {
  if (ssid.empty() || ssid.size() > 32 || password.size() > 63) return;
  nets.erase(std::remove_if(nets.begin(), nets.end(), [&](const KnownNetworkLogic &n) {
    return n.ssid == ssid;
  }), nets.end());
  nets.insert(nets.begin(), {ssid, password});
  if (nets.size() > maxNetworks) nets.resize(maxNetworks);
}


// Macchina a stati scansione Wi-Fi: testabile fuori da Arduino/ESP-IDF.
// complete: >=0 reti trovate, -2 WIFI_SCAN_RUNNING, -1 WIFI_SCAN_FAILED.
static const uint32_t WIFI_SCAN_TIMEOUT_MS = 12000;
static const uint32_t WIFI_SCAN_CACHE_MS = 180000;
static const int WIFI_SCAN_MAX_AUTO_RETRIES = 1;

enum WifiScanPhase : uint8_t {
  WIFI_SCAN_IDLE = 0,
  WIFI_SCAN_RUNNING_PHASE = 1,
  WIFI_SCAN_DONE_PHASE = 2,
  WIFI_SCAN_ERROR_PHASE = 3,
  WIFI_SCAN_TIMEOUT_PHASE = 4,
};
enum WifiScanAction : uint8_t {
  WIFI_SCAN_WAIT = 0,
  WIFI_SCAN_COMPLETE = 1,
  WIFI_SCAN_RETRY = 2,
  WIFI_SCAN_FAIL = 3,
};
struct WifiScanStateLogic {
  WifiScanPhase phase = WIFI_SCAN_IDLE;
  uint32_t startedMs = 0;
  int retries = 0;
};
inline bool wifiScanCacheFresh(uint32_t cacheMs, uint32_t nowMs,
                               uint32_t maxAgeMs = WIFI_SCAN_CACHE_MS) {
  return cacheMs != 0 && (uint32_t)(nowMs - cacheMs) <= maxAgeMs;
}
inline WifiScanAction wifiScanDecision(const WifiScanStateLogic &state,
                                       int complete, uint32_t nowMs,
                                       uint32_t timeoutMs = WIFI_SCAN_TIMEOUT_MS) {
  if (state.phase != WIFI_SCAN_RUNNING_PHASE) return WIFI_SCAN_WAIT;
  if (complete >= 0) return WIFI_SCAN_COMPLETE;
  bool timedOut = (uint32_t)(nowMs - state.startedMs) > timeoutMs;
  if (complete == -2 && !timedOut) return WIFI_SCAN_WAIT;
  // FAILED immediato oppure RUNNING oltre soglia: un solo riavvio automatico.
  return state.retries < WIFI_SCAN_MAX_AUTO_RETRIES ? WIFI_SCAN_RETRY : WIFI_SCAN_FAIL;
}
