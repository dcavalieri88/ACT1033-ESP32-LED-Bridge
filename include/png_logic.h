#pragma once
// PNG RGBA (color type 6, alpha 255) con DEFLATE fixed-Huffman reale.
// Stesso formato che produce Android Bitmap.compress(PNG) da ARGB_8888:
// frame piccolo (centinaia di byte) invece di ~3,2 KB zlib stored.
// Logica pura, testabile su host (tests/png_logic_test.cpp).
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <vector>

static inline uint32_t pngCrc32(const uint8_t *data, size_t len) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int k = 0; k < 8; k++)
      crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1)));
  }
  return crc ^ 0xFFFFFFFFu;
}

struct DeflateBitWriter {
  std::vector<uint8_t> out;
  uint32_t bitBuf = 0;
  int bitCount = 0;
  void bits(uint32_t value, int count) {  // LSB-first (header, extra bits)
    bitBuf |= value << bitCount;
    bitCount += count;
    while (bitCount >= 8) {
      out.push_back((uint8_t)(bitBuf & 255));
      bitBuf >>= 8;
      bitCount -= 8;
    }
  }
  void code(uint32_t value, int count) {  // Huffman: MSB-first
    uint32_t rev = 0;
    for (int i = 0; i < count; i++) rev = (rev << 1) | ((value >> i) & 1);
    bits(rev, count);
  }
  void finish() {
    if (bitCount > 0) { out.push_back((uint8_t)(bitBuf & 255)); bitBuf = 0; bitCount = 0; }
  }
};

// Fixed Huffman literal/length codes (RFC 1951 3.2.6).
static inline void deflateLiteral(DeflateBitWriter &w, int sym) {
  if (sym < 144) w.code(0x30 + sym, 8);
  else if (sym < 256) w.code(0x190 + (sym - 144), 9);
  else if (sym < 280) w.code(sym - 256, 7);
  else w.code(0xC0 + (sym - 280), 8);
}

static const uint16_t kLenBase[29] = {
  3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const uint8_t kLenExtra[29] = {
  0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const uint16_t kDistBase[30] = {
  1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,
  2049,3073,4097,6145,8193,12289,16385,24577};
static const uint8_t kDistExtra[30] = {
  0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};

// zlib stream: header 78 9C + un blocco DEFLATE fixed-Huffman (LZ77 greedy
// con hash table su 3 byte) + Adler32 BE.
static inline std::vector<uint8_t> zlibDeflateFixed(const uint8_t *data, size_t len) {
  DeflateBitWriter w;
  w.out.push_back(0x78);
  w.out.push_back(0x9C);
  w.bits(1, 1);  // BFINAL
  w.bits(1, 2);  // BTYPE=01 fixed Huffman

  const int HASH_BITS = 12;
  const int HASH_SIZE = 1 << HASH_BITS;
  std::vector<int32_t> head(HASH_SIZE, -1);
  std::vector<int32_t> prev(len, -1);
  auto hash3 = [&](size_t i) {
    uint32_t v = ((uint32_t)data[i] << 16) | ((uint32_t)data[i + 1] << 8) | data[i + 2];
    return (int)((v * 2654435761u) >> (32 - HASH_BITS));
  };
  size_t i = 0;
  while (i < len) {
    int bestLen = 0, bestDist = 0;
    if (i + 3 <= len) {
      int h = hash3(i);
      int32_t cand = head[h];
      int tries = 0;
      while (cand >= 0 && tries < 64) {
        size_t dist = i - (size_t)cand;
        if (dist > 32768) break;
        size_t maxLen = len - i;
        if (maxLen > 258) maxLen = 258;
        size_t l = 0;
        while (l < maxLen && data[cand + l] == data[i + l]) l++;
        if ((int)l > bestLen) { bestLen = (int)l; bestDist = (int)dist; }
        if (bestLen >= 258) break;
        cand = prev[cand];
        tries++;
      }
    }
    if (bestLen >= 3) {
      int sym = 28;
      while (sym > 0 && kLenBase[sym] > bestLen) sym--;
      deflateLiteral(w, 257 + sym);
      if (kLenExtra[sym]) w.bits((uint32_t)(bestLen - kLenBase[sym]), kLenExtra[sym]);
      int dsym = 29;
      while (dsym > 0 && kDistBase[dsym] > bestDist) dsym--;
      w.code((uint32_t)dsym, 5);  // fixed distance codes: 5 bit
      if (kDistExtra[dsym]) w.bits((uint32_t)(bestDist - kDistBase[dsym]), kDistExtra[dsym]);
      for (int k = 0; k < bestLen; k++) {
        if (i + 3 <= len) { int h = hash3(i); prev[i] = head[h]; head[h] = (int32_t)i; }
        i++;
      }
    } else {
      deflateLiteral(w, data[i]);
      if (i + 3 <= len) { int h = hash3(i); prev[i] = head[h]; head[h] = (int32_t)i; }
      i++;
    }
  }
  deflateLiteral(w, 256);  // end of block
  w.finish();
  uint32_t a = 1, b = 0;
  for (size_t k = 0; k < len; k++) { a = (a + data[k]) % 65521; b = (b + a) % 65521; }
  uint32_t adler = (b << 16) | a;
  w.out.push_back((uint8_t)(adler >> 24));
  w.out.push_back((uint8_t)(adler >> 16));
  w.out.push_back((uint8_t)(adler >> 8));
  w.out.push_back((uint8_t)adler);
  return w.out;
}

static inline void pngPutBE32(std::vector<uint8_t> &v, uint32_t x) {
  v.push_back((uint8_t)(x >> 24)); v.push_back((uint8_t)(x >> 16));
  v.push_back((uint8_t)(x >> 8)); v.push_back((uint8_t)x);
}
static inline void pngChunkOut(std::vector<uint8_t> &png, const char *type,
                               const std::vector<uint8_t> &data) {
  pngPutBE32(png, (uint32_t)data.size());
  size_t crcStart = png.size();
  for (int i = 0; i < 4; i++) png.push_back((uint8_t)type[i]);
  png.insert(png.end(), data.begin(), data.end());
  pngPutBE32(png, pngCrc32(png.data() + crcStart, 4 + data.size()));
}

// rgb: w*h*3 byte. Scanline RGBA filtro 0, alpha 255, come Android ARGB_8888.
static inline std::vector<uint8_t> encodePngRgba(const uint8_t *rgb, int w, int h) {
  std::vector<uint8_t> raw;
  raw.reserve((size_t)h * (1 + (size_t)w * 4));
  for (int y = 0; y < h; y++) {
    raw.push_back(0);
    for (int x = 0; x < w; x++) {
      const uint8_t *p = rgb + ((size_t)y * w + x) * 3;
      raw.push_back(p[0]); raw.push_back(p[1]); raw.push_back(p[2]); raw.push_back(255);
    }
  }
  std::vector<uint8_t> z = zlibDeflateFixed(raw.data(), raw.size());
  std::vector<uint8_t> png = {137, 80, 78, 71, 13, 10, 26, 10};
  std::vector<uint8_t> ihdr;
  pngPutBE32(ihdr, (uint32_t)w);
  pngPutBE32(ihdr, (uint32_t)h);
  ihdr.insert(ihdr.end(), {8, 6, 0, 0, 0});  // 8 bit, RGBA
  pngChunkOut(png, "IHDR", ihdr);
  pngChunkOut(png, "IDAT", z);
  pngChunkOut(png, "IEND", {});
  return png;
}
