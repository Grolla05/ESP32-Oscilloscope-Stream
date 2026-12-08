#include "unity.h"
#include "pingpong.h"

void setUp() {}
void tearDown() {}

static void test_fluxo_normal() {
  PingPong pp;
  TEST_ASSERT_EQUAL(-1, pp.pegaLeitura());
  int w = pp.pegaEscrita();
  TEST_ASSERT_TRUE(w == 0 || w == 1);
  pp.publica(w);
  int r = pp.pegaLeitura();
  TEST_ASSERT_EQUAL(w, r);
  TEST_ASSERT_EQUAL(-1, pp.pegaLeitura());
  pp.liberaLeitura(r);
  TEST_ASSERT_EQUAL(0u, pp.descartados());
}

static void test_escritor_nunca_usa_buffer_em_leitura() {
  PingPong pp;
  int w = pp.pegaEscrita();
  pp.publica(w);
  int r = pp.pegaLeitura();
  for (int i = 0; i < 10; i++) {  // leitor lento: escritor gira no outro buffer
    int w2 = pp.pegaEscrita();
    TEST_ASSERT_NOT_EQUAL(r, w2);
    TEST_ASSERT_NOT_EQUAL(-1, w2);
    pp.publica(w2);
  }
  pp.liberaLeitura(r);
  TEST_ASSERT_EQUAL(9u, pp.descartados());  // 10 publicados, só o último fica
  TEST_ASSERT_NOT_EQUAL(-1, pp.pegaLeitura());
}

static void test_publicar_novo_descarta_pronto_antigo() {
  PingPong pp;
  int a = pp.pegaEscrita();
  pp.publica(a);
  int b = pp.pegaEscrita();
  TEST_ASSERT_NOT_EQUAL(a, b);
  pp.publica(b);
  TEST_ASSERT_EQUAL(1u, pp.descartados());
  TEST_ASSERT_EQUAL(b, pp.pegaLeitura());  // leitor recebe sempre o mais novo
}

static void test_cancela_e_indices_invalidos() {
  PingPong pp;
  int w = pp.pegaEscrita();
  pp.cancelaEscrita(w);
  TEST_ASSERT_EQUAL(-1, pp.pegaLeitura());
  pp.publica(5);
  pp.publica(-1);
  pp.liberaLeitura(7);
  pp.publica(1 - w);  // não estava em escrita: ignorado
  TEST_ASSERT_EQUAL(-1, pp.pegaLeitura());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_fluxo_normal);
  RUN_TEST(test_escritor_nunca_usa_buffer_em_leitura);
  RUN_TEST(test_publicar_novo_descarta_pronto_antigo);
  RUN_TEST(test_cancela_e_indices_invalidos);
  return UNITY_END();
}
