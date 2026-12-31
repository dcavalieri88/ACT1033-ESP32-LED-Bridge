#pragma once
#include <string>
#include <vector>

// Direzioni linea da Vigevano: 0 = verso Milano Rogoredo,
// 1 = verso Mortara/Alessandria, -1 = destinazione non di linea.
static inline int trainDirection(const std::string &destUpper) {
  if (destUpper.find("ROGOREDO") != std::string::npos ||
      destUpper.find("MILANO") != std::string::npos) return 0;
  if (destUpper.find("MORTARA") != std::string::npos ||
      destUpper.find("ALESSANDRIA") != std::string::npos) return 1;
  return -1;
}

// Nome destinazione per pannello 64x16.
static inline std::string trainShortDest(const std::string &destUpper) {
  if (destUpper.find("ALESSANDRIA") != std::string::npos) return "ALESS.";
  if (destUpper.find("MORTARA") != std::string::npos) return "MORTARA";
  if (destUpper.find("ROGOREDO") != std::string::npos) return "ROGOREDO";
  return "MILANO";
}

// Indici selezionati: prossimi 2 per direzione, alternati R,M,R,M.
// L'ordine del tabellone RFI e' cronologico: si conserva per direzione.
static inline std::vector<int> selectTrainIndices(const std::vector<int> &dirs) {
  std::vector<int> perDir[2];
  for (size_t i = 0; i < dirs.size(); i++)
    if ((dirs[i] == 0 || dirs[i] == 1) && perDir[dirs[i]].size() < 2)
      perDir[dirs[i]].push_back((int)i);
  std::vector<int> out;
  for (int k = 0; k < 2; k++)
    for (int d = 0; d < 2; d++)
      if (k < (int)perDir[d].size()) out.push_back(perDir[d][k]);
  return out;
}
