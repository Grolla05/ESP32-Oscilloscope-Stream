#pragma once
// Geradores de sinais sintéticos para os testes (determinísticos).
#include <stdint.h>
#include <math.h>
static const double PI_D = 3.14159265358979323846;

// Ruído pseudoaleatório reprodutível (LCG) em [-amp, +amp].
struct Ruido {
  uint32_t s = 12345;
  int prox(int amp) {
    if (amp <= 0) return 0;
    s = s * 1103515245u + 12345u;
    return static_cast<int>((s >> 16) % (2u * amp + 1u)) - amp;
  }
};

static inline uint16_t satura(double v) {
  if (v < 0) return 0;
  if (v > 4095) return 4095;
  return static_cast<uint16_t>(v + 0.5);
}

// Senoide: centro, amplitude (pico), período em amostras, fase inicial (rad), ruído.
static inline void senoide(uint16_t* out, int n, double centro, double amp, double periodo,
                           double fase = 0, int ruido = 0, uint32_t semente = 1) {
  Ruido r; r.s = semente;
  for (int i = 0; i < n; i++)
    out[i] = satura(centro + amp * sin(2 * PI_D * i / periodo + fase) + r.prox(ruido));
}

// Quadrada: baixo/alto, período em amostras, ciclo (0..1), ruído.
static inline void quadrada(uint16_t* out, int n, int baixo, int alto, double periodo,
                            double ciclo = 0.5, int ruido = 0, uint32_t semente = 1) {
  Ruido r; r.s = semente;
  for (int i = 0; i < n; i++) {
    const double f = fmod(i, periodo) / periodo;
    out[i] = satura((f < ciclo ? alto : baixo) + r.prox(ruido));
  }
}
