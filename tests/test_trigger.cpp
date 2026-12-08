#include "unity.h"
#include "trigger.h"
#include "sinais.h"

void setUp() {}
void tearDown() {}

static ConfigTrigger cfg(uint16_t nivel, uint16_t h, Borda b) {
  ConfigTrigger c; c.nivel = nivel; c.histerese = h; c.borda = b; return c;
}

static int contaDisparos(DetectorTrigger& d, const uint16_t* a, int n, int* primeiro = nullptr) {
  int c = 0;
  for (int i = 0; i < n; i++)
    if (d.processa(a[i])) { if (c == 0 && primeiro) *primeiro = i; c++; }
  return c;
}

static void test_subida_dispara_no_cruzamento() {
  DetectorTrigger d(cfg(2000, 20, Borda::Subida));
  const uint16_t a[] = {1000, 1500, 1990, 1999, 2000, 2500, 3000};
  int p = -1;
  TEST_ASSERT_EQUAL(1, contaDisparos(d, a, 7, &p));
  TEST_ASSERT_EQUAL(4, p);
}

static void test_nao_dispara_sem_armar() {
  // Começa acima do nível e nunca desce abaixo de nivel-hist: sem disparo.
  DetectorTrigger d(cfg(2000, 50, Borda::Subida));
  const uint16_t a[] = {2500, 2100, 1960, 2040, 2600};
  TEST_ASSERT_EQUAL(0, contaDisparos(d, a, 5));
}

static void test_descida_dispara_no_cruzamento() {
  DetectorTrigger d(cfg(2000, 20, Borda::Descida));
  const uint16_t a[] = {3000, 2500, 2010, 2000, 1500, 1000, 2500, 1900};
  int p = -1;
  TEST_ASSERT_EQUAL(2, contaDisparos(d, a, 8, &p));
  TEST_ASSERT_EQUAL(3, p);
}

static void test_histerese_rejeita_ruido_no_nivel() {
  // Sinal parado no nível com ruído de +-15 LSB: histerese 30 não dispara nunca.
  uint16_t a[2000];
  Ruido r;
  for (int i = 0; i < 2000; i++) a[i] = static_cast<uint16_t>(2000 + r.prox(15));
  DetectorTrigger d(cfg(2000, 30, Borda::Subida));
  TEST_ASSERT_EQUAL(0, contaDisparos(d, a, 2000));
  // Sem histerese (1 LSB) o mesmo ruído gera muitos disparos falsos.
  DetectorTrigger s(cfg(2000, 1, Borda::Subida));
  TEST_ASSERT_GREATER_THAN(100, contaDisparos(s, a, 2000));
}

static void test_senoide_ruidosa_um_disparo_por_periodo() {
  uint16_t a[1000];
  senoide(a, 1000, 2048, 1000, 100, PI_D, 40, 7);  // 10 períodos começando descendo, ruído +-40
  DetectorTrigger d(cfg(2048, 100, Borda::Subida));
  TEST_ASSERT_EQUAL(10, contaDisparos(d, a, 1000));
}

static void test_quadrada_bordas_de_descida() {
  uint16_t a[400];
  quadrada(a, 400, 500, 3500, 80, 0.5, 20, 3);   // 5 períodos
  DetectorTrigger d(cfg(2000, 50, Borda::Descida));
  int p = -1;
  TEST_ASSERT_EQUAL(5, contaDisparos(d, a, 400, &p));
  TEST_ASSERT_EQUAL(40, p);  // primeira descida no meio do primeiro período
}

static void test_reinicia_desarma() {
  DetectorTrigger d(cfg(2000, 20, Borda::Subida));
  d.processa(100);
  TEST_ASSERT_TRUE(d.armado());
  d.reinicia();
  TEST_ASSERT_FALSE(d.armado());
  TEST_ASSERT_FALSE(d.processa(3000));  // precisa armar de novo
}

static void test_nivel_nos_extremos_sem_overflow() {
  DetectorTrigger d(cfg(0, 30, Borda::Subida));       // nunca arma (0-30 < 0)
  TEST_ASSERT_FALSE(d.processa(0));
  TEST_ASSERT_FALSE(d.processa(4095));
  DetectorTrigger e(cfg(4095, 30, Borda::Descida));   // nunca arma (4095+30 > 4095)
  TEST_ASSERT_FALSE(e.processa(4095));
  TEST_ASSERT_FALSE(e.processa(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_subida_dispara_no_cruzamento);
  RUN_TEST(test_nao_dispara_sem_armar);
  RUN_TEST(test_descida_dispara_no_cruzamento);
  RUN_TEST(test_histerese_rejeita_ruido_no_nivel);
  RUN_TEST(test_senoide_ruidosa_um_disparo_por_periodo);
  RUN_TEST(test_quadrada_bordas_de_descida);
  RUN_TEST(test_reinicia_desarma);
  RUN_TEST(test_nivel_nos_extremos_sem_overflow);
  return UNITY_END();
}
