#pragma once
// Textos curtos para a OLED (C++ puro). Sempre terminam em '\0'.
#include <stdint.h>
#include <stddef.h>

void formataTdiv(uint32_t us, char* out, size_t cap);                  // "50us", "1ms", "100ms"
void formataFreq(uint32_t milliHz, bool valida, char* out, size_t cap); // "---", "50.0Hz", "1.000kHz"
void formataMv(int32_t mv, char* out, size_t cap);                     // "850mV", "-3.30V"
