#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Logica sicurezza testabile su host. Nessun segreto in questo file.
static inline bool authPasswordValid(size_t len) { return len >= 8 && len <= 128; }

static inline bool authConstantEqual(const uint8_t *a, const uint8_t *b, size_t len) {
  uint8_t diff = 0;
  for (size_t i = 0; i < len; i++) diff |= (uint8_t)(a[i] ^ b[i]);
  return diff == 0;
}
static inline bool authConstantEqualText(const char *a, const char *b) {
  size_t la = strlen(a), lb = strlen(b);
  uint8_t diff = (uint8_t)(la ^ lb);
  size_t n = la > lb ? la : lb;
  for (size_t i = 0; i < n; i++) {
    uint8_t ca = i < la ? (uint8_t)a[i] : 0;
    uint8_t cb = i < lb ? (uint8_t)b[i] : 0;
    diff |= (uint8_t)(ca ^ cb);
  }
  return diff == 0;
}

// Dopo 5 errori: 30s, poi raddoppio fino a 15 minuti.
static inline uint32_t authLockoutMs(uint32_t failures) {
  if (failures < 5) return 0;
  uint32_t shift = failures - 5;
  if (shift > 5) shift = 5;
  uint32_t ms = 30000u << shift;
  return ms > 900000u ? 900000u : ms;
}
static inline bool authLocked(uint32_t nowMs, uint32_t lockedUntilMs) {
  return (int32_t)(lockedUntilMs - nowMs) > 0;
}
static inline bool authSessionValid(uint32_t nowMs, uint32_t expiresMs) {
  return (int32_t)(expiresMs - nowMs) > 0;
}

// Recupero fisico: tre accensioni consecutive interrotte prima che il modulo
// resti acceso 20 secondi. La terza accensione rapida azzera solo password
// e sessioni. Un avvio stabile azzera il contatore.
static const uint32_t AUTH_STABLE_BOOT_MS = 20000;
struct AuthBootDecision {
  uint8_t nextCounter;
  bool resetPassword;
};
static inline AuthBootDecision authBootDecision(uint8_t previousCounter,
                                                bool intentionalRestart) {
  if (intentionalRestart) return {0, false};
  uint8_t next = previousCounter >= 2 ? 3 : (uint8_t)(previousCounter + 1);
  return {next, next >= 3};
}
static inline bool authBootStable(uint32_t uptimeMs) {
  return uptimeMs >= AUTH_STABLE_BOOT_MS;
}
