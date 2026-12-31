#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

static const int BLE_DEVICE_CAP = 30;
static const uint32_t BLE_DEVICE_MAX_AGE_MS = 120000;

enum BleDeviceType : uint8_t {
  BLE_TYPE_PANEL = 0,
  BLE_TYPE_GOVEE = 1,
  BLE_TYPE_OTHER = 2,
};

struct BleDeviceInfo {
  bool occupied = false;
  uint64_t key = 0;
  char name[33] = {0};
  char addressSuffix[5] = {0};  // ultime 4 cifre, mai MAC completo
  int rssi = -127;
  uint32_t lastSeenMs = 0;
  BleDeviceType type = BLE_TYPE_OTHER;
  int companyId = -1;
  bool serviceFa01 = false;
};

inline int bleTypeRank(BleDeviceType type) {
  return type == BLE_TYPE_PANEL ? 0 : (type == BLE_TYPE_GOVEE ? 1 : 2);
}

inline void bleCopyText(char *dst, size_t dstSize, const char *src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  size_t n = std::strlen(src);
  if (n >= dstSize) n = dstSize - 1;
  std::memcpy(dst, src, n);
  dst[n] = 0;
}

inline int blePruneDevices(BleDeviceInfo *devices, int cap, uint32_t nowMs,
                           uint32_t maxAgeMs = BLE_DEVICE_MAX_AGE_MS) {
  int count = 0;
  for (int i = 0; i < cap; i++) {
    if (!devices[i].occupied) continue;
    if ((uint32_t)(nowMs - devices[i].lastSeenMs) > maxAgeMs) {
      devices[i] = BleDeviceInfo();
    } else {
      count++;
    }
  }
  return count;
}

inline int bleCountDevices(const BleDeviceInfo *devices, int cap) {
  int count = 0;
  for (int i = 0; i < cap; i++) if (devices[i].occupied) count++;
  return count;
}

// Inserisce/aggiorna senza allocazioni. A cap raggiunto sostituisce il piu'
// vecchio "Altro"; pannello/Govee restano finche' possibile.
inline void bleUpsertDevice(BleDeviceInfo *devices, int cap, uint64_t key,
                            const char *name, const char *addressSuffix,
                            int rssi, uint32_t nowMs, BleDeviceType type,
                            int companyId, bool serviceFa01) {
  blePruneDevices(devices, cap, nowMs);
  int slot = -1;
  for (int i = 0; i < cap; i++) {
    if (devices[i].occupied && devices[i].key == key) { slot = i; break; }
  }
  if (slot < 0) {
    for (int i = 0; i < cap; i++) {
      if (!devices[i].occupied) { slot = i; break; }
    }
  }
  if (slot < 0) {
    int oldestOther = -1;
    int oldestAny = -1;
    for (int i = 0; i < cap; i++) {
      if (oldestAny < 0 ||
          (int32_t)(devices[i].lastSeenMs - devices[oldestAny].lastSeenMs) < 0)
        oldestAny = i;
      if (devices[i].type == BLE_TYPE_OTHER &&
          (oldestOther < 0 ||
           (int32_t)(devices[i].lastSeenMs - devices[oldestOther].lastSeenMs) < 0))
        oldestOther = i;
    }
    slot = oldestOther >= 0 ? oldestOther : oldestAny;
    devices[slot] = BleDeviceInfo();
  }

  BleDeviceInfo &d = devices[slot];
  bool sameDevice = d.occupied && d.key == key;
  d.occupied = true;
  d.key = key;
  if (name && name[0]) bleCopyText(d.name, sizeof(d.name), name);
  else if (!sameDevice) d.name[0] = 0;
  if (addressSuffix && addressSuffix[0])
    bleCopyText(d.addressSuffix, sizeof(d.addressSuffix), addressSuffix);
  d.rssi = rssi;
  d.lastSeenMs = nowMs;
  // Un advertisement successivo puo' non ripetere nome/company/servizio:
  // conserva la classificazione migliore gia' nota.
  if (!sameDevice || bleTypeRank(type) < bleTypeRank(d.type)) d.type = type;
  if (companyId >= 0) d.companyId = companyId;
  else if (!sameDevice) d.companyId = -1;
  d.serviceFa01 = d.serviceFa01 || serviceFa01;
}

inline int bleSnapshotDevices(const BleDeviceInfo *devices, int cap,
                              BleDeviceInfo *out, int outCap, uint32_t nowMs) {
  int count = 0;
  for (int i = 0; i < cap && count < outCap; i++) {
    if (!devices[i].occupied) continue;
    if ((uint32_t)(nowMs - devices[i].lastSeenMs) > BLE_DEVICE_MAX_AGE_MS) continue;
    out[count++] = devices[i];
  }
  std::sort(out, out + count, [](const BleDeviceInfo &a, const BleDeviceInfo &b) {
    int ra = bleTypeRank(a.type), rb = bleTypeRank(b.type);
    if (ra != rb) return ra < rb;
    if (a.rssi != b.rssi) return a.rssi > b.rssi;
    return a.lastSeenMs > b.lastSeenMs;
  });
  return count;
}

