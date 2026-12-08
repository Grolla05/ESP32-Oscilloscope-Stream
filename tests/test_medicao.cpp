#include "unity.h"
#include "medicao.h"
#include "sinais.h"

void setUp() {}
void tearDown() {}

static void test_senoide_1khz_a_100ksps() {
  uint16_t a[500];
  senoide(a, 500, 2048, 1000, 100, PI_D);
  Medicao m = medir(a, 500, 10000);
  TEST_ASSERT_TRUE(m.freqValida);
  TEST_ASSERT_UINT32_WITHIN(1000000 / 200, 1000000, m.freqMilliHz);  // 0,5 %
  TEST_ASSERT_UINT32_WITHIN(5000, 1000000, m.periodoNs);
  TEST_ASSERT_UINT_WITHIN(2, 1048, m.minimo);
  TEST_ASSERT_UINT_WITHIN(2, 3048, m.maximo);
  TEST_ASSERT_UINT_WITHIN(5, 2048, m.media);
}

static void test_periodo_nao_inteiro_usa_interpolacao() {
  uint16_t a[1000];
  senoide(a, 1000, 2048, 1500, 73.3);
  Medicao m = medir(a, 1000, 10000);
  const double esperado = 100000.0 / 73.3 * 1000.0;  // mHz
  TEST_ASSERT_TRUE(m.freqValida);
  TEST_ASSERT_FLOAT_WITHIN((float)(esperado * 0.002), (float)esperado, (float)m.freqMilliHz);
}

static void test_quadrada_ciclo_25() {
  uint16_t a[800];
  quadrada(a, 800, 300, 3800, 160, 0.25);  // 625 Hz a 100 kSPS
  Medicao m = medir(a, 800, 10000);
  TEST_ASSERT_TRUE(m.freqValida);
  TEST_ASSERT_UINT32_WITHIN(625000 / 100, 625000, m.freqMilliHz);
  TEST_ASSERT_EQUAL(300, m.minimo);
  TEST_ASSERT_EQUAL(3800, m.maximo);
}

static void test_senoide_ruidosa() {
  uint16_t a[1000];
  senoide(a, 1000, 2048, 1000, 50, 0, 40, 9);  // 2 kHz, ruído +-40 LSB
  Medicao m = medir(a, 1000, 10000);
  TEST_ASSERT_TRUE(m.freqValida);
  TEST_ASSERT_UINT32_WITHIN(2000000 / 100, 2000000, m.freqMilliHz);
}

static void test_dc_sem_frequencia() {
  uint16_t a[300];
  for (int i = 0; i < 300; i++) a[i] = 1234;
  Medicao m = medir(a, 300, 10000);
  TEST_ASSERT_FALSE(m.freqValida);
  TEST_ASSERT_EQUAL(1234, m.minimo);
  TEST_ASSERT_EQUAL(1234, m.maximo);
  TEST_ASSERT_EQUAL_UINT32(0, m.freqMilliHz);
}

static void test_amplitude_pequena_invalida() {
  uint16_t a[500];
  senoide(a, 500, 2048, 10, 50);  // 20 LSB pico a pico < 40
  TEST_ASSERT_FALSE(medir(a, 500, 10000).freqValida);
}

static void test_menos_de_dois_periodos_invalida() {
  uint16_t a[150];
  senoide(a, 150, 2048, 1000, 100, PI_D);  // só uma borda de subida
  TEST_ASSERT_FALSE(medir(a, 150, 10000).freqValida);
}

static void test_entrada_vazia() {
  Medicao m = medir(nullptr, 0, 10000);
  TEST_ASSERT_FALSE(m.freqValida);
  const uint16_t b[] = {0, 4095};
  Medicao n = medir(b, 2, 10000);
  TEST_ASSERT_EQUAL(2048, n.media);
  TEST_ASSERT_FALSE(n.freqValida);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_senoide_1khz_a_100ksps);
  RUN_TEST(test_periodo_nao_inteiro_usa_interpolacao);
  RUN_TEST(test_quadrada_ciclo_25);
  RUN_TEST(test_senoide_ruidosa);
  RUN_TEST(test_dc_sem_frequencia);
  RUN_TEST(test_amplitude_pequena_invalida);
  RUN_TEST(test_menos_de_dois_periodos_invalida);
  RUN_TEST(test_entrada_vazia);
  return UNITY_END();
}
