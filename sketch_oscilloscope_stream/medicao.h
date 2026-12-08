#pragma once
// Medições automáticas sobre um quadro (C++ puro): mínimo, máximo, média,
// período e frequência. A frequência usa cruzamentos de subida pelo nível médio
// (com histerese de 1/8 da amplitude) e interpolação linear entre amostras, o que
// dá precisão abaixo de um intervalo de amostragem.
#include <stdint.h>

struct Medicao {
  uint16_t minimo;
  uint16_t maximo;
  uint16_t media;
  bool     freqValida;   // precisa de amplitude mínima e >= 2 bordas de subida
  uint32_t periodoNs;
  uint32_t freqMilliHz;
};

Medicao medir(const uint16_t* a, uint16_t n, uint32_t dtNs, uint16_t amplitudeMinima = 40);
