// SmsLogic.h – ForEx_2_2_1
// Hardwareunabhängige SMS-Logik: PDU-Dekodierung, Textnormalisierung,
// Befehlsparser (technische TZ-Syntax und Siri-Diktat), CRC32 und
// Prüfung des EEPROM-Abbilds.
//
// Die Datei braucht weder TFT noch Modem und wird deshalb unverändert
// auch vom Host-Test (tests/ForEx_2_2_1/) übersetzt. Auf dem Host müssen
// vor dem #include die PROGMEM-Ersatzmakros definiert sein.
//
// Keine dynamischen Speicherzuweisungen, keine Rekursion, keine Strings.

#ifndef SMS_LOGIC_H
#define SMS_LOGIC_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
// SMS_CITY_PARSER 0 nur für den Vergleichsbuild "ohne Stadtparser"
// (Messung des Mehrbedarfs); im Betrieb immer 1.
#ifndef SMS_CITY_PARSER
#define SMS_CITY_PARSER 1
#endif

#include "AirportDatabase.h"

// ------------------------------------------------------------
// Grössen
// ------------------------------------------------------------
#define SMS_PDU_HEX_MAX   360   // SCA (12) + TPDU (max. 164 Oktette) als Hex
#define SMS_TEXT_MAX      170   // normalisierter Text inkl. Nullbyte
#define SMS_MAX_TOKENS     24   // mehr Wörter hat kein gültiger Befehl
#define SMS_BAD_CHAR     '\x01' // Platzhalter für nicht abbildbare Zeichen

// ------------------------------------------------------------
// CRC32 (IEEE 802.3, bitweise – klein statt schnell, Daten sind winzig)
// ------------------------------------------------------------
static inline uint32_t smsCrc32(const uint8_t* data, size_t len, uint32_t crc = 0) {
  crc = ~crc;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320UL & (0UL - (crc & 1)));
  }
  return ~crc;
}

// ------------------------------------------------------------
// Airport-Datenbank
// ------------------------------------------------------------

// Prüft, ob ein dreistelliger Code (Grossbuchstaben) in der Datenbank steht.
static inline bool smsAirportExists(const char* code) {
  for (int i = 0; i < AIRPORT_DATABASE_SIZE; i++) {
    char c[4];
    memcpy_P(c, AIRPORT_DATABASE[i].code, 4);
    if (memcmp(c, code, 4) == 0) return true;
  }
  return false;
}

#if SMS_CITY_PARSER
// Sucht den normalisierten Städtenamen s[0..len) im Verzeichnis.
// Rückgabe true und outCode = bevorzugter Code bei exaktem Treffer.
static inline bool smsCityLookup(const char* s, size_t len, char outCode[4]) {
  if (len == 0 || len >= CITY_KEY_LEN) return false;
  for (int i = 0; i < CITY_ALIASES_SIZE; i++) {
    const char* key = CITY_ALIASES[i].key;
    size_t k = 0;
    while (k < len && (char)pgm_read_byte(key + k) == s[k]) k++;
    if (k == len && pgm_read_byte(key + k) == 0) {
      memcpy_P(outCode, CITY_ALIASES[i].code, 4);
      return true;
    }
  }
  return false;
}
#endif

// ------------------------------------------------------------
// Zeichenabbildung
// Jedes Zeichen wird klein geschrieben und auf ASCII reduziert
// (ü→u, ã→a, é→e, ß→ss). Nicht abbildbare Zeichen werden zu
// SMS_BAD_CHAR; ein solcher Text kann nie einen Befehl ergeben.
// ------------------------------------------------------------

