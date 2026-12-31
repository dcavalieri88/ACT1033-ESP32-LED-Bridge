#include "../include/orientation_logic.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
  // 64x16: angoli e pixel asimmetrico tipo lettera/testo.
  static uint8_t src[16][64][3], dst[16][64][3];
  memset(src,0,sizeof(src)); memset(dst,0,sizeof(dst));
  src[0][0][0]=255;              // alto sinistra rosso
  src[0][63][1]=255;             // alto destra verde
  src[15][0][2]=255;             // basso sinistra blu
  src[2][3][0]=10; src[2][3][1]=20; src[2][3][2]=30; // tratto testo
  rotateRgb180(&src[0][0][0],&dst[0][0][0],64,16);
  assert(dst[15][63][0]==255 && dst[15][63][1]==0);
  assert(dst[15][0][1]==255);
  assert(dst[0][63][2]==255);
  assert(dst[13][60][0]==10 && dst[13][60][1]==20 && dst[13][60][2]==30);
  // Doppia rotazione = identita (nessun effetto collaterale cumulativo).
  static uint8_t back[16][64][3];
  rotateRgb180(&dst[0][0][0],&back[0][0][0],64,16);
  assert(memcmp(src,back,sizeof(src))==0);
  assert(orientationDegreesValid(0));
  assert(orientationDegreesValid(180));
  assert(!orientationDegreesValid(90));
  assert(!orientationDegreesValid(-180));
  puts("orientation_logic_test OK");
  return 0;
}
