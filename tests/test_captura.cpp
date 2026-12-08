#include "unity.h"
#include "captura.h"
#include "sinais.h"

void setUp() {}
void tearDown() {}

static ConfigCaptura cc(uint16_t total, uint16_t pre, ModoTrigger m, uint32_t to = 1000) {
  ConfigCaptura c; c.total = total; c.preTrigger = pre; c.modo = m; c.autoTimeout = to; return c;
}
static ConfigTrigger ct(uint16_t nivel, uint16_t h, Borda b = Borda::Subida) {
  ConfigTrigger c; c.nivel = nivel; c.histerese = h; c.borda = b; return c;
}

// Alimenta até completar; retorna quantas amostras foram usadas (-1 se não completou).
static int alimentaAte(Captura& cap, const uint16_t* a, int n) {
  for (int i = 0; i < n; i++)
    if (cap.alimenta(a[i])) return i + 1;
  return -1;
}

static void test_trigger_fica_na_posicao_pre() {
  uint16_t a[3000];
  senoide(a, 3000, 2048, 1500, 137, 1.0, 10, 5);
  Captura cap;
  cap.configura(cc(500, 100, ModoTrigger::Normal), ct(2048, 80));
  TEST_ASSERT_GREATER_THAN(0, alimentaAte(cap, a, 3000));
  TEST_ASSERT_TRUE(cap.completo());
  TEST_ASSERT_TRUE(cap.disparou());
  uint16_t q[500];
  cap.copiaPara(q);
  const uint16_t t = cap.indiceTrigger();
  TEST_ASSERT_EQUAL(100, t);
  TEST_ASSERT_GREATER_OR_EQUAL(2048, q[t]);   // amostra do trigger >= nível
  TEST_ASSERT_LESS_THAN(2048, q[t - 1]);      // anterior abaixo: borda de subida
}

static void test_quadro_linear_e_continuo() {
  // Rampa 0,1,2,...: o quadro copiado tem que ser 500 valores consecutivos.
  uint16_t a[2000];
  for (int i = 0; i < 2000; i++) a[i] = static_cast<uint16_t>(i % 4096);
  Captura cap;
  cap.configura(cc(500, 50, ModoTrigger::Normal), ct(1200, 10));
  const int usados = alimentaAte(cap, a, 2000);
  TEST_ASSERT_GREATER_THAN(0, usados);
  uint16_t q[500];
  cap.copiaPara(q);
  for (int i = 1; i < 500; i++) TEST_ASSERT_EQUAL(q[i - 1] + 1, q[i]);
  TEST_ASSERT_EQUAL(1200, q[50]);
  TEST_ASSERT_EQUAL(usados - 1, q[499]);
}

static void test_normal_sem_borda_nao_completa() {
  uint16_t a[5000];
  for (int i = 0; i < 5000; i++) a[i] = 1000;  // DC, nunca cruza
  Captura cap;
  cap.configura(cc(200, 20, ModoTrigger::Normal, 100), ct(2048, 30));
  TEST_ASSERT_EQUAL(-1, alimentaAte(cap, a, 5000));
  TEST_ASSERT_FALSE(cap.completo());
}

static void test_auto_forca_quadro_sem_borda() {
  uint16_t a[5000];
  for (int i = 0; i < 5000; i++) a[i] = 1000;
  Captura cap;
  cap.configura(cc(200, 20, ModoTrigger::Auto, 300), ct(2048, 30));
  const int usados = alimentaAte(cap, a, 5000);
  // 20 de pré + 1 (início da espera) + 299 de espera + 179 pós = 500
  TEST_ASSERT_EQUAL(20 + 300 + 179, usados);
  TEST_ASSERT_FALSE(cap.disparou());
}

static void test_auto_com_borda_dispara_de_verdade() {
  uint16_t a[2000];
  quadrada(a, 2000, 500, 3500, 100);
  Captura cap;
  cap.configura(cc(300, 30, ModoTrigger::Auto, 5000), ct(2000, 50));
  TEST_ASSERT_GREATER_THAN(0, alimentaAte(cap, a, 2000));
  TEST_ASSERT_TRUE(cap.disparou());
}

static void test_reinicia_captura_seguinte() {
  uint16_t a[4000];
  senoide(a, 4000, 2048, 1000, 200);
  Captura cap;
  cap.configura(cc(400, 100, ModoTrigger::Normal), ct(2048, 50));
  int pos = alimentaAte(cap, a, 4000);
  TEST_ASSERT_GREATER_THAN(0, pos);
  TEST_ASSERT_FALSE(cap.alimenta(2048));  // completo: ignora até reiniciar
  cap.inicia();
  int pos2 = alimentaAte(cap, a + pos, 4000 - pos);
  TEST_ASSERT_GREATER_THAN(0, pos2);
  TEST_ASSERT_TRUE(cap.disparou());
}

static void test_configuracao_saturada() {
  Captura cap;
  cap.configura(cc(5000, 6000, ModoTrigger::Normal), ct(2048, 10));
  TEST_ASSERT_EQUAL(CAPTURA_MAX, cap.total());
  TEST_ASSERT_EQUAL(CAPTURA_MAX - 1, cap.indiceTrigger());
}

static void test_pre_zero_dispara_na_primeira_amostra() {
  Captura cap;
  cap.configura(cc(10, 0, ModoTrigger::Normal), ct(2000, 10));
  TEST_ASSERT_FALSE(cap.alimenta(100));   // arma
  for (int i = 0; i < 9; i++) cap.alimenta(3000);  // dispara + 8 pós
  TEST_ASSERT_FALSE(cap.completo());
  TEST_ASSERT_TRUE(cap.alimenta(3000));            // 9ª pós completa
  TEST_ASSERT_TRUE(cap.completo());
}

static void test_decimador_media() {
  Decimador d(4);
  uint16_t s = 0;
  TEST_ASSERT_FALSE(d.alimenta(10, s));
  TEST_ASSERT_FALSE(d.alimenta(20, s));
  TEST_ASSERT_FALSE(d.alimenta(30, s));
  TEST_ASSERT_TRUE(d.alimenta(41, s));
  TEST_ASSERT_EQUAL(25, s);  // (101 + 2) / 4
  Decimador um(0);           // 0 vira 1: passa direto
  TEST_ASSERT_TRUE(um.alimenta(4095, s));
  TEST_ASSERT_EQUAL(4095, s);
}

static void test_decimador_reduz_ruido() {
  Ruido r;
  Decimador d(16);
  int maxDesvio = 0;
  for (int i = 0; i < 1600; i++) {
    uint16_t s;
    if (d.alimenta(static_cast<uint16_t>(2000 + r.prox(40)), s)) {
      const int dv = s > 2000 ? s - 2000 : 2000 - s;
      if (dv > maxDesvio) maxDesvio = dv;
    }
  }
  TEST_ASSERT_LESS_THAN(25, maxDesvio);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_trigger_fica_na_posicao_pre);
  RUN_TEST(test_quadro_linear_e_continuo);
  RUN_TEST(test_normal_sem_borda_nao_completa);
  RUN_TEST(test_auto_forca_quadro_sem_borda);
  RUN_TEST(test_auto_com_borda_dispara_de_verdade);
  RUN_TEST(test_reinicia_captura_seguinte);
  RUN_TEST(test_configuracao_saturada);
  RUN_TEST(test_pre_zero_dispara_na_primeira_amostra);
  RUN_TEST(test_decimador_media);
  RUN_TEST(test_decimador_reduz_ruido);
  return UNITY_END();
}
