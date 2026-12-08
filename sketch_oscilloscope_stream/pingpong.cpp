#include "pingpong.h"

int PingPong::pegaEscrita() {
  for (int i = 0; i < 2; i++)
    if (e_[i] == Est::Livre) { e_[i] = Est::Escrita; return i; }
  for (int i = 0; i < 2; i++)
    if (e_[i] == Est::Pronto) { e_[i] = Est::Escrita; descartados_++; return i; }
  return -1;
}

void PingPong::publica(int i) {
  if (i < 0 || i > 1 || e_[i] != Est::Escrita) return;
  if (e_[1 - i] == Est::Pronto) { e_[1 - i] = Est::Livre; descartados_++; }
  e_[i] = Est::Pronto;
}

void PingPong::cancelaEscrita(int i) {
  if (i >= 0 && i <= 1 && e_[i] == Est::Escrita) e_[i] = Est::Livre;
}

int PingPong::pegaLeitura() {
  for (int i = 0; i < 2; i++)
    if (e_[i] == Est::Pronto) { e_[i] = Est::Leitura; return i; }
  return -1;
}

void PingPong::liberaLeitura(int i) {
  if (i >= 0 && i <= 1 && e_[i] == Est::Leitura) e_[i] = Est::Livre;
}
