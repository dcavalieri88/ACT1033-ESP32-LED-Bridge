#pragma once
#include <cstdint>
#include <cstring>
// Rotazione fisica 180 gradi: (x,y) -> (width-1-x,height-1-y).
// Applicata una sola volta all'uscita PNG; framebuffer logico resta normale,
// cosi testo rapido, icone, treni e anteprima web non subiscono doppie rotazioni.
static inline void rotateRgb180(const uint8_t *src, uint8_t *dst, int width, int height) {
  if (!src || !dst || width <= 0 || height <= 0) return;
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const uint8_t *s = src + ((y * width) + x) * 3;
      uint8_t *d = dst + (((height - 1 - y) * width) + (width - 1 - x)) * 3;
      d[0] = s[0]; d[1] = s[1]; d[2] = s[2];
    }
  }
}
static inline bool orientationDegreesValid(int degrees) {
  return degrees == 0 || degrees == 180;
}
