#include "unity.h"
#include <stdio.h>
#include <string.h>
#include "comando.h"
#include "timebase.h"

void setUp() {}
void tearDown() {}

static Comando p(const char* s) { return parseComando(s, strlen(s)); }

static void test_numericos() {
  TEST_ASSERT_EQUAL(TipoComando::Timebase, p("tdiv=3").tipo);
  TEST_ASSERT_EQUAL(3, p("tdiv=3").valor);
  TEST_ASSERT_EQUAL(TipoComando::Nivel, p("nivel=4095").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Histerese, p("hist=30").tipo);
  TEST_ASSERT_EQUAL(1, p("run=1").valor);
  TEST_ASSERT_EQUAL(TipoComando::Rodar, p("run=0").tipo);
  TEST_ASSERT_EQUAL(1000, p("ger=1000").valor);
  TEST_ASSERT_EQUAL(TipoComando::Gerador, p("ger=0").tipo);
}

static void test_palavras() {
  TEST_ASSERT_EQUAL(TipoComando::Borda, p("borda=sub").tipo);
  TEST_ASSERT_EQUAL(0, p("borda=sub").valor);
  TEST_ASSERT_EQUAL(1, p("borda=desc").valor);
  TEST_ASSERT_EQUAL(0, p("modo=auto").valor);
  TEST_ASSERT_EQUAL(1, p("modo=normal").valor);
  TEST_ASSERT_EQUAL(2, p("modo=unico").valor);
  TEST_ASSERT_EQUAL(TipoComando::Modo, p("modo=unico\r\n").tipo);  // fim de linha tolerado
}

static void test_fora_da_faixa() {
  char s[16];
  snprintf(s, sizeof s, "tdiv=%d", TB_QTD);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p(s).tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("tdiv=-1").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("nivel=4096").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("hist=0").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("run=2").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("ger=40001").tipo);
}

static void test_malformados() {
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("tdiv").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("tdiv=").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("tdiv=3x").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("borda=cima").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("xyz=1").tipo);
  TEST_ASSERT_EQUAL(TipoComando::Invalido, p("nivel=0000000000000000000000000001").tipo);  // >= 32 bytes
  TEST_ASSERT_EQUAL(TipoComando::Invalido, parseComando(nullptr, 3).tipo);
}

static void test_sem_terminador_nulo() {
  const char buf[] = {'r', 'u', 'n', '=', '1', 'X', 'X'};
  Comando c = parseComando(buf, 5);  // payload do WebSocket não termina em '\0'
  TEST_ASSERT_EQUAL(TipoComando::Rodar, c.tipo);
  TEST_ASSERT_EQUAL(1, c.valor);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_numericos);
  RUN_TEST(test_palavras);
  RUN_TEST(test_fora_da_faixa);
  RUN_TEST(test_malformados);
  RUN_TEST(test_sem_terminador_nulo);
  return UNITY_END();
}
