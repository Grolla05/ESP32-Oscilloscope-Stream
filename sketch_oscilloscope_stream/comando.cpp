#include "comando.h"
#include <string.h>
#include <stdlib.h>
#include "timebase.h"

static bool inteiro(const char* s, int32_t minimo, int32_t maximo, int32_t& out) {
  if (*s == '\0') return false;
  char* fim = nullptr;
  const long v = strtol(s, &fim, 10);
  if (fim == s || *fim != '\0' || v < minimo || v > maximo) return false;
  out = static_cast<int32_t>(v);
  return true;
}

Comando parseComando(const char* txt, size_t len) {
  Comando c;
  if (txt == nullptr || len == 0 || len >= 32) return c;
  char buf[32];
  memcpy(buf, txt, len);
  buf[len] = '\0';
  while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r' || buf[len - 1] == ' ')) buf[--len] = '\0';
  char* igual = strchr(buf, '=');
  if (igual == nullptr) return c;
  *igual = '\0';
  const char* chave = buf;
  const char* val = igual + 1;
  int32_t v = 0;

  if (strcmp(chave, "tdiv") == 0 && inteiro(val, 0, TB_QTD - 1, v)) {
    c.tipo = TipoComando::Timebase;
  } else if (strcmp(chave, "nivel") == 0 && inteiro(val, 0, 4095, v)) {
    c.tipo = TipoComando::Nivel;
  } else if (strcmp(chave, "hist") == 0 && inteiro(val, 1, 500, v)) {
    c.tipo = TipoComando::Histerese;
  } else if (strcmp(chave, "run") == 0 && inteiro(val, 0, 1, v)) {
    c.tipo = TipoComando::Rodar;
  } else if (strcmp(chave, "ger") == 0 && inteiro(val, 0, 40000, v)) {
    c.tipo = TipoComando::Gerador;
  } else if (strcmp(chave, "borda") == 0) {
    if (strcmp(val, "sub") == 0) { c.tipo = TipoComando::Borda; v = 0; }
    else if (strcmp(val, "desc") == 0) { c.tipo = TipoComando::Borda; v = 1; }
  } else if (strcmp(chave, "modo") == 0) {
    if (strcmp(val, "auto") == 0) { c.tipo = TipoComando::Modo; v = 0; }
    else if (strcmp(val, "normal") == 0) { c.tipo = TipoComando::Modo; v = 1; }
    else if (strcmp(val, "unico") == 0) { c.tipo = TipoComando::Modo; v = 2; }
  }
  if (c.tipo != TipoComando::Invalido) c.valor = v;
  return c;
}
