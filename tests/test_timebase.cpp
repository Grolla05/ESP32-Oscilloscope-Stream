#include "unity.h"
#include "timebase.h"

void setUp() {}
void tearDown() {}

static void test_tabela_crescente() {
  TEST_ASSERT_EQUAL_UINT32(50, TB_TDIV_US[0]);
  TEST_ASSERT_EQUAL_UINT32(100000, TB_TDIV_US[TB_QTD - 1]);
  for (int i = 1; i < TB_QTD; i++) TEST_ASSERT_GREATER_THAN_UINT32(TB_TDIV_US[i - 1], TB_TDIV_US[i]);
}

static void test_base_rapida_sem_decimacao() {
  PlanoTimebase p = planejaTimebase(50, 100000, 50, 10, 1024);  // 5 amostras/div
  TEST_ASSERT_EQUAL(1, p.decimacao);
  TEST_ASSERT_EQUAL(5, p.pontosPorDiv);
  TEST_ASSERT_EQUAL(50, p.totalPontos);
  TEST_ASSERT_EQUAL_UINT32(10000, p.dtNs);
}

static void test_base_exata_no_limite() {
  PlanoTimebase p = planejaTimebase(500, 100000, 50, 10, 1024);
  TEST_ASSERT_EQUAL(1, p.decimacao);
  TEST_ASSERT_EQUAL(500, p.totalPontos);
}

static void test_base_lenta_decima() {
  PlanoTimebase p = planejaTimebase(1000, 100000, 50, 10, 1024);
  TEST_ASSERT_EQUAL(2, p.decimacao);
  TEST_ASSERT_EQUAL(50, p.pontosPorDiv);
  TEST_ASSERT_EQUAL_UINT32(20000, p.dtNs);
  PlanoTimebase q = planejaTimebase(100000, 100000, 50, 10, 1024);
  TEST_ASSERT_EQUAL(200, q.decimacao);
  TEST_ASSERT_EQUAL_UINT32(2000000, q.dtNs);
}

static void test_decimacao_nao_inteira_preserva_tempo_por_div() {
  // 5 ms/div a 75 kSPS = 375 amostras/div -> dec 8, 47 pontos/div.
  PlanoTimebase p = planejaTimebase(5000, 75000, 50, 10, 1024);
  TEST_ASSERT_EQUAL(8, p.decimacao);
  TEST_ASSERT_EQUAL(47, p.pontosPorDiv);
  const double tdivReal = p.pontosPorDiv * static_cast<double>(p.dtNs) / 1000.0;  // us
  TEST_ASSERT_FLOAT_WITHIN(100.0f, 5000.0f, (float)tdivReal);  // erro < 2 %
}

static void test_max_pontos_aumenta_decimacao() {
  // Sem limite caberiam 100 pontos/div; com 500 no total, decima por 2.
  PlanoTimebase p = planejaTimebase(1000, 100000, 200, 10, 500);
  TEST_ASSERT_EQUAL(2, p.decimacao);
  TEST_ASSERT_EQUAL(500, p.totalPontos);
  TEST_ASSERT_EQUAL_UINT32(1000000, (uint32_t)p.pontosPorDiv * p.dtNs / 1);  // 1 ms/div em ns
}

static void test_entradas_invalidas() {
  PlanoTimebase p = planejaTimebase(1000, 0, 50, 10, 1024);
  TEST_ASSERT_EQUAL(1, p.decimacao);
  TEST_ASSERT_EQUAL(10, p.totalPontos);
}

static void test_pot_extremos() {
  TEST_ASSERT_EQUAL(0, potParaIndice(0, 255, TB_QTD, 40));
  TEST_ASSERT_EQUAL(TB_QTD - 1, potParaIndice(4095, 255, TB_QTD, 40));
  TEST_ASSERT_EQUAL(TB_QTD - 1, potParaIndice(9999, 0, TB_QTD, 40));
}

static void test_pot_histerese_subindo() {
  // Fronteira 0|1 em 4096/11 = 372.
  TEST_ASSERT_EQUAL(0, potParaIndice(380, 0, 11, 40));  // passou da fronteira, mas não da histerese
  TEST_ASSERT_EQUAL(1, potParaIndice(420, 0, 11, 40));
}

static void test_pot_histerese_descendo() {
  TEST_ASSERT_EQUAL(1, potParaIndice(360, 1, 11, 40));
  TEST_ASSERT_EQUAL(0, potParaIndice(320, 1, 11, 40));
}

static void test_pot_ruido_nao_alterna() {
  uint8_t idx = potParaIndice(372, 255, 11, 40);
  const uint8_t inicial = idx;
  for (int i = 0; i < 200; i++) idx = potParaIndice(static_cast<uint16_t>(372 + (i % 2 ? 25 : -25)), idx, 11, 40);
  TEST_ASSERT_EQUAL(inicial, idx);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_tabela_crescente);
  RUN_TEST(test_base_rapida_sem_decimacao);
  RUN_TEST(test_base_exata_no_limite);
  RUN_TEST(test_base_lenta_decima);
  RUN_TEST(test_decimacao_nao_inteira_preserva_tempo_por_div);
  RUN_TEST(test_max_pontos_aumenta_decimacao);
  RUN_TEST(test_entradas_invalidas);
  RUN_TEST(test_pot_extremos);
  RUN_TEST(test_pot_histerese_subindo);
  RUN_TEST(test_pot_histerese_descendo);
  RUN_TEST(test_pot_ruido_nao_alterna);
  return UNITY_END();
}