// GSM-7-Grundalphabet (3GPP TS 23.038), bereits gefaltet.
// '\x01' = nicht abbildbar, '\x02' = ß (wird zu "ss"), '\x1b' = Escape.
static const char SMS_GSM7_FOLD[128] PROGMEM = {
  '\x01','\x01','\x01','\x01','e',   'e',   'u',   'i',      // @ £ $ ¥ è é ù ì
  'o',   'c',   ' ',   'o',   'o',   ' ',   'a',   'a',      // ò Ç LF Ø ø CR Å å
  '\x01','\x01','\x01','\x01','\x01','\x01','\x01','\x01',   // Δ _ Φ Γ Λ Ω Π Ψ
  '\x01','\x01','\x01','\x1b','\x01','\x01','\x02','e',      // Σ Θ Ξ ESC Æ æ ß É
  ' ',   '!',   '"',   '#',   '\x01','%',   '&',   '\'',     // SP ! " # ¤ % & '
  '(',   ')',   '*',   '+',   ',',   '-',   '.',   '/',
  '0',   '1',   '2',   '3',   '4',   '5',   '6',   '7',
  '8',   '9',   ':',   ';',   '<',   '=',   '>',   '?',
  '\x01','a',   'b',   'c',   'd',   'e',   'f',   'g',      // ¡ A..
  'h',   'i',   'j',   'k',   'l',   'm',   'n',   'o',
  'p',   'q',   'r',   's',   't',   'u',   'v',   'w',
  'x',   'y',   'z',   'a',   'o',   'n',   'u',   '\x01',   // Ä Ö Ñ Ü §
  '\x01','a',   'b',   'c',   'd',   'e',   'f',   'g',      // ¿ a..
  'h',   'i',   'j',   'k',   'l',   'm',   'n',   'o',
  'p',   'q',   'r',   's',   't',   'u',   'v',   'w',
  'x',   'y',   'z',   'a',   'o',   'n',   'u',   'a'       // ä ö ñ ü à
};

// Latin-1-Ergänzung U+00C0..U+00FF, gefaltet ('\x02' = ß).
static const char SMS_LATIN1_FOLD[64] PROGMEM = {
  'a','a','a','a','a','a','\x01','c', 'e','e','e','e','i','i','i','i',   // À..Ï
  'd','n','o','o','o','o','o','\x01', 'o','u','u','u','u','y','\x01','\x02', // Ð..ß
  'a','a','a','a','a','a','\x01','c', 'e','e','e','e','i','i','i','i',   // à..ï
  'd','n','o','o','o','o','o','\x01', 'o','u','u','u','u','y','\x01','y'  // ð..ÿ
};

// Schreibt das gefaltete Zeichen (1 oder 2 Byte) an out[*pos].
// Rückgabe false, wenn der Ausgabepuffer voll ist.
static inline bool smsPutFolded(char c, char* out, size_t outSize, size_t* pos) {
  if (c == '\x02') {                                // ß → ss
    if (*pos + 2 >= outSize) return false;
    out[(*pos)++] = 's'; out[(*pos)++] = 's';
    return true;
  }
  if (*pos + 1 >= outSize) return false;
  out[(*pos)++] = c;
  return true;
}

// Faltet einen UCS2-Codepunkt. Rückgabe: Zeichen, 0 = überspringen.
static inline char smsFoldUcs2(uint16_t cp) {
  if (cp >= 'A' && cp <= 'Z') return (char)(cp + 32);
  if (cp >= 0x20 && cp < 0x7F) return (char)cp;
  if (cp == 0x0A || cp == 0x0D || cp == 0x09 || cp == 0xA0) return ' ';
  if (cp >= 0xC0 && cp <= 0xFF) return (char)pgm_read_byte(&SMS_LATIN1_FOLD[cp - 0xC0]);
  if (cp >= 0x0300 && cp <= 0x036F) return 0;      // kombinierende Akzente (zerlegtes ã)
  if (cp == 0x2018 || cp == 0x2019) return '\'';   // typografische Apostrophe
  if (cp == 0x201C || cp == 0x201D) return '"';
  if (cp == 0x2026) return '.';                    // …
  return SMS_BAD_CHAR;
}

// ------------------------------------------------------------
// PDU-DEKODIERUNG (SMS-DELIVER, 3GPP TS 23.040)
// ------------------------------------------------------------
enum SmsPduResult : uint8_t {
  PDU_OK = 0,
  PDU_INCOMPLETE,   // Hex-Länge passt nicht zum Kopf → Lesefehler, erneut lesen
  PDU_BAD,          // vollständig gelesen, aber nicht auswertbar
  PDU_MULTIPART     // Teil einer mehrteiligen SMS → nie ausführen
};

