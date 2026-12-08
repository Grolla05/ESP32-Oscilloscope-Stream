#include "unity.h"
#include "oled_traco.h"

void setUp() {}
void tearDown() {}

static void test_extremos_mapeiam_topo_e_base() {
  uint16_t a[256];
  for (int i = 0; i < 256; i++) a[i] = i < 128 ? 0 : 4095;
  uint8_t s[128], f[128];
  reduzTraco(a, 256, 128, 16, 48, 0, 4095, s, f);
  TEST_ASSERT_EQUAL(63, s[0]);
  TEST_ASSERT_EQUAL(63, f[0]);
  TEST_ASSERT_EQUAL(16, s[127]);
  TEST_ASSERT_EQUAL(16, f[127]);
}

static void test_meio_da_escala() {
  uint16_t a[128];
  for (int i = 0; i < 128; i++) a[i] = 2048;
  uint8_t s[128], f[128];
  reduzTraco(a, 128, 128, 16, 48, 0, 4095, s, f);
  TEST_ASSERT_EQUAL(39, s[50]);
}

static void test_pico_estreito_nao_some() {
  uint16_t a[512];
  for (int i = 0; i < 512; i++) a[i] = 1000;
  a[301] = 4000;
  uint8_t s[128], f[128];
  reduzTraco(a, 512, 128, 0, 64, 0, 4095, s, f);
  TEST_ASSERT_LESS_THAN(s[10], s[75]);  // coluna 301*128/512 = 75 mostra o pico
  TEST_ASSERT_EQUAL(f[10], f[75]);
}

static void test_poucas_amostras_e_saturacao() {
  uint16_t a[10];
  for (int i = 0; i < 10; i++) a[i] = static_cast<uint16_t>(i * 400);
  uint8_t s[128], f[128];
  reduzTraco(a, 10, 128, 0, 64, 400, 3200, s, f);
  TEST_ASSERT_EQUAL(63, f[0]);   // 0 < rawMin: satura na base
  TEST_ASSERT_EQUAL(0, s[127]);  // 3600 > rawMax: satura no topo
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_extremos_mapeiam_topo_e_base);
  RUN_TEST(test_meio_da_escala);
  RUN_TEST(test_pico_estreito_nao_some);
  RUN_TEST(test_poucas_amostras_e_saturacao);
  return UNITY_END();
}
