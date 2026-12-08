#pragma once
// Motor de captura de um quadro com pré-trigger (C++ puro, sem Arduino.h).
//
// Amostras (já decimadas) entram em um buffer circular. Depois de juntar o
// pré-trigger, a captura espera a borda do DetectorTrigger e completa o quadro
// com as amostras pós-trigger. No quadro linear final a amostra do trigger fica
// sempre na posição `preTrigger`.
//
// Modos: Auto (sem borda dentro de `autoTimeout` amostras, força um quadro, como
// o AUTO de um osciloscópio de bancada), Normal (só quadros com borda) e Unico
// (igual ao Normal; quem usa a captura para de rodar depois do primeiro quadro).
#include <stdint.h>
#include "trigger.h"

constexpr uint16_t CAPTURA_MAX = 1024;

enum class ModoTrigger : uint8_t { Auto = 0, Normal = 1, Unico = 2 };

struct ConfigCaptura {
  uint16_t    total       = 500;   // pontos no quadro (<= CAPTURA_MAX)
  uint16_t    preTrigger  = 100;   // pontos antes da borda (< total)
  ModoTrigger modo        = ModoTrigger::Auto;
  uint32_t    autoTimeout = 2000;  // amostras esperando a borda até forçar (modo Auto)
};

class Captura {
 public:
  Captura();
  void configura(const ConfigCaptura& cap, const ConfigTrigger& trig);
  void inicia();                    // começa um quadro novo
  bool alimenta(uint16_t amostra);  // true quando o quadro acabou de completar
  bool completo() const { return estado_ == Estado::Completo; }
  bool disparou() const { return disparou_; }  // false = quadro forçado pelo Auto
  uint16_t total() const { return cfg_.total; }
  uint16_t indiceTrigger() const { return cfg_.preTrigger; }
  const ConfigCaptura& config() const { return cfg_; }
  void copiaPara(uint16_t* destino) const;  // quadro linear, do mais antigo ao mais novo

 private:
  enum class Estado : uint8_t { Preenchendo, Aguardando, PosTrigger, Completo };
  void fecha(bool real);

  uint16_t        buf_[CAPTURA_MAX];
  ConfigCaptura   cfg_;
  DetectorTrigger det_;
  Estado          estado_ = Estado::Preenchendo;
  uint16_t        cabeca_ = 0;       // próxima posição de escrita
  uint16_t        preenchidos_ = 0;
  uint16_t        faltam_ = 0;       // amostras pós-trigger restantes
  uint32_t        espera_ = 0;
  bool            disparou_ = false;
};

// Média de blocos de `fator` amostras (decimação com filtro "box": reduz ruído
// e um pouco do aliasing quando a base de tempo é lenta).
class Decimador {
 public:
  explicit Decimador(uint16_t fator = 1) { configura(fator); }
  void configura(uint16_t fator);
  bool alimenta(uint16_t amostra, uint16_t& saida);  // true quando sai um ponto
  uint16_t fator() const { return fator_; }

 private:
  uint32_t soma_ = 0;
  uint16_t fator_ = 1;
  uint16_t cont_ = 0;
};
