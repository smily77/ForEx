// Sommerzeitregeln – ForEx_2_2_1
// Hardwareunabhängig (kein TimeLib), damit der Host-Test
// tests/ForEx_2_2_1/test_dst.cpp exakt diesen Code prüft.
//
// DST-Typen wie in AirportDatabase.h:
//   1 = EU: letzter Sonntag März 01:00 UTC bis letzter Sonntag Oktober 01:00 UTC
//   2 = US: zweiter Sonntag März 02:00 bis erster Sonntag November 02:00 (Ortszeit)
//   3 = AU: erster Sonntag Oktober 02:00 bis erster Sonntag April 03:00 (Ortszeit)
//   4 = NZ: letzter Sonntag September 02:00 bis erster Sonntag April 03:00 (Ortszeit)
// Die Ortszeit-Regeln werden in lokaler Standardzeit ausgewertet
// (Ende 02:00/03:00 Sommerzeit = 01:00/02:00 Standardzeit), damit gilt
// die Umstellung stundengenau für jede Zone des Typs.

#ifndef DST_RULES_H
#define DST_RULES_H

#include <stdint.h>

// Wochentag 0 = Sonntag … 6 = Samstag (Sakamoto)
static inline int dstWeekday(int y, int m, int d) {
  static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static inline int dstDaysInMonth(int y, int m) {
  static const int n[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  return (m == 2 && leap) ? 29 : n[m - 1];
}

// Tag des n-ten Sonntags (n >= 1) bzw. des letzten Sonntags im Monat
static inline int dstNthSunday(int y, int m, int n) {
  return 1 + (7 - dstWeekday(y, m, 1)) % 7 + 7 * (n - 1);
}
static inline int dstLastSunday(int y, int m) {
  int last = dstDaysInMonth(y, m);
  return last - dstWeekday(y, m, last);
}

// Sekunden seit 1970 (UTC, bis 2106) -> Jahr, Monat, Tag, Stunde.
// Nur 32-Bit-Arithmetik: 64-Bit-Division zöge Code aus libgcc ins
// knappe IRAM. Algorithmus: H. Hinnant, civil_from_days (ab 1970 genügt
// die Ära ab 0000-03-01 ohne negative Werte).
static inline void dstCivil(uint32_t t, int* y, int* m, int* d, int* h) {
  uint32_t days = t / 86400u;
  *h = (int)((t % 86400u) / 3600u);
  days += 719468u;
  uint32_t era = days / 146097u;
  uint32_t doe = days - era * 146097u;
  uint32_t yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
  uint32_t doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
  uint32_t mp  = (5u * doy + 2u) / 153u;
  *d = (int)(doy - (153u * mp + 2u) / 5u + 1u);
  *m = (int)(mp < 10u ? mp + 3u : mp - 9u);
  *y = (int)(yoe + era * 400u) + (*m <= 2);
}

// Vergleichsschlüssel Monat/Tag/Stunde innerhalb eines Jahres
static inline int32_t dstKey(int m, int d, int h) { return (m * 100 + d) * 100 + h; }

// true, wenn zum UTC-Zeitpunkt utc in einer Zone mit Standard-Offset
// stdOffset (Sekunden) und DST-Typ type Sommerzeit gilt.
static inline bool dstIsActive(uint8_t type, uint32_t utc, int32_t stdOffset) {
  if (type < 1 || type > 4) return false;
  int y, m, d, h;
  // EU: UTC-Regel; sonst lokale Standardzeit
  dstCivil(type == 1 ? utc : (uint32_t)((int32_t)utc + stdOffset), &y, &m, &d, &h);
  int32_t k = dstKey(m, d, h);
  switch (type) {
    case 1: return k >= dstKey(3,  dstLastSunday(y, 3), 1) &&
                   k <  dstKey(10, dstLastSunday(y, 10), 1);
    case 2: return k >= dstKey(3,  dstNthSunday(y, 3, 2), 2) &&
                   k <  dstKey(11, dstNthSunday(y, 11, 1), 1);
    case 3: return k >= dstKey(10, dstNthSunday(y, 10, 1), 2) ||
                   k <  dstKey(4,  dstNthSunday(y, 4, 1), 2);
    case 4: return k >= dstKey(9,  dstLastSunday(y, 9), 2) ||
                   k <  dstKey(4,  dstNthSunday(y, 4, 1), 2);
  }
  return false;
}

#endif