inline const char *bleTypeName(BleDeviceType type) {
  return type == BLE_TYPE_PANEL ? "panel" :
         (type == BLE_TYPE_GOVEE ? "govee" : "other");
}

// ---------- Govee H5075: stessa logica strutturale dell'app Android ----------
// Manufacturer NimBLE: 88 EC 00 + 3 byte dati + batteria (+ padding).
// L'offset 2 (padding + primi byte dati) NON deve mai vincere: produceva
// circa 0C e batteria falsa nella prova reale del 2026-12-26.
struct GoveeReading {
  bool valid = false;
  float temp = 0;
  float humidity = 0;
  int battery = -1;
};

inline bool goveeIsCompanyAt(const uint8_t *p, size_t len, size_t off) {
  return p && off + 1 < len &&
         ((p[off] == 0x88 && p[off + 1] == 0xEC) ||
          (p[off] == 0xEC && p[off + 1] == 0x88));
}

inline GoveeReading goveeDecodeAt(const uint8_t *p, size_t len, size_t off) {
  GoveeReading r;
  if (!p || off + 2 >= len) return r;
  uint32_t raw = ((uint32_t)p[off] << 16) | ((uint32_t)p[off + 1] << 8) | p[off + 2];
  bool neg = (raw & 0x800000) != 0;
  raw &= 0x7FFFFF;
  float humidity = (raw % 1000) / 10.0f;
  float temp = ((raw - (raw % 1000)) / 10000.0f) * (neg ? -1.0f : 1.0f);
  int battery = off + 3 < len ? p[off + 3] : -1;
  if (humidity < 0 || humidity > 100 || temp < -20 || temp > 60 || battery > 100) return r;
  r.valid = true;
  r.temp = temp;
  r.humidity = humidity;
  r.battery = battery;
  return r;
}

inline GoveeReading decodeGoveeH5075(const uint8_t *p, size_t len) {
  GoveeReading invalid;
  if (!p || len < 3) return invalid;
  // Priorita' strutturale, mai scansione libera per prima.
  if (len >= 7 && goveeIsCompanyAt(p, len, 0)) {
    GoveeReading r = goveeDecodeAt(p, len, p[2] == 0 ? 3 : 2);
    if (r.valid) return r;
  }
  if (len >= 5 && p[0] == 0) {
    GoveeReading r = goveeDecodeAt(p, len, 1);
    if (r.valid) return r;
  }
  if (len == 4 || len == 5) {
    GoveeReading r = goveeDecodeAt(p, len, 0);
    if (r.valid) return r;
  }
  if (len == 3) return goveeDecodeAt(p, len, 0);

  // Fallback con punteggio come Android: marcatore company, padding prima,
  // padding dopo; a parita' preferisci temperatura domestica.
  GoveeReading best;
  int bestScore = -1;
  for (size_t off = 0; off + 3 < len; off++) {
    bool markerBefore = off >= 2 && goveeIsCompanyAt(p, len, off - 2);
    bool paddingBefore = off > 0 && p[off - 1] == 0;
    bool paddingAfter = off + 4 < len && p[off + 4] == 0;
    if (!markerBefore && !paddingBefore && !paddingAfter) continue;
    // Company + padding: i dati iniziano dopo il padding, non sul padding.
    if (markerBefore && p[off] == 0) continue;
    GoveeReading r = goveeDecodeAt(p, len, off);
    if (!r.valid) continue;
    int score = (markerBefore ? 4 : 0) + (paddingBefore ? 2 : 0) + (paddingAfter ? 1 : 0);
    if (r.temp >= 0 && r.temp <= 40) score += 1;
    if (score > bestScore) { best = r; bestScore = score; }
  }
  return best;
}

// Advertisement grezzo AD: cerca blocco manufacturer 0xFF 88 EC e decodifica
// il payload dopo company ID; fallback sequenza 88 EC ovunque.
inline GoveeReading decodeGoveeRawAdvertisement(const uint8_t *raw, size_t len) {
  GoveeReading invalid;
  if (!raw || len < 6) return invalid;
  size_t index = 0;
  while (index + 1 < len) {
    size_t length = raw[index];
    if (length == 0 || index + 1 + length > len) break;
    uint8_t type = raw[index + 1];
    size_t bodyStart = index + 2;
    size_t bodyEnd = index + 1 + length;
    if (type == 0xFF && bodyEnd - bodyStart >= 7 &&
        raw[bodyStart] == 0x88 && raw[bodyStart + 1] == 0xEC) {
      GoveeReading r = decodeGoveeH5075(raw + bodyStart + 2, bodyEnd - bodyStart - 2);
      if (r.valid) return r;
    }
    index += 1 + length;
  }
  for (size_t i = 0; i + 6 < len; i++) {
    if (raw[i] == 0x88 && raw[i + 1] == 0xEC) {
      GoveeReading r = decodeGoveeH5075(raw + i + 2, len - i - 2);
      if (r.valid) return r;
    }
  }
  return invalid;
}

