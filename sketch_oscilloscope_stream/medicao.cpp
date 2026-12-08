#include "medicao.h"
#include "trigger.h"

Medicao medir(const uint16_t* a, uint16_t n, uint32_t dtNs, uint16_t amplitudeMinima) {
  Medicao m{0, 0, 0, false, 0, 0};
  if (a == nullptr || n == 0) return m;
  uint16_t mn = a[0], mx = a[0];
  uint32_t soma = 0;
  for (uint16_t i = 0; i < n; i++) {
    if (a[i] < mn) mn = a[i];
    if (a[i] > mx) mx = a[i];
    soma += a[i];
  }
  m.minimo = mn;
  m.maximo = mx;
  m.media = static_cast<uint16_t>((soma + n / 2) / n);
  const uint16_t amp = mx - mn;
  if (amp < amplitudeMinima || dtNs == 0 || n < 3) return m;

  ConfigTrigger cfg;
  cfg.nivel = static_cast<uint16_t>((static_cast<uint32_t>(mn) + mx) / 2);
  cfg.histerese = amp / 8 == 0 ? 1 : amp / 8;
  cfg.borda = Borda::Subida;
  DetectorTrigger det(cfg);

  float primeira = -1.0f, ultima = -1.0f;
  uint32_t bordas = 0;
  for (uint16_t i = 0; i < n; i++) {
    if (!det.processa(a[i]) || i == 0) continue;
    const float y0 = a[i - 1], y1 = a[i];
    const float frac = y1 > y0 ? (cfg.nivel - y0) / (y1 - y0) : 0.0f;
    const float pos = (i - 1) + frac;
    if (bordas == 0) primeira = pos;
    ultima = pos;
    bordas++;
  }
  if (bordas < 2) return m;
  const double periodoNs = (ultima - primeira) * static_cast<double>(dtNs) / (bordas - 1);
  if (periodoNs <= 0) return m;
  m.freqValida = true;
  m.periodoNs = static_cast<uint32_t>(periodoNs + 0.5);
  m.freqMilliHz = static_cast<uint32_t>(1e12 / periodoNs + 0.5);
  return m;
}