struct SmsPduInfo {
  uint32_t sctsKey;     // Zeitstempel des SMS-Centers, monoton vergleichbar
  uint16_t concatRef;   // nur bei PDU_MULTIPART gültig
  uint8_t  dcs;
};

static inline int smsHexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// Liest Oktett i aus dem Hex-Text; -1 bei ungültiger Ziffer.
static inline int smsHexByte(const char* hex, size_t i) {
  int h = smsHexNibble(hex[2 * i]), l = smsHexNibble(hex[2 * i + 1]);
  return (h < 0 || l < 0) ? -1 : (h << 4) | l;
}

static inline int smsBcd(int b) {         // Halboktette vertauscht (TS 23.040)
  int lo = b & 0x0F, hi = (b >> 4) & 0x0F;
  return (lo > 9 || hi > 9) ? -1 : lo * 10 + hi;
}

// Dekodiert hex (nullterminiert, nur Hex-Ziffern) in den gefalteten,
// noch nicht normalisierten Text out. tpduLen = Längenangabe aus +CMGR.
static inline SmsPduResult smsDecodePdu(const char* hex, int tpduLen,
                                        char* out, size_t outSize, SmsPduInfo& info) {
  size_t hexLen = strlen(hex);
  out[0] = 0;
  if (hexLen < 2 || (hexLen & 1)) return PDU_INCOMPLETE;
  size_t nBytes = hexLen / 2;
  for (size_t i = 0; i < hexLen; i++) if (smsHexNibble(hex[i]) < 0) return PDU_INCOMPLETE;

  size_t p = 0;
  int scaLen = smsHexByte(hex, p++);
  p += scaLen;
  if (tpduLen >= 0 && (size_t)tpduLen + p != nBytes) return PDU_INCOMPLETE;
  if (p + 1 > nBytes) return PDU_INCOMPLETE;

  int fo = smsHexByte(hex, p++);
  if ((fo & 0x03) != 0) return PDU_BAD;                 // kein SMS-DELIVER
  bool udhi = (fo & 0x40) != 0;

  if (p + 2 > nBytes) return PDU_INCOMPLETE;
  int oaDigits = smsHexByte(hex, p++);
  p++;                                                   // Nummerntyp
  p += (oaDigits + 1) / 2;                               // Absender (nicht ausgewertet)
  if (p + 2 + 7 + 1 > nBytes) return PDU_INCOMPLETE;
  p++;                                                   // PID
  int dcs = smsHexByte(hex, p++);
  info.dcs = (uint8_t)dcs;

  // Zeitstempel → monoton steigender Schlüssel (Monat=31 Tage genügt,
  // es geht nur um die Reihenfolge, nicht um echte Sekunden).
  int ts[6];
  for (int k = 0; k < 6; k++) {
    ts[k] = smsBcd(smsHexByte(hex, p + k));
    if (ts[k] < 0) return PDU_BAD;
  }
  if (ts[1] < 1 || ts[1] > 12 || ts[2] < 1 || ts[2] > 31 ||
      ts[3] > 23 || ts[4] > 59 || ts[5] > 59) return PDU_BAD;
  p += 7;
  info.sctsKey = (((uint32_t)ts[0] * 372UL + (uint32_t)(ts[1] - 1) * 31UL + (uint32_t)(ts[2] - 1)) * 86400UL)
               + (uint32_t)ts[3] * 3600UL + (uint32_t)ts[4] * 60UL + (uint32_t)ts[5];

  // Alphabet bestimmen
  uint8_t alphabet;                                      // 0 = GSM7, 1 = 8 Bit, 2 = UCS2
  if ((dcs & 0xC0) == 0x00 || (dcs & 0xC0) == 0x40) {
    if (dcs & 0x20) return PDU_BAD;                      // komprimiert
    alphabet = (dcs >> 2) & 0x03;
    if (alphabet == 3) return PDU_BAD;
  } else if ((dcs & 0xF0) == 0xC0 || (dcs & 0xF0) == 0xD0) {
    alphabet = 0;
  } else if ((dcs & 0xF0) == 0xE0) {
    alphabet = 2;
  } else if ((dcs & 0xF0) == 0xF0) {
    alphabet = (dcs & 0x04) ? 1 : 0;
  } else {
    return PDU_BAD;
  }
  if (alphabet == 1) return PDU_BAD;                     // Binärdaten

  int udl = smsHexByte(hex, p++);
  size_t udOctets = (alphabet == 0) ? ((size_t)udl * 7 + 7) / 8 : (size_t)udl;
  if (p + udOctets != nBytes) return PDU_INCOMPLETE;
  size_t ud = p;                                         // Beginn der Nutzdaten

  // Benutzerkopf: mehrteilige SMS erkennen
  size_t udhOctets = 0;
  if (udhi) {
    if (udOctets < 1) return PDU_BAD;
    int udhl = smsHexByte(hex, ud);
    udhOctets = (size_t)udhl + 1;
    if (udhOctets > udOctets) return PDU_BAD;
    size_t q = ud + 1, end = ud + udhOctets;
    while (q + 2 <= end) {
      int iei = smsHexByte(hex, q), iel = smsHexByte(hex, q + 1);
      if (q + 2 + iel > end) return PDU_BAD;
      if (iei == 0x00 && iel == 3) {
        info.concatRef = (uint16_t)smsHexByte(hex, q + 2);
        if (smsHexByte(hex, q + 3) > 1) return PDU_MULTIPART;
      } else if (iei == 0x08 && iel == 4) {
        info.concatRef = (uint16_t)((smsHexByte(hex, q + 2) << 8) | smsHexByte(hex, q + 3));
        if (smsHexByte(hex, q + 4) > 1) return PDU_MULTIPART;
      }
      q += 2 + iel;
    }
  }

  size_t o = 0;
  if (alphabet == 0) {
    size_t skip = (udhOctets * 8 + 6) / 7;               // Septette inkl. Füllbits
    bool esc = false;
    for (size_t k = skip; k < (size_t)udl; k++) {
      size_t bit = k * 7, b = bit / 8, sh = bit % 8;
      int v = smsHexByte(hex, ud + b) >> sh;
      if (sh > 1 && b + 1 < udOctets) v |= smsHexByte(hex, ud + b + 1) << (8 - sh);
      v &= 0x7F;
      char c = (char)pgm_read_byte(&SMS_GSM7_FOLD[v]);
      if (esc) { c = SMS_BAD_CHAR; esc = false; }        // Erweiterungstabelle (€ [ ] …)
      else if (c == '\x1b') { esc = true; continue; }
      if (!smsPutFolded(c, out, outSize, &o)) return PDU_BAD;
    }
    if (esc) return PDU_BAD;
  } else {
    size_t start = ud + udhOctets;
    if ((nBytes - start) & 1) return PDU_BAD;
    for (size_t k = start; k + 1 < nBytes; k += 2) {
      uint16_t cp = (uint16_t)((smsHexByte(hex, k) << 8) | smsHexByte(hex, k + 1));
      char c = smsFoldUcs2(cp);
      if (c == 0) continue;
      if (!smsPutFolded(c, out, outSize, &o)) return PDU_BAD;
    }
  }
  out[o] = 0;
  return PDU_OK;
}

