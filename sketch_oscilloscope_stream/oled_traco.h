#pragma once
// Reduz um quadro para o traço da OLED (C++ puro): para cada coluna guarda o
// y do mínimo e do máximo das amostras daquela fatia, e o .ino desenha uma
// linha vertical entre eles (picos rápidos não somem na redução).
#include <stdint.h>

void reduzTraco(const uint16_t* a, uint16_t n, uint8_t colunas, uint8_t yTopo, uint8_t altura,
                uint16_t rawMin, uint16_t rawMax, uint8_t* ySup, uint8_t* yInf);
