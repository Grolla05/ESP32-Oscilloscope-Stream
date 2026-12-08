#pragma once
// Frame binário enviado pelo WebSocket (C++ puro). Tudo little-endian.
//
//  off  tam  campo
//   0    2   'O','S' (assinatura)
//   2    1   versão (1)
//   3    1   flags (FLAG_*)
//   4    2   n = número de amostras
//   6    2   índice do trigger no quadro (0xFFFF = sem trigger)
//   8    4   dtNs = intervalo entre amostras (ns)
//  12    4   tdivUs = time/div (us)
//  16    2   nível do trigger (LSB do ADC)
//  18    2   vmin (mV na entrada, int16)
//  20    2   vmax (mV na entrada, int16)
//  22    1   índice do time/div na tabela
//  23    1   modo do trigger (0 auto, 1 normal, 2 único)
//  24    4   frequência medida (mHz, 0 = inválida)
//  28    4   número de sequência do quadro
//  32    4   uvPorLsb  \  mV na entrada = (raw*uvPorLsb + offsetUv)/1000
//  36    4   offsetUv  /
//  40  2*n   amostras cruas do ADC (uint16)
#include <stdint.h>
#include <stddef.h>

constexpr uint8_t  FRAME_VERSAO     = 1;
constexpr size_t   FRAME_CABECALHO  = 40;
constexpr uint16_t FRAME_SEM_TRIGGER = 0xFFFF;

enum : uint8_t {
  FLAG_DISPAROU   = 1 << 0,
  FLAG_RODANDO    = 1 << 1,
  FLAG_FORCADO    = 1 << 2,
  FLAG_DESCIDA    = 1 << 3,
  FLAG_FREQ_VALIDA = 1 << 4,
};

struct CabecalhoFrame {
  uint8_t  flags = 0;
  uint16_t n = 0;
  uint16_t indiceTrigger = FRAME_SEM_TRIGGER;
  uint32_t dtNs = 0;
  uint32_t tdivUs = 0;
  uint16_t nivelTrigger = 0;
  int16_t  vminMv = 0;
  int16_t  vmaxMv = 0;
  uint8_t  tdivIndice = 0;
  uint8_t  modo = 0;
  uint32_t freqMilliHz = 0;
  uint32_t seq = 0;
  int32_t  uvPorLsb = 0;
  int32_t  offsetUv = 0;
};

constexpr size_t tamanhoFrame(uint16_t n) { return FRAME_CABECALHO + 2u * n; }

// Retorna bytes escritos, ou 0 se `cap` não comporta o frame.
size_t empacotaFrame(const CabecalhoFrame& c, const uint16_t* amostras, uint8_t* saida, size_t cap);
// Valida assinatura, versão e tamanho. `amostras` (opcional) recebe até c.n valores.
bool desempacotaFrame(const uint8_t* buf, size_t len, CabecalhoFrame& c, uint16_t* amostras, size_t maxAmostras);
