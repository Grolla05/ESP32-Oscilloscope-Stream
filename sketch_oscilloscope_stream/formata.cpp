#include "formata.h"
#include <stdio.h>

void formataTdiv(uint32_t us, char* out, size_t cap) {
  if (cap == 0) return;
  if (us >= 1000 && us % 1000 == 0) snprintf(out, cap, "%lums", static_cast<unsigned long>(us / 1000));
  else if (us >= 1000) snprintf(out, cap, "%lu.%lums", static_cast<unsigned long>(us / 1000),
                                static_cast<unsigned long>((us % 1000) / 100));
  else snprintf(out, cap, "%luus", static_cast<unsigned long>(us));
}

void formataFreq(uint32_t mhz, bool valida, char* out, size_t cap) {
  if (cap == 0) return;
  if (!valida) { snprintf(out, cap, "---"); return; }
  const double hz = mhz / 1000.0;
  if (hz >= 10000.0) snprintf(out, cap, "%.2fkHz", hz / 1000.0);
  else if (hz >= 1000.0) snprintf(out, cap, "%.3fkHz", hz / 1000.0);
  else if (hz >= 100.0) snprintf(out, cap, "%.0fHz", hz);
  else snprintf(out, cap, "%.1fHz", hz);
}

void formataMv(int32_t mv, char* out, size_t cap) {
  if (cap == 0) return;
  const int32_t absMv = mv < 0 ? -mv : mv;
  if (absMv < 1000) snprintf(out, cap, "%ldmV", static_cast<long>(mv));
  else snprintf(out, cap, "%.2fV", mv / 1000.0);
}
