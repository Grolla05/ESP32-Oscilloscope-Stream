#include "unity.h"
#include "frame.h"

void setUp() {}
void tearDown() {}

static CabecalhoFrame exemplo() {
  CabecalhoFrame c;
  c.flags = FLAG_DISPAROU | FLAG_RODANDO | FLAG_DESCIDA | FLAG_FREQ_VALIDA;
  c.n = 3;
  c.indiceTrigger = 1;
  c.dtNs = 20000;
  c.tdivUs = 1000;
  c.nivelTrigger = 2100;
  c.vminMv = -3300;
  c.vmaxMv = 3250;
  c.tdivIndice = 4;
  c.modo = 1;
  c.freqMilliHz = 1000123;
  c.seq = 0xA1B2C3D4;
  c.uvPorLsb = 3200;
  c.offsetUv = -6000000;
  return c;
}

static void test_tamanho() {
  TEST_ASSERT_EQUAL(40, tamanhoFrame(0));
  TEST_ASSERT_EQUAL(40 + 1000, tamanhoFrame(500));
}

static void test_ida_e_volta() {
  const uint16_t a[3] = {0, 2048, 4095};
  uint8_t buf[64];
  CabecalhoFrame c = exemplo();
  TEST_ASSERT_EQUAL(46, empacotaFrame(c, a, buf, sizeof buf));
  CabecalhoFrame d;
  uint16_t b[3] = {1, 1, 1};
  TEST_ASSERT_TRUE(desempacotaFrame(buf, 46, d, b, 3));
  TEST_ASSERT_EQUAL(c.flags, d.flags);
  TEST_ASSERT_EQUAL(3, d.n);
  TEST_ASSERT_EQUAL(1, d.indiceTrigger);
  TEST_ASSERT_EQUAL_UINT32(20000, d.dtNs);
  TEST_ASSERT_EQUAL_UINT32(1000, d.tdivUs);
  TEST_ASSERT_EQUAL(2100, d.nivelTrigger);
  TEST_ASSERT_EQUAL_INT16(-3300, d.vminMv);
  TEST_ASSERT_EQUAL_INT16(3250, d.vmaxMv);
  TEST_ASSERT_EQUAL(4, d.tdivIndice);
  TEST_ASSERT_EQUAL(1, d.modo);
  TEST_ASSERT_EQUAL_UINT32(1000123, d.freqMilliHz);
  TEST_ASSERT_EQUAL_HEX32(0xA1B2C3D4, d.seq);
  TEST_ASSERT_EQUAL_INT32(3200, d.uvPorLsb);
  TEST_ASSERT_EQUAL_INT32(-6000000, d.offsetUv);
  TEST_ASSERT_EQUAL_UINT16_ARRAY(a, b, 3);
}

static void test_layout_little_endian() {
  // O front-end em JS lê estes offsets com DataView(..., true): não podem mudar.
  const uint16_t a[3] = {0x0102, 0x0A0B, 0x0FFF};
  uint8_t buf[64];
  empacotaFrame(exemplo(), a, buf, sizeof buf);
  TEST_ASSERT_EQUAL('O', buf[0]);
  TEST_ASSERT_EQUAL('S', buf[1]);
  TEST_ASSERT_EQUAL(FRAME_VERSAO, buf[2]);
  TEST_ASSERT_EQUAL(3, buf[4]);
  TEST_ASSERT_EQUAL(0, buf[5]);
  TEST_ASSERT_EQUAL(0x20, buf[8]);    // 20000 = 0x4E20
  TEST_ASSERT_EQUAL(0x4E, buf[9]);
  TEST_ASSERT_EQUAL(0xD4, buf[28]);   // seq LSB primeiro
  TEST_ASSERT_EQUAL(0xA1, buf[31]);
  TEST_ASSERT_EQUAL(0x02, buf[40]);
  TEST_ASSERT_EQUAL(0x01, buf[41]);
  TEST_ASSERT_EQUAL(0xFF, buf[44]);
  TEST_ASSERT_EQUAL(0x0F, buf[45]);
}

static void test_buffer_pequeno_falha() {
  const uint16_t a[3] = {1, 2, 3};
  uint8_t buf[45];
  TEST_ASSERT_EQUAL(0, empacotaFrame(exemplo(), a, buf, sizeof buf));
  CabecalhoFrame c = exemplo();
  TEST_ASSERT_EQUAL(0, empacotaFrame(c, nullptr, buf, sizeof buf));
}

static void test_rejeita_frame_invalido() {
  const uint16_t a[3] = {1, 2, 3};
  uint8_t buf[64];
  empacotaFrame(exemplo(), a, buf, sizeof buf);
  CabecalhoFrame d;
  TEST_ASSERT_FALSE(desempacotaFrame(buf, 45, d, nullptr, 0));   // truncado
  TEST_ASSERT_FALSE(desempacotaFrame(buf, 39, d, nullptr, 0));   // sem cabeçalho
  buf[2] = 99;
  TEST_ASSERT_FALSE(desempacotaFrame(buf, 46, d, nullptr, 0));   // versão
  buf[2] = FRAME_VERSAO;
  buf[0] = 'X';
  TEST_ASSERT_FALSE(desempacotaFrame(buf, 46, d, nullptr, 0));   // assinatura
}

static void test_quadro_grande() {
  static uint16_t a[1024];
  static uint8_t buf[tamanhoFrame(1024)];
  for (int i = 0; i < 1024; i++) a[i] = static_cast<uint16_t>(i * 4);
  CabecalhoFrame c = exemplo();
  c.n = 1024;
  TEST_ASSERT_EQUAL(tamanhoFrame(1024), empacotaFrame(c, a, buf, sizeof buf));
  static uint16_t b[1024];
  CabecalhoFrame d;
  TEST_ASSERT_TRUE(desempacotaFrame(buf, sizeof buf, d, b, 1024));
  TEST_ASSERT_EQUAL_UINT16_ARRAY(a, b, 1024);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_tamanho);
  RUN_TEST(test_ida_e_volta);
  RUN_TEST(test_layout_little_endian);
  RUN_TEST(test_buffer_pequeno_falha);
  RUN_TEST(test_rejeita_frame_invalido);
  RUN_TEST(test_quadro_grande);
  return UNITY_END();
}