// ------------------------------------------------------------
// NORMALISIERUNG (in place)
// Leerraum und Bindestriche → ein Leerzeichen, Ränder entfernt,
// höchstens ein abschliessendes . ? oder ! entfernt.
// Text muss bereits klein geschrieben und gefaltet sein.
// ------------------------------------------------------------
static inline void smsNormalize(char* s) {
  size_t r = 0, w = 0;
  bool space = true;                       // führende Leerzeichen verwerfen
  for (; s[r]; r++) {
    char c = s[r];
    if (c == ' ' || c == '\t' || c == '-') {
      if (!space) { s[w++] = ' '; space = true; }
    } else {
      s[w++] = c; space = false;
    }
  }
  if (w && s[w - 1] == ' ') w--;
  if (w && (s[w - 1] == '.' || s[w - 1] == '?' || s[w - 1] == '!')) {
    w--;
    if (w && s[w - 1] == ' ') w--;
  }
  s[w] = 0;
}

// ------------------------------------------------------------
// BEFEHLSPARSER
// ------------------------------------------------------------
enum SmsCmdType : uint8_t {
  CMD_REJECT = 0,   // nicht verstanden → Fehleranzeige, nichts ändern
  CMD_CHANGE,       // mindestens eine Weltuhr ändert sich
  CMD_UNCHANGED,    // gültig, aber alles schon so eingestellt
  CMD_RESET         // TZ RESET
};

