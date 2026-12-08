#include "unity.h"
#include "formata.h"

void setUp() {}
void tearDown() {}

static void test_tdiv() {
  char b[12];
  formataTdiv(50, b, sizeof b);     TEST_ASSERT_EQUAL_STRING("50us", b);
  formataTdiv(1000, b, sizeof b);   TEST_ASSERT_EQUAL_STRING("1ms", b);
  formataTdiv(100000, b, sizeof b); TEST_ASSERT_EQUAL_STRING("100ms", b);
  formataTdiv(2500, b, sizeof b);   TEST_ASSERT_EQUAL_STRING("2.5ms", b);
}

static void test_freq() {
  char b[12];
  formataFreq(0, false, b, sizeof b);        TEST_ASSERT_EQUAL_STRING("---", b);
  formataFreq(50000, true, b, sizeof b);     TEST_ASSERT_EQUAL_STRING("50.0Hz", b);
  formataFreq(440000, true, b, sizeof b);    TEST_ASSERT_EQUAL_STRING("440Hz", b);
  formataFreq(1000000, true, b, sizeof b);   TEST_ASSERT_EQUAL_STRING("1.000kHz", b);
  formataFreq(12345000, true, b, sizeof b);  TEST_ASSERT_EQUAL_STRING("12.35kHz", b);
}

static void test_mv() {
  char b[12];
  formataMv(850, b, sizeof b);    TEST_ASSERT_EQUAL_STRING("850mV", b);
  formataMv(-3300, b, sizeof b);  TEST_ASSERT_EQUAL_STRING("-3.30V", b);
  formataMv(0, b, sizeof b);      TEST_ASSERT_EQUAL_STRING("0mV", b);
}

static void test_buffer_curto_trunca_com_terminador() {
  char b[4] = {'x', 'x', 'x', 'x'};
  formataFreq(1000000, true, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("1.0", b);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_tdiv);
  RUN_TEST(test_freq);
  RUN_TEST(test_mv);
  RUN_TEST(test_buffer_curto_trunca_com_terminador);
  return UNITY_END();
}
