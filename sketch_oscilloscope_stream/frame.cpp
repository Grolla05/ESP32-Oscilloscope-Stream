#include "frame.h"

static void p16(uint8_t* b, uint16_t v) { b[0] = v & 0xFF; b[1] = v >> 8; }
static void p32(uint8_t* b, uint32_t v) {
  for (int i = 0; i < 4; i++) b[i] = static_cast<uint8_t>(v >> (8 * i));
}
static uint16_t l16(const uint8_t* b) { return static_cast<uint16_t>(b[0] | (b[1] << 8)); }
static uint32_t l32(const uint8_t* b) {
  return static_cast<uint32_t>(b[0]) | (static_cast<uint32_t>(b[1]) << 8) |
         (static_cast<uint32_t>(b[2]) << 16) | (static_cast<uint32_t>(b[3]) << 24);
}

size_t empacotaFrame(const CabecalhoFrame& c, const uint16_t* amostras, uint8_t* s, size_t cap) {
  const size_t total = tamanhoFrame(c.n);
  if (s == nullptr || cap < total || (c.n > 0 && amostras == nullptr)) return 0;
  s[0] = 'O';
  s[1] = 'S';
  s[2] = FRAME_VERSAO;
  s[3] = c.flags;
  p16(s + 4, c.n);
  p16(s + 6, c.indiceTrigger);
  p32(s + 8, c.dtNs);
  p32(s + 12, c.tdivUs);
  p16(s + 16, c.nivelTrigger);
  p16(s + 18, static_cast<uint16_t>(c.vminMv));
  p16(s + 20, static_cast<uint16_t>(c.vmaxMv));
  s[22] = c.tdivIndice;
  s[23] = c.modo;
  p32(s + 24, c.freqMilliHz);
  p32(s + 28, c.seq);
  p32(s + 32, static_cast<uint32_t>(c.uvPorLsb));
  p32(s + 36, static_cast<uint32_t>(c.offsetUv));
  for (uint16_t i = 0; i < c.n; i++) p16(s + FRAME_CABECALHO + 2u * i, amostras[i]);
  return total;
}

bool desempacotaFrame(const uint8_t* b, size_t len, CabecalhoFrame& c, uint16_t* amostras, size_t maxAmostras) {
  if (b == nullptr || len < FRAME_CABECALHO) return false;
  if (b[0] != 'O' || b[1] != 'S' || b[2] != FRAME_VERSAO) return false;
  const uint16_t n = l16(b + 4);
  if (len < tamanhoFrame(n)) return false;
  c.flags = b[3];
  c.n = n;
  c.indiceTrigger = l16(b + 6);
  c.dtNs = l32(b + 8);
  c.tdivUs = l32(b + 12);
  c.nivelTrigger = l16(b + 16);
  c.vminMv = static_cast<int16_t>(l16(b + 18));
  c.vmaxMv = static_cast<int16_t>(l16(b + 20));
  c.tdivIndice = b[22];
  c.modo = b[23];
  c.freqMilliHz = l32(b + 24);
  c.seq = l32(b + 28);
  c.uvPorLsb = static_cast<int32_t>(l32(b + 32));
  c.offsetUv = static_cast<int32_t>(l32(b + 36));
  if (amostras != nullptr) {
    for (size_t i = 0; i < n && i < maxAmostras; i++) amostras[i] = l16(b + FRAME_CABECALHO + 2 * i);
  }
  return true;
}
