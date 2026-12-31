#include <cassert>
#include <cstdio>
#include "../include/train_logic.h"

int main() {
  // Classificazione destinazioni reali RFI e varianti.
  assert(trainDirection("MILANO ROGOREDO") == 0);
  assert(trainDirection("MILANO PORTA GARIBALDI") == 0);
  assert(trainDirection("ROGOREDO") == 0);
  assert(trainDirection("MORTARA") == 1);
  assert(trainDirection("ALESSANDRIA") == 1);
  assert(trainDirection("ALESSANDRIA CENTRALE") == 1);
  assert(trainDirection("NOVARA") == -1);
  assert(trainDirection("DESTINAZIONE") == -1);
  assert(trainDirection("") == -1);

  assert(trainShortDest("MILANO ROGOREDO") == "ROGOREDO");
  assert(trainShortDest("MORTARA") == "MORTARA");
  assert(trainShortDest("ALESSANDRIA") == "ALESS.");

  // Fixture tabellone: entrambe direzioni + estranea, selezione 2+2 alternata.
  std::vector<int> dirs = {0, 1, -1, 0, 1, 0, 1};
  auto sel = selectTrainIndices(dirs);
  assert(sel.size() == 4);
  assert(sel[0] == 0 && sel[1] == 1 && sel[2] == 3 && sel[3] == 4);

  // Una direzione assente: solo l'altra, max 2.
  sel = selectTrainIndices({1, 1, 1});
  assert(sel.size() == 2 && sel[0] == 0 && sel[1] == 1);
  sel = selectTrainIndices({-1, -1});
  assert(sel.empty());
  sel = selectTrainIndices({0});
  assert(sel.size() == 1);

  printf("train_logic_test OK\n");
  return 0;
}