// ---------- Retry pannello: backoff crescente, mai loop stretto ----------
inline uint32_t panelRetryDelayMs(int consecutiveFailures, uint32_t seed) {
  static const uint32_t base[] = {5000, 10000, 20000, 40000, 60000, 90000, 120000};
  int idx = consecutiveFailures < 1 ? 0 : consecutiveFailures - 1;
  if (idx > 6) idx = 6;
  uint32_t jitter = ((seed ^ (uint32_t)(idx + 1) * 2654435761u) >> 8) % 2000;
  return base[idx] + jitter;
}

// NimBLE riporta reason = 512 + codice HCI. 534 = 512 + 0x16:
// Connection Terminated By Local Host, cioe' disconnessione chiesta dal
// modulo stesso (per esempio dopo discovery/subscribe fallita), non dal pannello.
inline const char *panelDisconnectReasonText(int reason) {
  switch (reason) {
    case 0: return "nessuna disconnessione registrata";
    case 512 + 0x08: return "timeout di supervisione Bluetooth (segnale debole o pannello spento/occupato)";
    case 512 + 0x13: return "connessione chiusa dal pannello";
    case 512 + 0x16: return "disconnessione chiesta dal modulo (controlla fase ed errore precedente)";
    case 512 + 0x3B: return "connessione rifiutata o parametri non accettati";
    case 512 + 0x3E: return "connessione non riuscita (timeout o pannello occupato)";
    default: return "motivo Bluetooth non classificato";
  }
}

// ---------- Discovery iPixel: UUID e selezione coppia coerente ----------
// NimBLE puo' restituire UUID brevi (0xfa01) o completi Bluetooth base
// (0000fa01-0000-1000-8000-00805f9b34fb). Normalizza entrambi al codice
// breve a 16 bit; UUID vendor non-base restano distinti (ritorno -1).
inline int bleUuidShortCode(const char *uuid) {
  if (!uuid) return -1;
  char clean[33] = {0};
  size_t n = 0;
  for (const char *p = uuid; *p; p++) {
    char c = *p;
    if (c == '-' || c == '{' || c == '}' || c == ' ' || c == '\t') continue;
    if ((c == 'x' || c == 'X') && n == 1 && clean[0] == '0') { n = 0; continue; }
    if (c >= 'A' && c <= 'F') c = (char)(c - 'A' + 'a');
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return -1;
    if (n >= 32) return -1;
    clean[n++] = c;
  }
  clean[n] = 0;
  auto hexVal = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  };
  if (n == 4) {
    int v = 0;
    for (int i = 0; i < 4; i++) v = (v << 4) | hexVal(clean[i]);
    return v;
  }
  if (n == 32 && std::strncmp(clean, "0000", 4) == 0 &&
      std::strcmp(clean + 8, "00001000800000805f9b34fb") == 0) {
    int v = 0;
    for (int i = 4; i < 8; i++) v = (v << 4) | hexVal(clean[i]);
    return v;
  }
  return -1;
}

inline bool bleUuidMatchesShort(const char *uuid, int shortCode) {
  return shortCode >= 0 && bleUuidShortCode(uuid) == shortCode;
}

struct PanelServiceCandidate {
  const char *serviceUuid = nullptr;
  const char *writeUuid = nullptr;
  const char *notifyUuid = nullptr;
};

struct PanelServiceSelection {
  bool valid = false;
  int serviceIndex = -1;
  int score = -1;
  bool serviceIsFa01 = false;
};

// Usa FA02+FA03 solo se stanno nello stesso servizio: una coppia divisa tra
// servizi diversi non e' prova che sia il canale iPixel. Preferisce FA01,
// ma accetta un altro servizio coerente se il firmware lo espone cosi'.
inline PanelServiceSelection selectPanelService(const PanelServiceCandidate *items, int count) {
  PanelServiceSelection best;
  if (!items || count <= 0) return best;
  for (int i = 0; i < count; i++) {
    if (!bleUuidMatchesShort(items[i].writeUuid, 0xFA02) ||
        !bleUuidMatchesShort(items[i].notifyUuid, 0xFA03)) continue;
    bool fa01 = bleUuidMatchesShort(items[i].serviceUuid, 0xFA01);
    int score = fa01 ? 100 : 80;
    if (score > best.score) {
      best.valid = true;
      best.serviceIndex = i;
      best.score = score;
      best.serviceIsFa01 = fa01;
    }
  }
  return best;
}