struct SmsCmdResult {
  SmsCmdType type;
  char     codes[7][4];   // vorgeschlagene neue Belegung (Index 0 unverändert)
  uint8_t  changedMask;   // Bit p = Position p geändert
  uint8_t  addressedMask; // Bit p = Position p im Befehl angesprochen
};

struct SmsTok { uint8_t off, len; };

static inline bool smsTokIs(const char* s, const SmsTok& t, const char* word) {
  size_t n = strlen(word);
  return t.len == n && memcmp(s + t.off, word, n) == 0;
}

#if SMS_CITY_PARSER
// Position 1..6 aus Ziffer oder Zahlwort; 0 = ungültig.
static inline uint8_t smsParsePosition(const char* s, const SmsTok& t) {
  if (t.len == 1 && s[t.off] >= '1' && s[t.off] <= '6') return (uint8_t)(s[t.off] - '0');
  static const char* const words[] = { "eins", "zwei", "drei", "vier", "funf", "sechs" };
  for (uint8_t i = 0; i < 6; i++) if (smsTokIs(s, t, words[i])) return i + 1;
  if (smsTokIs(s, t, "fuenf")) return 5;
  return 0;
}
#endif

static inline bool smsTokIsCode(const char* s, const SmsTok& t, char out[4]) {
  if (t.len != 3) return false;
  for (uint8_t i = 0; i < 3; i++) {
    char c = s[t.off + i];
    if (c < 'a' || c > 'z') return false;
    out[i] = (char)(c - 32);
  }
  out[3] = 0;
  return true;
}

// Interne Auswertung; Rückgabe false = nicht verstanden.
static inline bool smsParseInto(const char* text, const char current[7][4], SmsCmdResult& r) {

  // Nicht abbildbare Zeichen → nie ein Befehl
  for (const char* c = text; *c; c++) if (*c == SMS_BAD_CHAR) return false;

  // In Wörter zerlegen (nur Indizes, keine Kopie)
  SmsTok tok[SMS_MAX_TOKENS];
  uint8_t n = 0;
  size_t len = strlen(text);
  if (len == 0 || len > 255) return false;
  for (size_t i = 0; i < len; ) {
    size_t j = i;
    while (j < len && text[j] != ' ') j++;
    if (n >= SMS_MAX_TOKENS) return false;
    tok[n].off = (uint8_t)i; tok[n].len = (uint8_t)(j - i); n++;
    i = j + 1;
  }

  if (smsTokIs(text, tok[0], "tz")) {
    // ---- Technische Syntax ----------------------------------------
    if (n == 2 && smsTokIs(text, tok[1], "reset")) { r.type = CMD_RESET; return true; }
    if (n < 3 || ((n - 1) & 1)) return false;
    for (uint8_t k = 1; k < n; k += 2) {
      uint8_t pos = 0;
      char src[4], dst[4];
      if (tok[k].len == 1) {
        if (text[tok[k].off] < '1' || text[tok[k].off] > '6') return false;
        pos = (uint8_t)(text[tok[k].off] - '0');
      } else if (smsTokIsCode(text, tok[k], src)) {
        uint8_t hits = 0;
        for (uint8_t q = 1; q <= 6; q++) if (memcmp(current[q], src, 4) == 0) { hits++; pos = q; }
        if (hits != 1) return false;                         // unbekannt oder mehrdeutig
      } else {
        return false;
      }
      if (!smsTokIsCode(text, tok[k + 1], dst) || !smsAirportExists(dst)) return false;
      if (r.addressedMask & (1 << pos)) return false;        // doppelte Zuweisung
      r.addressedMask |= (uint8_t)(1 << pos);
      memcpy(r.codes[pos], dst, 4);
    }
  } else {
#if !SMS_CITY_PARSER
    return false;
#else
    // ---- Diktat: <Stadt>[,] auf [Position] <Zahl> --------------------
    if (n < 3) return false;
    uint8_t pos = smsParsePosition(text, tok[n - 1]);
    if (pos == 0) return false;
    int k = n - 2;
    if (smsTokIs(text, tok[k], "position")) k--;
    if (k < 1 || !smsTokIs(text, tok[k], "auf")) return false;
    // Stadtname = Wörter 0..k-1; ein Komma direkt am Ende ist erlaubt
    size_t cStart = tok[0].off;
    size_t cEnd   = tok[k - 1].off + tok[k - 1].len;
    if (cEnd > cStart && text[cEnd - 1] == ',') {
      cEnd--;
      if (cEnd > cStart && text[cEnd - 1] == ' ') cEnd--;   // "London , auf"
    }
    char code[4];
    if (!smsCityLookup(text + cStart, cEnd - cStart, code)) return false;
    r.addressedMask = (uint8_t)(1 << pos);
    memcpy(r.codes[pos], code, 4);
#endif
  }

  for (uint8_t q = 1; q <= 6; q++)
    if (memcmp(r.codes[q], current[q], 4) != 0) r.changedMask |= (uint8_t)(1 << q);
  r.type = r.changedMask ? CMD_CHANGE : CMD_UNCHANGED;
  return true;
}

