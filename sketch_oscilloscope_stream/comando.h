#pragma once
// Comandos de texto que o navegador manda pelo WebSocket (C++ puro).
//   tdiv=<índice 0..TB_QTD-1>   nivel=<0..4095>   hist=<1..500>
//   borda=sub|desc              modo=auto|normal|unico
//   run=0|1                     ger=<0..40000 Hz>  (0 desliga o sinal de teste)
#include <stdint.h>
#include <stddef.h>

enum class TipoComando : uint8_t { Invalido, Timebase, Nivel, Histerese, Borda, Modo, Rodar, Gerador };

struct Comando {
  TipoComando tipo = TipoComando::Invalido;
  int32_t valor = 0;  // Borda: 0 sub, 1 desc. Modo: 0 auto, 1 normal, 2 único.
};

Comando parseComando(const char* txt, size_t len);
