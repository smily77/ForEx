// Host-Test für ForEx_2_2_1/SmsLogic.h
// Übersetzen und ausführen (aus diesem Ordner):
//   g++ -std=c++17 -Wall -Wextra -O1 -o test_sms test_sms.cpp && ./test_sms
//
// Getestet wird exakt der Code, der auch auf dem ESP8266 läuft. Die
// PROGMEM-Makros werden hier durch gewöhnliche Speicherzugriffe ersetzt.
// Die PDU-Testdaten sind künstlich erzeugt bzw. echte Modemdaten mit
// ersetzter Absendernummer (+41 00 000 00 00).

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

typedef uint8_t byte;
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define memcpy_P memcpy

#include "../../ForEx_2_2_1/SmsLogic.h"

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...) do { if (cond) g_pass++; else { g_fail++; \
  printf("FEHLER %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// Standardbelegung des Sketches (muss ForEx_2_2_1.ino entsprechen)
static const char DEF[7][4] = { "ZRH", "DXB", "SIN", "IAD", "SYD", "BLR", "SFO" };

// ------------------------------------------------------------
// Hilfen
// ------------------------------------------------------------
static SmsCmdResult parse(const char* raw, const char cur[7][4] = DEF) {
  // Simuliert den Weg Modem → Faltung → Normalisierung für reinen ASCII-
  // oder UTF-8-Text (UTF-8 wird hier zu UCS2-Codepunkten zerlegt).
  char buf[SMS_TEXT_MAX];
  size_t o = 0;
  const unsigned char* s = (const unsigned char*)raw;
  while (*s) {
    uint16_t cp;
    if (*s < 0x80) cp = *s++;
    else if ((*s & 0xE0) == 0xC0) { cp = (uint16_t)(((s[0] & 0x1F) << 6) | (s[1] & 0x3F)); s += 2; }
    else { cp = (uint16_t)(((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F)); s += 3; }
    char c = smsFoldUcs2(cp);
    if (c) smsPutFolded(c, buf, sizeof(buf), &o);
  }
  buf[o] = 0;
  smsNormalize(buf);
  SmsCmdResult r;
  smsParseCommand(buf, cur, r);
  return r;
}

static bool sameAsDefault(const SmsCmdResult& r, const char cur[7][4] = DEF) {
  return memcmp(r.codes, cur, sizeof(r.codes)) == 0;
}

// Erwartet Änderung genau der Position pos auf code (sonst alles gleich)
static void expectSet(const char* txt, int pos, const char* code, const char cur[7][4] = DEF) {
  SmsCmdResult r = parse(txt, cur);
  bool ok = (r.type == CMD_CHANGE || r.type == CMD_UNCHANGED) && strcmp(r.codes[pos], code) == 0;
  for (int q = 0; q <= 6; q++) if (q != pos && strcmp(r.codes[q], cur[q]) != 0) ok = false;
  CHECK(ok, "'%s' -> Pos %d = %s erwartet (Typ %d, Pos = %s)", txt, pos, code, r.type, r.codes[pos]);
}

static void expectReject(const char* txt, const char cur[7][4] = DEF) {
  SmsCmdResult r = parse(txt, cur);
  CHECK(r.type == CMD_REJECT && sameAsDefault(r, cur), "'%s' muss abgelehnt werden (Typ %d)", txt, r.type);
}

// ---- PDU-Erzeugung für Tests ------------------------------------------
static std::string hx(int b) { char t[3]; snprintf(t, 3, "%02X", b & 0xFF); return t; }

static std::string pduHead(int fo, int dcs, const char* scts = "62212221104140") {
  // SCA +41794999000, Absender +41000000000 (11 Ziffern)
  return std::string("07911497949900F0") + hx(fo) + "0B911400000000F0" + "00" + hx(dcs) + scts;
}

// GSM-7: Septette (bereits im GSM-Alphabet) packen; udh = Kopf-Oktette
static std::string pduGsm7(const std::vector<int>& sept, const std::vector<int>& udh = {},
                           const char* scts = "62212221104140") {
  int fo = 0x04 | (udh.empty() ? 0 : 0x40);
  size_t udhSept = udh.empty() ? 0 : ((udh.size() + 1) * 8 + 6) / 7;
  size_t total = udhSept + sept.size();
  std::vector<int> bytes((total * 7 + 7) / 8, 0);
  if (!udh.empty()) { bytes[0] = (int)udh.size(); for (size_t i = 0; i < udh.size(); i++) bytes[i + 1] = udh[i]; }
  for (size_t k = 0; k < sept.size(); k++) {
    size_t bit = (udhSept + k) * 7;
    bytes[bit / 8] |= (sept[k] << (bit % 8)) & 0xFF;
    if (bit % 8 > 1) bytes[bit / 8 + 1] |= sept[k] >> (8 - bit % 8);
  }
  std::string s = pduHead(fo, 0x00, scts) + hx((int)total);
  for (int b : bytes) s += hx(b);
  return s;
}

static std::vector<int> ascii7(const char* t) { std::vector<int> v; while (*t) v.push_back(*t++); return v; }

static std::string pduUcs2(const std::vector<uint16_t>& cps, const std::vector<int>& udh = {}) {
  int fo = 0x04 | (udh.empty() ? 0 : 0x40);
  std::string ud;
  if (!udh.empty()) { ud += hx((int)udh.size()); for (int b : udh) ud += hx(b); }
  for (uint16_t c : cps) ud += hx(c >> 8) + hx(c);
  return pduHead(fo, 0x08) + hx((int)ud.size() / 2) + ud;
}

static std::vector<uint16_t> utf8cp(const char* raw) {
  std::vector<uint16_t> v; const unsigned char* s = (const unsigned char*)raw;
  while (*s) {
    if (*s < 0x80) v.push_back(*s++);
    else if ((*s & 0xE0) == 0xC0) { v.push_back((uint16_t)(((s[0] & 0x1F) << 6) | (s[1] & 0x3F))); s += 2; }
    else { v.push_back((uint16_t)(((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F))); s += 3; }
  }
  return v;
}

static int tpduLen(const std::string& pdu) { return (int)pdu.size() / 2 - 8; }   // SCA-Teil = 8 Oktette

static SmsPduResult dec(const std::string& pdu, char* out, SmsPduInfo& info, int len = -2) {
  return smsDecodePdu(pdu.c_str(), len == -2 ? tpduLen(pdu) : len, out, SMS_TEXT_MAX, info);
}

// ------------------------------------------------------------
int main() {
  // ---- Datenbank und Verzeichnis ----------------------------------------
  for (int i = 0; i < 7; i++) CHECK(smsAirportExists(DEF[i]), "Standardcode %s fehlt", DEF[i]);
  for (int i = 0; i < CITY_ALIASES_SIZE; i++) {
    CHECK(smsAirportExists(CITY_ALIASES[i].code), "Alias %s -> %s nicht in DB", CITY_ALIASES[i].key, CITY_ALIASES[i].code);
    CHECK(strlen(CITY_ALIASES[i].key) < CITY_KEY_LEN, "Schluessel zu lang");
    for (const char* c = CITY_ALIASES[i].key; *c; c++)
      CHECK((*c >= 'a' && *c <= 'z') || *c == ' ', "Schluessel '%s' nicht normalisiert", CITY_ALIASES[i].key);
    for (int j = i + 1; j < CITY_ALIASES_SIZE; j++)
      CHECK(strcmp(CITY_ALIASES[i].key, CITY_ALIASES[j].key) != 0, "Schluessel '%s' doppelt", CITY_ALIASES[i].key);
  }
  for (int i = 0; i < AIRPORT_DATABASE_SIZE; i++)
    for (int j = i + 1; j < AIRPORT_DATABASE_SIZE; j++)
      CHECK(strcmp(AIRPORT_DATABASE[i].code, AIRPORT_DATABASE[j].code) != 0, "Code %s doppelt", AIRPORT_DATABASE[i].code);
  CHECK(!smsAirportExists("DBX"), "DBX muss entfernt sein");

  // ---- Verbindliche Zuordnungen -----------------------------------------
  struct { const char* name; const char* code; } must[] = {
    {"london","LHR"},{"sao paulo","GRU"},{"san paulo","GRU"},{"tokio","HND"},{"tokyo","HND"},
    {"new york","JFK"},{"bangalore","BLR"},{"bengaluru","BLR"},{"singapur","SIN"},{"singapore","SIN"},
    {"san francisco","SFO"} };
  for (auto& m : must) {
    char c[4];
    CHECK(smsCityLookup(m.name, strlen(m.name), c) && strcmp(c, m.code) == 0, "%s -> %s", m.name, m.code);
  }

  // ---- Abschnitt 4.1: Beispiele -----------------------------------------
  expectSet("London auf eins", 1, "LHR");
  expectSet("London auf 1", 1, "LHR");
  expectSet("London auf Position eins", 1, "LHR");
  expectSet("London auf Position 1", 1, "LHR");
  expectSet("San Paulo auf Position sechs", 6, "GRU");
  expectSet("São Paulo auf Position 6.", 6, "GRU");
  expectSet("Tokio auf Position drei", 3, "HND");
  expectSet("New York auf Position zwei", 2, "JFK");
  expectSet("San Francisco auf Position vier", 4, "SFO");
  expectSet("Bengaluru auf Position fünf", 5, "BLR");   // Standard ist schon BLR → unverändert
  CHECK(parse("Bengaluru auf Position fünf").type == CMD_UNCHANGED, "unveraendert erwartet");

  // ---- Gleichwertigkeit Kurz/Lang, Ziffer/Zahlwort für jede Position -----
  const char* words[7] = { "", "eins", "zwei", "drei", "vier", "fünf", "sechs" };
  for (int p = 1; p <= 6; p++) {
    char t[64];
    snprintf(t, sizeof t, "Tokio auf %d", p);            expectSet(t, p, "HND");
    snprintf(t, sizeof t, "Tokio auf %s", words[p]);     expectSet(t, p, "HND");
    snprintf(t, sizeof t, "Tokio auf Position %d", p);   expectSet(t, p, "HND");
    snprintf(t, sizeof t, "Tokio auf Position %s", words[p]); expectSet(t, p, "HND");
  }
  expectSet("London auf fuenf", 5, "LHR");
  expectSet("London auf funf", 5, "LHR");
  expectSet("London auf FÜNF", 5, "LHR");

  // ---- Schreibweisen ------------------------------------------------------
  expectSet("São Paulo auf sechs.", 6, "GRU");
  expectSet("New York auf 2", 2, "JFK");
  expectSet("London, auf eins!", 1, "LHR");
  expectSet("London , auf eins?", 1, "LHR");
  expectSet("  sAN   paulo, auf Position SECHS! ", 6, "GRU");
  expectSet("Sa\xCC\x83o Paulo auf 6", 6, "GRU");     // zerlegtes ã (a + U+0303)
  expectSet("São Paulo auf Position sechs", 6, "GRU");  // echter Siri-Text vom 22.12.2026
  expectSet("Zürich auf 1", 1, "ZRH");
  expectSet("Mexiko-Stadt auf 4", 4, "MEX");
  expectSet("Washington DC auf 3", 3, "IAD");

  // ---- Diktat: Ablehnungen ------------------------------------------------
  const char* bad[] = {
    "London auf", "London 1", "London auf 7", "London auf Position Position 1",
    "London auf eins zwei", "London auf Position sieben", "London auf Position 1 und 2",
    "London", "auf Position 3", "Ich fliege nach London auf Position 1",
    "London auf sieben", "London auf 0", "London auf Position", "Londn auf 1",
    "London auf 1..", "London auf 1!!", "London, auf, eins", "London; auf 1",
    "TZ London auf 1", "London auf Pos 1", "Lon don auf 1", "London auf €1",
    "Guten Tag, wie geht es?", "", "   ", "Paris auf eins, bitte"
  };
  for (const char* b : bad) expectReject(b);

  // ---- Technische Syntax --------------------------------------------------
  expectSet("TZ 3 HND", 3, "HND");
  expectSet("tz 3 hnd", 3, "HND");
  expectSet("  TZ   3   HND  ", 3, "HND");
  expectSet("TZ 3 NRT", 3, "NRT");
  expectSet("TZ DXB LHR", 1, "LHR");
  {
    SmsCmdResult r = parse("TZ 1 LHR 3 HND 6 JFK");
    CHECK(r.type == CMD_CHANGE && !strcmp(r.codes[1], "LHR") && !strcmp(r.codes[3], "HND") &&
          !strcmp(r.codes[6], "JFK") && r.changedMask == ((1 << 1) | (1 << 3) | (1 << 6)), "Mehrfach");
    r = parse("TZ DXB LHR SIN HND");
    CHECK(r.type == CMD_CHANGE && !strcmp(r.codes[1], "LHR") && !strcmp(r.codes[2], "HND"), "Codes ersetzen");
    r = parse("TZ 1 LHR SIN HND");
    CHECK(r.type == CMD_CHANGE && !strcmp(r.codes[1], "LHR") && !strcmp(r.codes[2], "HND"), "Gemischt");
    // Quelle bezieht sich auf die Belegung VOR der SMS
    r = parse("TZ DXB SIN SIN DXB");
    CHECK(r.type == CMD_CHANGE && !strcmp(r.codes[1], "SIN") && !strcmp(r.codes[2], "DXB"), "Tausch");
    r = parse("TZ RESET");
    CHECK(r.type == CMD_RESET && sameAsDefault(r), "RESET");
    r = parse("tz reset.");
    CHECK(r.type == CMD_RESET, "reset.");
    r = parse("TZ 3 IAD");
    CHECK(r.type == CMD_UNCHANGED && r.changedMask == 0, "identisch");
  }
  const char* badTz[] = {
    "TZ 0 HND", "TZ 7 HND", "TZ", "TZ 3", "TZ 3 HND 4", "TZ 3 HND 4 XXX", "TZ 1 HND 1 LHR",
    "TZ 1 HND DXB LHR", "TZ LHR HND", "TZ RESET 1 HND", "TZ RESET RESET", "TZ 3 DBX",
    "TZ 3 HNDX", "TZ 3, HND", "TZ3 HND", "TZ 33 HND", "TZ 3 HN", "TZ 3 London", "TZ 3 tokio",
  };
  for (const char* b : badTz) expectReject(b);
  {
    // mehrfach belegter Code: Quelle per Code mehrdeutig, per Position möglich
    char dup[7][4] = { "ZRH", "LHR", "LHR", "IAD", "SYD", "BLR", "SFO" };
    expectReject("TZ LHR HND", dup);
    expectSet("TZ 2 HND", 2, "HND", dup);
    expectReject("TZ 1 HND XYZ LHR", dup);
  }

  // ---- PDU: echte Modemdaten (Absender ersetzt) --------------------------
  char out[SMS_TEXT_MAX];
  SmsPduInfo info;
  {
    std::string p1 = "07911497949900F0040B911400000000F000006221220285924018"
                     "CCB79BFC7683C2753308FA9EA7E9E9B71B544EBBE7";
    CHECK(dec(p1, out, info) == PDU_OK && !strcmp(out, "london auf position eins"), "PDU GSM7 echt: '%s'", out);
    std::string p2 = "07911497949900F0040B911400000000F0000862212212107140380053"
                     "00E3006F0020005000610075006C006F002000610075006600200050006F00730069"
                     "00740069006F006E002000730065006300680073";
    CHECK(dec(p2, out, info) == PDU_OK && !strcmp(out, "sao paulo auf position sechs"), "PDU UCS2 echt: '%s'", out);
    // Mehrteil (Teil 4/4 einer alten Service-SMS, 16-Bit-Referenz)
    std::string p3 = "07911497949900F44406D035180E000862018251520140270608046FE6040400670072006F00730020004D006F00620069006C00650020005400650061006D";
    CHECK(dec(p3, out, info, 55) == PDU_MULTIPART, "Mehrteil erkannt");
    // Abgeschnitten
    CHECK(dec(p1.substr(0, p1.size() - 2), out, info, 40) == PDU_INCOMPLETE, "abgeschnitten");
    CHECK(dec(p1, out, info, 39) == PDU_INCOMPLETE, "Laengenangabe falsch");
    std::string p1x = p1; p1x[20] = 'G';
    CHECK(dec(p1x, out, info, 40) == PDU_INCOMPLETE, "Nicht-Hex-Zeichen");
    CHECK(dec(std::string(""), out, info, 0) == PDU_INCOMPLETE, "leer");
  }
  // ---- PDU: künstlich erzeugte Fälle --------------------------------------
  {
    std::vector<int> s = ascii7("London auf f");
    s.push_back(0x7E); s.push_back('n'); s.push_back('f');           // ü im GSM-Alphabet
    std::string p = pduGsm7(s);
    CHECK(dec(p, out, info) == PDU_OK && !strcmp(out, "london auf funf"), "GSM7 ue: '%s'", out);
    SmsCmdResult r; smsNormalize(out); smsParseCommand(out, DEF, r);
    CHECK(r.type == CMD_CHANGE && !strcmp(r.codes[5], "LHR"), "GSM7 Befehl");

    std::vector<int> e = ascii7("TZ 3 HND "); e.push_back(0x1B); e.push_back(0x65);   // €
    p = pduGsm7(e);
    CHECK(dec(p, out, info) == PDU_OK && strchr(out, SMS_BAD_CHAR), "Euro -> ungueltig");
    smsNormalize(out); smsParseCommand(out, DEF, r);
    CHECK(r.type == CMD_REJECT, "Euro-Befehl ablehnen");

    // GSM7 mit Benutzerkopf aber einteilig (Füllbits)
    p = pduGsm7(ascii7("TZ 3 HND"), { 0x00, 0x03, 0x11, 0x01, 0x01 });
    CHECK(dec(p, out, info) == PDU_OK && !strcmp(out, "tz 3 hnd"), "UDH einteilig: '%s'", out);
    p = pduGsm7(ascii7("TZ 3 HND"), { 0x00, 0x03, 0x11, 0x02, 0x01 });
    CHECK(dec(p, out, info) == PDU_MULTIPART && info.concatRef == 0x11, "GSM7 Mehrteil");

    p = pduUcs2(utf8cp("São Paulo auf fünf ü ö"));
    CHECK(dec(p, out, info) == PDU_OK && !strcmp(out, "sao paulo auf funf u o"), "UCS2 Umlaute: '%s'", out);
    p = pduUcs2(utf8cp("Tokio auf 3 \xF0\x9F\x98\x80"));                // Emoji
    CHECK(dec(p, out, info) == PDU_OK, "Emoji dekodiert");
    smsNormalize(out); smsParseCommand(out, DEF, r);
    CHECK(r.type == CMD_REJECT, "Emoji -> ablehnen");

    // 8-Bit-Daten und komprimierte Daten
    std::string b8 = pduHead(0x04, 0x04) + "02ABCD";
    CHECK(dec(b8, out, info) == PDU_BAD, "8-Bit");
    std::string cmp = pduHead(0x04, 0x20) + "01AB";
    CHECK(dec(cmp, out, info) == PDU_BAD, "komprimiert");
    // Statusbericht statt DELIVER
    std::string st = pduHead(0x06, 0x00) + "00";
    CHECK(dec(st, out, info) == PDU_BAD, "kein DELIVER");

    // Zeitstempel: späterer Zeitpunkt → grösserer Schlüssel
    SmsPduInfo a, b;
    dec(pduGsm7(ascii7("x"), {}, "62212221104140"), out, a);
    dec(pduGsm7(ascii7("x"), {}, "62212221105440"), out, b);
    CHECK(b.sctsKey > a.sctsKey, "Zeitstempelordnung");
    dec(pduGsm7(ascii7("x"), {}, "72101021104140"), out, b);           // 2027-01-01
    CHECK(b.sctsKey > a.sctsKey, "Jahreswechsel");
    CHECK(dec(pduGsm7(ascii7("x"), {}, "62312221104140"), out, b) == PDU_BAD, "Monat 13");

    // Überlange UCS2-Nachricht passt nie in den Puffer → BAD statt Teilbefehl
    std::vector<uint16_t> lng(70, 0x00DF);                              // 70 × ß = 140 Zeichen
    CHECK(dec(pduUcs2(lng), out, info) == PDU_OK && strlen(out) == 140, "maximale UCS2-SMS passt");
    std::string pl = pduUcs2(lng);
    char small[50];
    CHECK(smsDecodePdu(pl.c_str(), tpduLen(pl), small, sizeof small, info) == PDU_BAD, "Ueberlauf -> BAD");
    std::vector<int> g160(160, 'a');
    CHECK(dec(pduGsm7(g160), out, info) == PDU_OK && strlen(out) == 160, "maximale GSM7-SMS passt");
  }

  // ---- EEPROM-Abbild -----------------------------------------------------
  {
    TzStore s; memset(&s, 0, sizeof s);
    s.magic = TZ_STORE_MAGIC; s.version = TZ_STORE_VERSION; s.custom = 1;
    for (int i = 0; i < 6; i++) memcpy(s.codes[i], DEF[i + 1], 4);
    s.crc = tzStoreCrc(s);
    CHECK(tzStoreValid(s), "gueltiges Abbild");
    TzStore t = s; t.crc ^= 1;                      CHECK(!tzStoreValid(t), "CRC defekt");
    t = s; t.codes[2][1] = 'X'; t.crc = tzStoreCrc(t); CHECK(!tzStoreValid(t), "unbekannter Code");
    t = s; t.codes[0][3] = 'A'; t.crc = tzStoreCrc(t); CHECK(!tzStoreValid(t), "nicht nullterminiert");
    t = s; t.version = 2; t.crc = tzStoreCrc(t);      CHECK(!tzStoreValid(t), "Version");
    t = s; t.magic = 0xFFFFFFFF;                      CHECK(!tzStoreValid(t), "leerer Flash");
    memset(&t, 0xFF, sizeof t);                       CHECK(!tzStoreValid(t), "geloeschter Sektor");
    CHECK(smsCrc32((const uint8_t*)"123456789", 9) == 0xCBF43926UL, "CRC32-Pruefwert");
  }

  // ---- Anzeigedauer ------------------------------------------------------
  CHECK(!smsOverlayExpired(1000 + 19999, 1000, 20000), "19999 ms sichtbar");
  CHECK(smsOverlayExpired(1000 + 20000, 1000, 20000), "20000 ms vorbei");
  CHECK(!smsOverlayExpired(4999, 0, 5000) && smsOverlayExpired(5000, 0, 5000), "5 s");
  CHECK(!smsOverlayExpired(0xFFFFFF00UL + 19999, 0xFFFFFF00UL, 20000), "Ueberlauf millis sichtbar");
  CHECK(smsOverlayExpired(0xFFFFFF00UL + 20000, 0xFFFFFF00UL, 20000), "Ueberlauf millis vorbei");

  printf("%d Pruefungen bestanden, %d fehlgeschlagen\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
