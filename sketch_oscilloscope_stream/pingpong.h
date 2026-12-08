#pragma once
// Double buffer entre a task de amostragem (Core 1, escreve) e a task de rede
// (Core 0, lê). Só a lógica de estados, em C++ puro: no firmware cada chamada
// fica dentro de portENTER_CRITICAL. O escritor nunca bloqueia: se o leitor
// ainda não pegou o quadro pronto, ele é descartado e substituído pelo novo.
#include <stdint.h>

class PingPong {
 public:
  int  pegaEscrita();            // índice 0/1 para escrever, -1 se nenhum livre
  void publica(int i);           // quadro i pronto para leitura
  void cancelaEscrita(int i);    // devolve sem publicar
  int  pegaLeitura();            // índice do quadro pronto, -1 se não há
  void liberaLeitura(int i);
  uint32_t descartados() const { return descartados_; }

 private:
  enum class Est : uint8_t { Livre, Escrita, Pronto, Leitura };
  Est e_[2] = {Est::Livre, Est::Livre};
  uint32_t descartados_ = 0;
};
