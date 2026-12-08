#include "conversao.h"

static int32_t arredonda(float v) { return static_cast<int32_t>(v >= 0 ? v + 0.5f : v - 0.5f); }

CalAdc calDeDoisPontos(uint16_t raw1, int32_t mv1, uint16_t raw2, int32_t mv2) {
  CalAdc c;
  if (raw1 == raw2) return c;
  c.mvPorLsb = static_cast<float>(mv2 - mv1) / static_cast<float>(static_cast<int32_t>(raw2) - raw1);
  c.offsetMv = static_cast<float>(mv1) - c.mvPorLsb * raw1;
  return c;
}

int32_t adcParaMvPino(uint16_t raw, const CalAdc& cal) {
  return arredonda(cal.mvPorLsb * raw + cal.offsetMv);
}

FrontEnd frontEndDeResistores(float rSerie, float rTopo, float rBase, float vccMv) {
  FrontEnd fe;
  const float rth = rTopo * rBase / (rTopo + rBase);
  fe.atenuacao = rth / (rSerie + rth);
  fe.biasMv = arredonda(vccMv * rBase / (rTopo + rBase));
  return fe;
}

int32_t pinoParaMvEntrada(int32_t mvPino, const FrontEnd& fe) {
  if (fe.atenuacao <= 0) return 0;
  return arredonda(static_cast<float>(mvPino - fe.biasMv) / fe.atenuacao);
}

EscalaEntrada combinaEscala(const CalAdc& cal, const FrontEnd& fe) {
  EscalaEntrada e{0, 0};
  if (fe.atenuacao <= 0) return e;
  e.uvPorLsb = arredonda(cal.mvPorLsb * 1000.0f / fe.atenuacao);
  e.offsetUv = arredonda((cal.offsetMv - static_cast<float>(fe.biasMv)) * 1000.0f / fe.atenuacao);
  return e;
}

int32_t rawParaMvEntrada(uint16_t raw, const EscalaEntrada& e) {
  const int64_t uv = static_cast<int64_t>(raw) * e.uvPorLsb + e.offsetUv;
  return static_cast<int32_t>(uv >= 0 ? (uv + 500) / 1000 : (uv - 500) / 1000);
}

uint16_t mvEntradaParaRaw(int32_t mv, const EscalaEntrada& e) {
  if (e.uvPorLsb == 0) return 0;
  const int64_t num = static_cast<int64_t>(mv) * 1000 - e.offsetUv;
  int64_t raw = num >= 0 ? (num + e.uvPorLsb / 2) / e.uvPorLsb : (num - e.uvPorLsb / 2) / e.uvPorLsb;
  if (raw < 0) raw = 0;
  if (raw > 4095) raw = 4095;
  return static_cast<uint16_t>(raw);
}

size_t demuxTipo1(const uint8_t* buf, size_t bytes, uint8_t canalSinal, uint16_t* sinal,
                  size_t maxSinal, uint8_t canalPot, uint16_t* pot) {
  size_t n = 0;
  for (size_t i = 0; i + 1 < bytes; i += 2) {
    const uint16_t palavra = static_cast<uint16_t>(buf[i] | (buf[i + 1] << 8));
    const uint8_t canal = static_cast<uint8_t>(palavra >> 12);
    const uint16_t dado = palavra & 0x0FFF;
    if (canal == canalSinal) {
      if (n < maxSinal) sinal[n++] = dado;
    } else if (canal == canalPot && pot != nullptr) {
      *pot = dado;
    }
  }
  return n;
}
