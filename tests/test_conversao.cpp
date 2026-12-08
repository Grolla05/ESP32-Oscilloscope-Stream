#include "unity.h"
#include "conversao.h"

void setUp() {}
void tearDown() {}

static void test_cal_dois_pontos() {
  CalAdc c = calDeDoisPontos(500, 550, 3500, 2950);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.8f, c.mvPorLsb);
  TEST_ASSERT_FLOAT_WITHIN(1e-2f, 150.0f, c.offsetMv);
  TEST_ASSERT_EQUAL_INT32(1750, adcParaMvPino(2000, c));
  CalAdc d = calDeDoisPontos(100, 1, 100, 2);  // pontos iguais: mantém padrão
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3300.0f / 4095.0f, d.mvPorLsb);
}

static void test_cal_padrao_ideal() {
  CalAdc c;
  TEST_ASSERT_EQUAL_INT32(0, adcParaMvPino(0, c));
  TEST_ASSERT_EQUAL_INT32(3300, adcParaMvPino(4095, c));
}

static void test_front_end_dos_resistores() {
  FrontEnd fe = frontEndDeResistores(33000, 22000, 22000, 3300);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.25f, fe.atenuacao);
  TEST_ASSERT_EQUAL_INT32(1650, fe.biasMv);
  TEST_ASSERT_EQUAL_INT32(0, pinoParaMvEntrada(1650, fe));
  TEST_ASSERT_EQUAL_INT32(4000, pinoParaMvEntrada(2650, fe));
  TEST_ASSERT_EQUAL_INT32(-6600, pinoParaMvEntrada(0, fe));
}

static void test_escala_combinada_bate_com_caminho_em_duas_etapas() {
  CalAdc c = calDeDoisPontos(500, 550, 3500, 2950);
  FrontEnd fe = frontEndDeResistores(33000, 22000, 22000, 3300);
  EscalaEntrada e = combinaEscala(c, fe);
  TEST_ASSERT_EQUAL_INT32(3200, e.uvPorLsb);
  TEST_ASSERT_EQUAL_INT32(-6000000, e.offsetUv);
  for (int raw = 0; raw <= 4095; raw += 91) {
    const int32_t direto = pinoParaMvEntrada(adcParaMvPino(static_cast<uint16_t>(raw), c), fe);
    TEST_ASSERT_INT32_WITHIN(5, direto, rawParaMvEntrada(static_cast<uint16_t>(raw), e));
  }
  TEST_ASSERT_EQUAL_INT32(0, rawParaMvEntrada(1875, e));
  TEST_ASSERT_EQUAL_INT32(7104, rawParaMvEntrada(4095, e));
}

static void test_mv_para_raw_ida_e_volta() {
  CalAdc c = calDeDoisPontos(500, 550, 3500, 2950);
  FrontEnd fe = frontEndDeResistores(33000, 22000, 22000, 3300);
  EscalaEntrada e = combinaEscala(c, fe);
  TEST_ASSERT_EQUAL(1875, mvEntradaParaRaw(0, e));
  for (int mv = -5000; mv <= 5000; mv += 250)
    TEST_ASSERT_INT32_WITHIN(2, mv, rawParaMvEntrada(mvEntradaParaRaw(mv, e), e));
  TEST_ASSERT_EQUAL(4095, mvEntradaParaRaw(100000, e));
  TEST_ASSERT_EQUAL(0, mvEntradaParaRaw(-100000, e));
}

static void test_demux_tipo1() {
  const uint8_t buf[] = {0x64, 0x60,   // canal 6, dado 100
                         0xA0, 0x7F,   // canal 7, dado 4000 (pot)
                         0xFF, 0x6F,   // canal 6, dado 4095
                         0x23, 0x31,   // canal 3 (ignorado)
                         0x05, 0x70,   // canal 7, dado 5 (último pot)
                         0x00};        // byte sobrando: ignorado
  uint16_t s[8];
  uint16_t pot = 0;
  TEST_ASSERT_EQUAL(2, demuxTipo1(buf, sizeof buf, 6, s, 8, 7, &pot));
  TEST_ASSERT_EQUAL(100, s[0]);
  TEST_ASSERT_EQUAL(4095, s[1]);
  TEST_ASSERT_EQUAL(5, pot);
}

static void test_demux_respeita_limite_e_pot_nulo() {
  const uint8_t buf[] = {0x01, 0x60, 0x02, 0x60, 0x03, 0x60};
  uint16_t s[2] = {0, 0};
  TEST_ASSERT_EQUAL(2, demuxTipo1(buf, sizeof buf, 6, s, 2, 7, nullptr));
  TEST_ASSERT_EQUAL(2, s[1]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_cal_dois_pontos);
  RUN_TEST(test_cal_padrao_ideal);
  RUN_TEST(test_front_end_dos_resistores);
  RUN_TEST(test_escala_combinada_bate_com_caminho_em_duas_etapas);
  RUN_TEST(test_mv_para_raw_ida_e_volta);
  RUN_TEST(test_demux_tipo1);
  RUN_TEST(test_demux_respeita_limite_e_pot_nulo);
  return UNITY_END();
}
