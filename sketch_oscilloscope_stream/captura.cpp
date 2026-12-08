#include "captura.h"

Captura::Captura() { configura(ConfigCaptura(), ConfigTrigger()); }

void Captura::configura(const ConfigCaptura& cap, const ConfigTrigger& trig) {
  cfg_ = cap;
  if (cfg_.total < 2) cfg_.total = 2;
  if (cfg_.total > CAPTURA_MAX) cfg_.total = CAPTURA_MAX;
  if (cfg_.preTrigger >= cfg_.total) cfg_.preTrigger = cfg_.total - 1;
  if (cfg_.autoTimeout == 0) cfg_.autoTimeout = 1;
  det_.configura(trig);
  inicia();
}

void Captura::inicia() {
  estado_ = Estado::Preenchendo;
  cabeca_ = 0;
  preenchidos_ = 0;
  faltam_ = 0;
  espera_ = 0;
  disparou_ = false;
  det_.reinicia();
}

void Captura::fecha(bool real) {
  disparou_ = real;
  faltam_ = cfg_.total - cfg_.preTrigger - 1;
  estado_ = faltam_ == 0 ? Estado::Completo : Estado::PosTrigger;
}

bool Captura::alimenta(uint16_t amostra) {
  if (estado_ == Estado::Completo) return false;

  buf_[cabeca_] = amostra;
  cabeca_ = (cabeca_ + 1) % cfg_.total;
  if (preenchidos_ < cfg_.total) preenchidos_++;

  const bool borda = det_.processa(amostra);  // sempre processa: arma já no pré-trigger

  if (estado_ == Estado::PosTrigger) {
    if (--faltam_ == 0) {
      estado_ = Estado::Completo;
      return true;
    }
    return false;
  }

  if (estado_ == Estado::Preenchendo) {
    if (preenchidos_ <= cfg_.preTrigger) return false;  // ainda sem pré-trigger suficiente
    estado_ = Estado::Aguardando;
  }

  // Aguardando a borda (esta amostra pode ser a do trigger).
  if (borda) {
    fecha(true);
  } else if (cfg_.modo == ModoTrigger::Auto && ++espera_ >= cfg_.autoTimeout) {
    fecha(false);
  } else {
    return false;
  }
  return estado_ == Estado::Completo;
}

void Captura::copiaPara(uint16_t* destino) const {
  const uint16_t n = cfg_.total;
  const uint16_t inicio = preenchidos_ == n ? cabeca_ : 0;
  const uint16_t validos = preenchidos_;
  for (uint16_t i = 0; i < validos; i++) destino[i] = buf_[(inicio + i) % n];
  for (uint16_t i = validos; i < n; i++) destino[i] = 0;
}

void Decimador::configura(uint16_t fator) {
  fator_ = fator == 0 ? 1 : fator;
  soma_ = 0;
  cont_ = 0;
}

bool Decimador::alimenta(uint16_t amostra, uint16_t& saida) {
  soma_ += amostra;
  if (++cont_ < fator_) return false;
  saida = static_cast<uint16_t>((soma_ + fator_ / 2) / fator_);
  soma_ = 0;
  cont_ = 0;
  return true;
}
