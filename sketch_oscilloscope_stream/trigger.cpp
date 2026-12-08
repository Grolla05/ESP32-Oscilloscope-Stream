#include "trigger.h"

DetectorTrigger::DetectorTrigger(const ConfigTrigger& cfg) : cfg_(cfg) {}

void DetectorTrigger::configura(const ConfigTrigger& cfg) {
  cfg_ = cfg;
  armado_ = false;
}

void DetectorTrigger::reinicia() { armado_ = false; }

bool DetectorTrigger::processa(uint16_t amostra) {
  const int32_t a = amostra;
  const int32_t nivel = cfg_.nivel;
  const int32_t h = cfg_.histerese;
  if (cfg_.borda == Borda::Subida) {
    if (!armado_) {
      if (a <= nivel - h) armado_ = true;
      return false;
    }
    if (a >= nivel) {
      armado_ = false;
      return true;
    }
    return false;
  }
  if (!armado_) {
    if (a >= nivel + h) armado_ = true;
    return false;
  }
  if (a <= nivel) {
    armado_ = false;
    return true;
  }
  return false;
}