// text: normalisiert (smsNormalize). current: aktive Belegung VOR der SMS.
// Bei Ablehnung entspricht r.codes exakt der bisherigen Belegung.
static inline void smsParseCommand(const char* text, const char current[7][4], SmsCmdResult& r) {
  memcpy(r.codes, current, sizeof(r.codes));
  r.type = CMD_REJECT;
  r.changedMask = 0;
  r.addressedMask = 0;
  if (!smsParseInto(text, current, r)) {
    memcpy(r.codes, current, sizeof(r.codes));
    r.type = CMD_REJECT;
    r.changedMask = 0;
    r.addressedMask = 0;
  }
}

// ------------------------------------------------------------
// EEPROM-ABBILD
// ------------------------------------------------------------
#define TZ_STORE_MAGIC    0x5A54584BUL   // "KXTZ"
#define TZ_STORE_VERSION  1

struct TzStore {
  uint32_t magic;
  uint8_t  version;
  uint8_t  custom;        // 0 = Standardwerte des Sketches verwenden
  uint8_t  reserved[2];
  char     codes[6][4];   // Positionen 1..6, nullterminiert
  uint32_t lastSctsKey;   // Zeitstempel der zuletzt ausgeführten SMS
  uint32_t lastPduCrc;    // CRC dieser SMS (Gleichstand beim Zeitstempel)
  uint32_t crc;           // CRC32 über alles davor
};

static inline uint32_t tzStoreCrc(const TzStore& s) {
  return smsCrc32((const uint8_t*)&s, offsetof(TzStore, crc));
}

// Vollständige Prüfung: Kennung, Version, Prüfsumme und jeder Code.
static inline bool tzStoreValid(const TzStore& s) {
  if (s.magic != TZ_STORE_MAGIC || s.version != TZ_STORE_VERSION) return false;
  if (s.crc != tzStoreCrc(s)) return false;
  if (s.custom > 1) return false;
  for (uint8_t i = 0; i < 6; i++) {
    if (s.codes[i][3] != 0) return false;
    for (uint8_t j = 0; j < 3; j++) if (s.codes[i][j] < 'A' || s.codes[i][j] > 'Z') return false;
    if (!smsAirportExists(s.codes[i])) return false;
  }
  return true;
}

// ------------------------------------------------------------
// ANZEIGEDAUER (überlaufsicher)
// ------------------------------------------------------------
static inline bool smsOverlayExpired(uint32_t nowMs, uint32_t startMs, uint32_t durMs) {
  return (uint32_t)(nowMs - startMs) >= durMs;
}

#endif
