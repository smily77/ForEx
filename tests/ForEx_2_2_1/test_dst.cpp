// Host-Test für ForEx_2_2_1/DstRules.h
// Übersetzen und ausführen (aus diesem Ordner):
//   g++ -std=c++17 -Wall -Wextra -O1 -o test_dst test_dst.cpp && ./test_dst
//
// Sollwerte: dst_expected.h, aus der tz-Datenbank erzeugt von
// gen_dst_expected.py (neu erzeugen nach einem tzdata-Update).
// Geprüft wird stündlich über 20 Jahre und jede Umstellung auf die
// Sekunde genau (1 s davor, genau dann).

#include <cstdio>
#include <cstdint>

#include "../../ForEx_2_2_1/DstRules.h"
#include "dst_expected.h"

static int g_fail = 0, g_pass = 0;

static int32_t expectedOffset(const DstZone& z, int64_t t) {
  int32_t off = z.firstOffset;
  for (int i = 0; i < z.n && z.tr[i].utc <= t; i++) off = z.tr[i].offset;
  return off;
}

static void check(const DstZone& z, int32_t stdOff, int32_t dstOff, int64_t t) {
  int32_t want = expectedOffset(z, t);
  int32_t got  = dstIsActive(z.type, (uint32_t)t, stdOff) ? dstOff : stdOff;
  if (got == want) { g_pass++; return; }
  if (++g_fail <= 20) {
    int y, m, d, h;
    dstCivil((uint32_t)t, &y, &m, &d, &h);
    printf("FEHLER %s: %04d-%02d-%02d %02d UTC (t=%lld) Soll %d, Ist %d\n",
           z.name, y, m, d, h, (long long)t, (int)want, (int)got);
  }
}

int main() {
  // Hilfsfunktionen gegen bekannte Daten
  struct { int y, m, n, want; } nth[] = {
    {2026, 3, 2, 8}, {2026, 11, 1, 1}, {2027, 3, 2, 14}, {2026, 10, 1, 4}, {2028, 4, 1, 2} };
  for (auto& c : nth) {
    int got = dstNthSunday(c.y, c.m, c.n);
    if (got == c.want) g_pass++; else { g_fail++; printf("FEHLER nthSunday %d-%d #%d: %d\n", c.y, c.m, c.n, got); }
  }
  struct { int y, m, want; } last[] = { {2026, 3, 29}, {2026, 10, 25}, {2026, 9, 27}, {2027, 9, 26}, {2032, 2, 29} };
  for (auto& c : last) {
    int got = dstLastSunday(c.y, c.m);
    if (got == c.want) g_pass++; else { g_fail++; printf("FEHLER lastSunday %d-%d: %d\n", c.y, c.m, got); }
  }

  for (const DstZone& z : DST_ZONES) {
    int32_t lo = z.firstOffset, hi = z.firstOffset;
    for (int i = 0; i < z.n; i++) {
      if (z.tr[i].offset < lo) lo = z.tr[i].offset;
      if (z.tr[i].offset > hi) hi = z.tr[i].offset;
    }
    for (int64_t t = DST_RANGE_START; t < DST_RANGE_END; t += 3600) check(z, lo, hi, t);
    for (int i = 0; i < z.n; i++) {
      check(z, lo, hi, z.tr[i].utc - 1);
      check(z, lo, hi, z.tr[i].utc);
    }
  }
  printf("%d Pruefungen bestanden, %d fehlgeschlagen\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
