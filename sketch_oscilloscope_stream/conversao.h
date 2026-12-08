#pragma once
// Conversões ADC -> mV (no pino e na entrada do front-end), em C++ puro.
//
// Front-end (ver Esquemático/oscilloscope_stream.asc):
//   Vin --C1--R1--+-- (Rs 1k) --> GPIO34
//                 |
//            R2 (3V3) / R3 (GND)  -> polarização de 1,65 V
// Vpino = bias + atenuacao * Vin_ac, com atenuacao = (R2||R3) / (R1 + R2||R3).
#include <stdint.h>
#include <stddef.h>

struct CalAdc {             // reta: mV no pino = mvPorLsb * raw + offsetMv
  float mvPorLsb = 3300.0f / 4095.0f;
  float offsetMv = 0.0f;
};

struct FrontEnd {
  float   atenuacao = 0.25f;  // ganho do divisor (Vpino_ac / Vin_ac)
  int32_t biasMv    = 1650;   // tensão no pino com a entrada em 0 V
};

struct EscalaEntrada {      // mV na entrada = (raw * uvPorLsb + offsetUv) / 1000
  int32_t uvPorLsb;
  int32_t offsetUv;
};

// Reta por dois pontos (ex.: tirados da calibração eFuse do ESP-IDF).
CalAdc calDeDoisPontos(uint16_t raw1, int32_t mv1, uint16_t raw2, int32_t mv2);
int32_t adcParaMvPino(uint16_t raw, const CalAdc& cal);

FrontEnd frontEndDeResistores(float rSerie, float rTopo, float rBase, float vccMv);
int32_t pinoParaMvEntrada(int32_t mvPino, const FrontEnd& fe);

// Junta calibração do ADC e front-end numa única reta inteira (vai no frame
// binário para o navegador converter sem conhecer o hardware).
EscalaEntrada combinaEscala(const CalAdc& cal, const FrontEnd& fe);
int32_t rawParaMvEntrada(uint16_t raw, const EscalaEntrada& e);
uint16_t mvEntradaParaRaw(int32_t mv, const EscalaEntrada& e);  // saturado em 0..4095

// Separa o buffer do DMA (formato TYPE1 do ESP32: 16 bits por conversão,
// dado nos bits 0..11 e canal nos bits 12..15, little-endian).
// Amostras do `canalSinal` vão para `sinal` (até `maxSinal`); a última leitura do
// `canalPot` vai para *pot (se não for nulo). Retorna quantas amostras de sinal.
size_t demuxTipo1(const uint8_t* buf, size_t bytes, uint8_t canalSinal, uint16_t* sinal,
                  size_t maxSinal, uint8_t canalPot, uint16_t* pot);
