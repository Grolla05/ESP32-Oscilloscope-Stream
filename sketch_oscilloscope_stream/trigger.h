#pragma once
// Detector de trigger por borda com histerese, em C++ puro (sem Arduino.h).
// Recebe amostras cruas do ADC (0..4095) uma a uma.
//
// Borda de subida: o detector "arma" quando o sinal desce abaixo de
// (nivel - histerese) e dispara na primeira amostra >= nivel.
// Borda de descida: arma acima de (nivel + histerese), dispara em <= nivel.
// A histerese impede que o ruído em torno do nível gere disparos repetidos.
#include <stdint.h>

enum class Borda : uint8_t { Subida = 0, Descida = 1 };

struct ConfigTrigger {
  uint16_t nivel     = 2048;  // em LSB do ADC
  uint16_t histerese = 30;    // em LSB do ADC
  Borda    borda     = Borda::Subida;
};

class DetectorTrigger {
 public:
  explicit DetectorTrigger(const ConfigTrigger& cfg = ConfigTrigger());

  void configura(const ConfigTrigger& cfg);
  void reinicia();                 // desarma (espera o sinal cruzar a histerese de novo)
  bool processa(uint16_t amostra); // true na amostra em que a borda acontece
  bool armado() const { return armado_; }
  const ConfigTrigger& config() const { return cfg_; }

 private:
  ConfigTrigger cfg_;
  bool armado_ = false;
};
