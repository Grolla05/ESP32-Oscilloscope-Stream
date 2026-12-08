#include "timebase.h"

const uint32_t TB_TDIV_US[TB_QTD] = {50,   100,  200,   500,   1000,  2000,
                                     5000, 10000, 20000, 50000, 100000};

PlanoTimebase planejaTimebase(uint32_t tdivUs, uint32_t fsHz, uint16_t ptsDivMax,
                              uint8_t divisoes, uint16_t maxPontos) {
  PlanoTimebase p{1, 1, divisoes, 0};
  if (fsHz == 0 || divisoes == 0 || ptsDivMax == 0) return p;
  const uint64_t amostrasPorDiv = (static_cast<uint64_t>(tdivUs) * fsHz + 500000ULL) / 1000000ULL;
  // Limite efetivo de pontos por divisão: o menor entre ptsDivMax e maxPontos/divisoes.
  uint64_t limite = ptsDivMax;
  if (maxPontos > 0 && maxPontos / divisoes < limite) limite = maxPontos / divisoes;
  if (limite == 0) limite = 1;
  uint64_t dec = 1;
  uint64_t ppd = amostrasPorDiv == 0 ? 1 : amostrasPorDiv;
  if (amostrasPorDiv > limite) {  // decima para caber, mantendo o tempo por divisão
    dec = (amostrasPorDiv + limite - 1) / limite;
    ppd = (amostrasPorDiv + dec / 2) / dec;
  }
  if (ppd == 0) ppd = 1;
  if (dec > 0xFFFF) dec = 0xFFFF;
  p.decimacao = static_cast<uint16_t>(dec);
  p.pontosPorDiv = static_cast<uint16_t>(ppd);
  p.totalPontos = static_cast<uint16_t>(ppd * divisoes);
  p.dtNs = static_cast<uint32_t>((dec * 1000000000ULL + fsHz / 2) / fsHz);
  return p;
}

uint8_t potParaIndice(uint16_t raw, uint8_t atual, uint8_t qtd, uint16_t histerese) {
  if (qtd == 0) return 0;
  if (raw > 4095) raw = 4095;
  uint32_t idx = static_cast<uint32_t>(raw) * qtd / 4096;
  if (idx >= qtd) idx = qtd - 1;
  if (atual >= qtd || idx == atual) return static_cast<uint8_t>(idx);
  if (idx > atual) {
    const uint32_t limite = static_cast<uint32_t>(atual + 1) * 4096 / qtd;
    return raw >= limite + histerese ? static_cast<uint8_t>(idx) : atual;
  }
  const uint32_t limite = static_cast<uint32_t>(atual) * 4096 / qtd;
  return static_cast<uint32_t>(raw) + histerese < limite ? static_cast<uint8_t>(idx) : atual;
}
