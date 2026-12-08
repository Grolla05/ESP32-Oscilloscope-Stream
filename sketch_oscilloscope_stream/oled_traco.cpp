#include "oled_traco.h"

static uint8_t mapeiaY(uint16_t raw, uint8_t yTopo, uint8_t altura, uint16_t rawMin, uint16_t rawMax) {
  if (raw < rawMin) raw = rawMin;
  if (raw > rawMax) raw = rawMax;
  const uint32_t faixa = rawMax > rawMin ? rawMax - rawMin : 1;
  const uint32_t desloc = (static_cast<uint32_t>(raw - rawMin) * (altura - 1u) + faixa / 2) / faixa;
  return static_cast<uint8_t>(yTopo + (altura - 1u) - desloc);
}

void reduzTraco(const uint16_t* a, uint16_t n, uint8_t colunas, uint8_t yTopo, uint8_t altura,
                uint16_t rawMin, uint16_t rawMax, uint8_t* ySup, uint8_t* yInf) {
  if (a == nullptr || n == 0 || colunas == 0 || altura == 0) return;
  for (uint8_t c = 0; c < colunas; c++) {
    uint32_t ini = static_cast<uint32_t>(c) * n / colunas;
    uint32_t fim = static_cast<uint32_t>(c + 1) * n / colunas;
    if (ini >= n) ini = n - 1;
    if (fim <= ini) fim = ini + 1;
    uint16_t mn = a[ini], mx = a[ini];
    for (uint32_t i = ini; i < fim; i++) {
      if (a[i] < mn) mn = a[i];
      if (a[i] > mx) mx = a[i];
    }
    ySup[c] = mapeiaY(mx, yTopo, altura, rawMin, rawMax);
    yInf[c] = mapeiaY(mn, yTopo, altura, rawMin, rawMax);
  }
}
