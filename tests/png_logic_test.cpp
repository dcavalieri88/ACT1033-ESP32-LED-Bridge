#include "../include/png_logic.h"
#include <cassert>
#include <cstdio>
#include <iostream>

// Genera PNG campione 64x16 tipo schermata testo e lo scrive su file
// (argv[1]) per verifica Python PIL/zlib. Asserisce dimensione ridotta.
int main(int argc, char **argv) {
  static uint8_t rgb[16][64][3] = {};
  // Sfondo nero, "TEST" stilizzato: blocchi bianchi + riga rossa + icona.
  for (int y = 2; y < 14; y++)
    for (int x = 8; x < 56; x += 12)
      for (int dx = 0; dx < 8; dx++) {
        rgb[y][x + dx][0] = 255; rgb[y][x + dx][1] = 255; rgb[y][x + dx][2] = 255;
      }
  for (int x = 0; x < 64; x++) { rgb[15][x][0] = 255; }
  std::vector<uint8_t> png = encodePngRgba(&rgb[0][0][0], 64, 16);
  std::cout << "PNG RGBA 64x16: " << png.size() << " byte\n";
  assert(png.size() > 8 && png[0] == 137 && png[1] == 'P');
  assert(png.size() < 800);  // stored era ~3,2 KB
  // IHDR color type 6
  assert(png[25] == 6);
  if (argc > 1) {
    FILE *f = fopen(argv[1], "wb");
    assert(f);
    fwrite(png.data(), 1, png.size(), f);
    fclose(f);
  }
  // Caso peggiore: rumore pseudo-casuale, deve restare decodificabile
  // (dimensione libera, la verifica la fa Python sul secondo file).
  uint32_t s = 12345;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 64; x++)
      for (int c = 0; c < 3; c++) {
        s = s * 1664525u + 1013904223u;
        rgb[y][x][c] = (uint8_t)(s >> 24);
      }
  std::vector<uint8_t> noise = encodePngRgba(&rgb[0][0][0], 64, 16);
  std::cout << "PNG rumore: " << noise.size() << " byte\n";
  if (argc > 2) {
    FILE *f = fopen(argv[2], "wb");
    assert(f);
    fwrite(noise.data(), 1, noise.size(), f);
    fclose(f);
  }
  std::cout << "png_logic_test OK\n";
  return 0;
}
