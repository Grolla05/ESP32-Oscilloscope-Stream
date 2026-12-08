#pragma once
// Base de tempo (time/div) em C++ puro (sem Arduino.h).
#include <stdint.h>

constexpr uint8_t DIVISOES_H   = 10;  // divisões horizontais da tela
constexpr uint8_t TB_QTD       = 11;
extern const uint32_t TB_TDIV_US[TB_QTD];  // 50 us/div ... 100 ms/div

struct PlanoTimebase {
  uint16_t decimacao;     // amostras do ADC por ponto do quadro
  uint16_t pontosPorDiv;  // pontos do quadro em cada divisão
  uint16_t totalPontos;   // pontos do quadro inteiro
  uint32_t dtNs;          // intervalo real entre dois pontos do quadro (ns)
};

// Calcula decimação e tamanho do quadro para mostrar `tdivUs` por divisão com o
// ADC rodando a `fsHz`, limitado a `ptsDivMax` pontos por divisão e `maxPontos`
// pontos no total. Base de tempo rápida demais para fsHz -> poucos pontos por
// divisão (no mínimo 1); lenta -> decimação por média.
PlanoTimebase planejaTimebase(uint32_t tdivUs, uint32_t fsHz, uint16_t ptsDivMax,
                              uint8_t divisoes, uint16_t maxPontos);

// Converte a leitura do potenciômetro (0..4095) em índice da tabela de time/div,
// com histerese nas fronteiras para o índice não "tremer" com o ruído do ADC.
uint8_t potParaIndice(uint16_t raw, uint8_t atual, uint8_t qtd, uint16_t histerese);
