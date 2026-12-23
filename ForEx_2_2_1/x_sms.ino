// x_sms.ino – ForEx_2_2_1
// SMS-Konfiguration der sechs Weltuhren.
//
// Ablauf:
//   1. smsInit() stellt das Modem auf PDU-Modus und SIM-Speicher ein.
//      Der PDU-Modus ist nötig, weil das A7670 im Textmodus GSM-Umlaute
//      falsch umsetzt (ä → "{") und Codierung sowie Mehrteil-Kennung
//      dort nicht eindeutig erkennbar sind.
//   2. smsPollTask() fragt alle SMS_POLL_INTERVAL_MS den Füllstand ab
//      (AT+CPMS?, nur wenige Bytes). Liegt etwas vor, wird die älteste
//      Nachricht (Zeitstempel des SMS-Centers) gelesen, ausgewertet,
//      ausgeführt und danach einzeln gelöscht.
//   3. Pro Durchgang höchstens EINE Nachricht. Während einer Meldung auf
//      dem TFT wird nicht gelesen – jede Meldung bekommt ihre volle Dauer.
//
// Schutz gegen Wiederholung: Zeitstempel und CRC der zuletzt
// ausgeführten SMS stehen mit im EEPROM. Scheitert das Löschen und
// startet das Gerät neu, wird eine schon ausgeführte (oder ältere) SMS
// erkannt und nur noch gelöscht – sie überschreibt keine neuere Änderung.
//
// Datenschutz: Weder Absender noch Nachrichtentext noch rohe
// AT-Antworten werden protokolliert.
//
// Kosten: Alle Befehle wirken nur lokal zwischen ESP8266 und Modem.
// Kein IP-Datenverkehr, keine ausgehende SMS.

// ------------------------------------------------------------
// Zustand
// ------------------------------------------------------------
// (Anzeigezustand smsOverlay* und Typen stehen im Hauptsketch, weil
// x_printsubs.ino sie vor dieser Datei braucht.)

static bool     smsReady       = false;    // Modem für SMS eingerichtet
static uint32_t smsLastPoll    = 0;
static bool     smsPollSoon    = true;     // gleich nach Start/Meldung abfragen
static uint8_t  smsReadFails   = 0;        // Fehlversuche für dieselbe Nachricht
static uint8_t  smsSaveFails   = 0;
static int      smsFailIndex   = -1;       // Index, auf den sich die Zähler beziehen

// Zuletzt behandelte Nachricht (nur RAM): verhindert eine zweite
// Fehlermeldung, falls das Löschen scheiterte.
static uint32_t smsLastSeenKey = 0;
static uint32_t smsLastSeenCrc = 0;
static int32_t  smsLastConcat  = -1;       // Referenz der zuletzt abgelehnten Mehrteil-SMS

TzStore tzStore;                           // RAM-Abbild des EEPROM-Inhalts

// Puffer: eine Antwortzeile (bzw. eine PDU) und der dekodierte Text.
// Fest dimensioniert, keine Strings.
static char smsLine[SMS_PDU_HEX_MAX + 40];
static char smsText[SMS_TEXT_MAX];

#ifndef HEAP_DIAG
#define HEAP_DIAG 1          // 0 nur für Vergleichsmessung der Codegrösse
#endif

// Laufzeitreserven (kleinste/höchste beobachtete Werte)
static uint32_t heapMinFree  = 0xFFFFFFFF;
static uint32_t heapMinBlock = 0xFFFFFFFF;
static uint8_t  heapMaxFrag  = 0;
static uint32_t heapMinStack = 0xFFFFFFFF;

// ------------------------------------------------------------
// Diagnose: Heap und Stack protokollieren
// ------------------------------------------------------------
void logHeap(const __FlashStringHelper* where) {
  uint32_t fh = ESP.getFreeHeap();
#if HEAP_DIAG
  // Beide Aufrufe nutzen im Core umm_info(), das ~4 KB printf-Code
  // mitbringt (siehe README, Ressourcen).
  uint32_t mb = ESP.getMaxFreeBlockSize();
  uint8_t  fr = ESP.getHeapFragmentation();
#else
  uint32_t mb = 0;
  uint8_t  fr = 0;
#endif
  uint32_t st = ESP.getFreeContStack();
  if (fh < heapMinFree)  heapMinFree  = fh;
  if (mb < heapMinBlock) heapMinBlock = mb;
  if (fr > heapMaxFrag)  heapMaxFrag  = fr;
  if (st < heapMinStack) heapMinStack = st;
  Serial.print(F("[MEM] "));
  Serial.print(where);
  Serial.printf_P(PSTR(": Heap %u Block %u Frag %u%% Stack %u | min %u/%u max %u%% min %u\n"),
                fh, mb, fr, st, heapMinFree, heapMinBlock, heapMaxFrag, heapMinStack);
}

// ------------------------------------------------------------
// EEPROM-Konfiguration
// ------------------------------------------------------------
static void applyCodesToTimezones() {
  for (int i = 1; i <= 6; i++) {
    if (!lookupAirportTimezone(activeCodes[i], timezones[i])) {
      // Kann nur bei fehlerhaften Standardwerten passieren (EEPROM-Codes
      // und SMS-Ziele werden vorher geprüft) → UTC wie in initializeTimezones()
      Serial.printf_P(PSTR("[FEHLER] Code %s nicht in der Datenbank\n"), activeCodes[i]);
      timezones[i].airCode   = String(activeCodes[i]);
      timezones[i].stdOffset = 0;
      timezones[i].dstOffset = 0;
      timezones[i].dstType   = 0;
    }
  }
}

static void setDefaultCodes() {
  memcpy(activeCodes, DEFAULT_AIRPORT_CODES, sizeof(activeCodes));
}

void loadTzConfig() {
  // Standardwerte des Sketches prüfen und deutlich melden
  for (int i = 0; i < 7; i++) {
    if (!smsAirportExists(DEFAULT_AIRPORT_CODES[i])) {
      Serial.printf_P(PSTR("[FEHLER] Standardcode %d (%s) nicht in AirportDatabase.h\n"),
                    i, DEFAULT_AIRPORT_CODES[i]);
    }
  }

  EEPROM.begin(sizeof(TzStore));
  EEPROM.get(0, tzStore);
  setDefaultCodes();
  if (tzStoreValid(tzStore)) {
    if (tzStore.custom) {
      for (int i = 0; i < 6; i++) memcpy(activeCodes[i + 1], tzStore.codes[i], 4);
      Serial.print(F("[EEPROM] Eigene Belegung geladen:"));
    } else {
      Serial.print(F("[EEPROM] Gespeichert: Standardwerte:"));
    }
  } else {
    // Erststart, gelöschter Sektor, fremdes Layout oder defekte Prüfsumme
    Serial.print(F("[EEPROM] Kein gueltiger Inhalt -> Standardwerte:"));
    memset(&tzStore, 0, sizeof(tzStore));
    tzStore.magic   = TZ_STORE_MAGIC;
    tzStore.version = TZ_STORE_VERSION;
    tzStore.custom  = 0;
    for (int i = 0; i < 6; i++) memcpy(tzStore.codes[i], DEFAULT_AIRPORT_CODES[i + 1], 4);
  }
  for (int i = 1; i <= 6; i++) { Serial.print(' '); Serial.print(activeCodes[i]); }
  Serial.println();
}

// Schreibt s ins EEPROM. Erfolg erst nach EEPROM.commit() UND Vergleich
// mit dem Flash-Inhalt. Bei Fehler bleibt tzStore unverändert.
static bool saveTzStore(TzStore& s) {
  s.crc = tzStoreCrc(s);
  EEPROM.put(0, s);
  bool ok = EEPROM.commit();
  if (ok) ok = (memcmp(EEPROM.getConstDataPtr(), &s, sizeof(s)) == 0);
  if (ok) {
    tzStore = s;
  } else {
    EEPROM.put(0, tzStore);   // RAM-Kopie der Library auf alten Stand
  }
  Serial.println(ok ? F("[EEPROM] Gespeichert") : F("[EEPROM] FEHLER beim Speichern"));
  return ok;
}

// ------------------------------------------------------------
// TFT-Meldung
// ------------------------------------------------------------
static void smsShowOverlay(SmsOverlayKind kind, uint8_t mask, uint32_t dur) {
  smsOverlayKind = kind;
  smsOverlayMask = mask;
  smsOverlayDur  = dur;
  displayMainScreen();
  smsOverlayStart = millis();   // Dauer beginnt mit der sichtbaren Meldung
  Serial.printf_P(PSTR("[TFT] Meldung %s sichtbar fuer %u ms\n"),
                  kind == OVERLAY_ERROR ? "Fehler" : "Bestaetigung", (unsigned)dur);
}

// line1/line2 liegen im Flash (PSTR)
static void smsShowError(PGM_P line1, PGM_P line2) {
  strncpy_P(smsOverlayLine1, line1, sizeof(smsOverlayLine1) - 1);
  smsOverlayLine1[sizeof(smsOverlayLine1) - 1] = 0;
  strncpy_P(smsOverlayLine2, line2, sizeof(smsOverlayLine2) - 1);
  smsOverlayLine2[sizeof(smsOverlayLine2) - 1] = 0;
  smsShowOverlay(OVERLAY_ERROR, 0, SMS_ERROR_MS);
}

// Aus loop(): Meldung nach Ablauf entfernen und Normalanzeige herstellen.
void smsOverlayTask() {
  if (smsOverlayKind == OVERLAY_NONE) return;
  if (!smsOverlayExpired(millis(), smsOverlayStart, smsOverlayDur)) return;
  uint32_t shown = millis() - smsOverlayStart;
  smsOverlayKind = OVERLAY_NONE;
  smsOverlayMask = 0;
  displayMainScreen();
  Serial.printf_P(PSTR("[TFT] Meldung beendet nach %u ms, Normalanzeige\n"), (unsigned)shown);
  smsPollSoon = true;           // evtl. wartende nächste SMS gleich abholen
}

// ------------------------------------------------------------
// AT-Kommunikation, zeilenweise mit festem Puffer
// ------------------------------------------------------------
// Sendet cmd und liest bis OK/ERROR. totalMs = Gesamtgrenze, gapMs =
// maximale Pause zwischen zwei Zeichen, sobald die Antwort läuft.
static SmsAtResult smsAt(const char* cmd, SmsLineHandler handler,
                         uint32_t totalMs = 5000, uint32_t gapMs = 2000) {
  delay(30);
  while (lteSerial.available()) lteSerial.read();   // alte URCs verwerfen
  lteSerial.print(cmd);
  lteSerial.print("\r\n");

  size_t   len = 0;
  bool     overflow = false;
  uint32_t t0 = millis(), tLast = t0;
  bool     started = false;
  while (millis() - t0 < totalMs) {
    while (lteSerial.available()) {
      char c = (char)lteSerial.read();
      tLast = millis();
      started = true;
      if (c == '\r') continue;
      if (c != '\n') {
        if (len < sizeof(smsLine) - 1) smsLine[len++] = c; else overflow = true;
        continue;
      }
      smsLine[len] = 0;
      if (len > 0) {
        if (!overflow && strcmp(smsLine, "OK") == 0) return AT_R_OK;
        if (!overflow && (strcmp(smsLine, "ERROR") == 0 ||
                          strncmp(smsLine, "+CMS ERROR", 10) == 0 ||
                          strncmp(smsLine, "+CME ERROR", 10) == 0)) {
          Serial.print(F("[SMS] Modemfehler: "));
          Serial.println(smsLine);   // nur Fehlercode, kein Inhalt
          return AT_R_ERROR;
        }
        if (handler) handler(smsLine, len, overflow);
      }
      len = 0;
      overflow = false;
    }
    if (started && millis() - tLast > gapMs) break;
    ESP.wdtFeed();
    yield();
  }
  return AT_R_TIMEOUT;
}

// Wie smsAt(), Befehl als Flash-String (spart RAM)
static SmsAtResult smsAtP(PGM_P cmdP, SmsLineHandler handler,
                          uint32_t totalMs = 5000, uint32_t gapMs = 2000) {
  char cmd[32];
  strncpy_P(cmd, cmdP, sizeof(cmd) - 1);
  cmd[sizeof(cmd) - 1] = 0;
  return smsAt(cmd, handler, totalMs, gapMs);
}

// ------------------------------------------------------------
// Einrichtung
// ------------------------------------------------------------
static void smsModelHandler(const char* line, size_t, bool) {
  // Nur Modelltyp und Firmware protokollieren (keine IMEI)
  if (strncmp(line, "Model:", 6) == 0 || strncmp(line, "Revision:", 9) == 0) {
    Serial.print(F("[SMS] Modem "));
    Serial.println(line);
  }
}

// Nach (Re-)Initialisierung des Modems aufrufen
void smsRequestInit() {
  smsReady = false;
}

bool smsInit() {
  static bool modelLogged = false;
  if (!modelLogged) {
    modelLogged = (smsAtP(PSTR("ATI"), smsModelHandler, 3000) == AT_R_OK);
  }
  bool ok = smsAtP(PSTR("AT+CMGF=0"), nullptr, 3000) == AT_R_OK;                       // PDU-Modus
  ok = ok && smsAtP(PSTR("AT+CPMS=\"SM\",\"SM\",\"SM\""), nullptr, 10000) == AT_R_OK;  // SIM-Speicher
  ok = ok && smsAtP(PSTR("AT+CNMI=2,1,0,0,0"), nullptr, 3000) == AT_R_OK;              // speichern, nur Hinweis
  smsReady = ok;
  Serial.println(ok ? F("[SMS] Empfang eingerichtet (PDU, SIM-Speicher)")
                    : F("[SMS] Einrichtung fehlgeschlagen - neuer Versuch spaeter"));
  return ok;
}

// ------------------------------------------------------------
// Speicher durchsuchen
// ------------------------------------------------------------
static int      scanUsed;          // aus AT+CPMS?
static int      scanPendingIdx;    // Index aus der letzten +CMGL-Kopfzeile
static int      scanPendingLen;
static int      scanBestIdx;
static uint32_t scanBestKey;
static int      scanCount;

static void smsCpmsHandler(const char* line, size_t, bool) {
  // +CPMS: "SM",3,50,"SM",3,50,"SM",3,50
  if (strncmp(line, "+CPMS:", 6) != 0) return;
  const char* c = strchr(line, ',');
  if (c) scanUsed = atoi(c + 1);
}

static void smsCmglHandler(const char* line, size_t, bool overflow) {
  if (strncmp(line, "+CMGL:", 6) == 0) {
    // +CMGL: <index>,<stat>,[<alpha>],<length>
    scanPendingIdx = atoi(line + 6);
    const char* lastComma = strrchr(line, ',');
    scanPendingLen = lastComma ? atoi(lastComma + 1) : -1;
    return;
  }
  if (scanPendingIdx < 0) return;   // keine PDU-Zeile erwartet (z.B. URC)
  int idx = scanPendingIdx;
  scanPendingIdx = -1;
  scanCount++;
  uint32_t key = 0;                 // unlesbar → zuerst behandeln
  if (!overflow) {
    SmsPduInfo info;
    info.sctsKey = 0;
    SmsPduResult r = smsDecodePdu(line, scanPendingLen, smsText, sizeof(smsText), info);
    if (r != PDU_INCOMPLETE) key = info.sctsKey;
  }
  if (scanBestIdx < 0 || key < scanBestKey) { scanBestIdx = idx; scanBestKey = key; }
}

static int      readLen;
static bool     readGotHeader;
static bool     readGotPdu;
static bool     readOverflow;
static SmsPduResult readResult;
static SmsPduInfo   readInfo;
static uint32_t readCrc;

static void smsCmgrHandler(const char* line, size_t len, bool overflow) {
  if (strncmp(line, "+CMGR:", 6) == 0) {
    // +CMGR: <stat>,[<alpha>],<length>
    const char* lastComma = strrchr(line, ',');
    readLen = lastComma ? atoi(lastComma + 1) : -1;
    readGotHeader = true;
    return;
  }
  if (!readGotHeader || readGotPdu) return;
  readGotPdu   = true;
  readOverflow = overflow;
  if (overflow) { readResult = PDU_INCOMPLETE; return; }
  readCrc = smsCrc32((const uint8_t*)line, len);
  readInfo.sctsKey = 0;
  readInfo.concatRef = 0;
  readResult = smsDecodePdu(line, readLen, smsText, sizeof(smsText), readInfo);
}

static bool smsDelete(int idx) {
  char cmd[20];
  snprintf_P(cmd, sizeof(cmd), PSTR("AT+CMGD=%d"), idx);
  bool ok = smsAt(cmd, nullptr, 10000) == AT_R_OK;
  Serial.printf_P(PSTR("[SMS] Nachricht %d "), idx);
  Serial.println(ok ? F("geloescht") : F("NICHT geloescht (neuer Versuch)"));
  return ok;
}

// Nachricht endgültig erledigt: merken (gegen doppelte Meldung, falls
// das Löschen scheitert) und löschen.
static void smsFinish(int idx) {
  smsLastSeenKey = readInfo.sctsKey;
  smsLastSeenCrc = readCrc;
  smsFailIndex = -1;
  smsDelete(idx);
}

// Fehlversuche zählen; true = aufgeben (als endgültig ungültig behandeln)
static bool smsCountFail(int idx, uint8_t& counter) {
  if (smsFailIndex != idx) { smsFailIndex = idx; smsReadFails = 0; smsSaveFails = 0; }
  counter++;
  return counter >= 3;
}

// ------------------------------------------------------------
// Ausführung eines erkannten Befehls
// ------------------------------------------------------------
static void smsExecute(int idx, const SmsCmdResult& r) {
  if (r.type == CMD_UNCHANGED ||
      (r.type == CMD_RESET && !tzStore.custom &&
       memcmp(activeCodes, DEFAULT_AIRPORT_CODES, sizeof(activeCodes)) == 0)) {
    // Gültig, aber nichts zu tun → kein Flash-Schreibvorgang
    Serial.println(F("[SMS] Befehl gueltig, Belegung bereits so eingestellt"));
    if (r.type == CMD_RESET) {
      snprintf_P(smsOverlayLine1, sizeof(smsOverlayLine1), PSTR("TZ RESET: Standardwerte"));
    } else {
      int pos = 0, n = 0;
      for (int q = 1; q <= 6; q++) if (r.addressedMask & (1 << q)) { pos = q; n++; }
      if (n == 1) snprintf_P(smsOverlayLine1, sizeof(smsOverlayLine1), PSTR("TZ %d: %s"), pos, activeCodes[pos]);
      else        snprintf_P(smsOverlayLine1, sizeof(smsOverlayLine1), PSTR("TZ: %d Uhren"), n);
    }
    snprintf_P(smsOverlayLine2, sizeof(smsOverlayLine2), PSTR("bereits eingestellt"));
    smsFinish(idx);
    smsShowOverlay(OVERLAY_OK, 0, SMS_CONFIRMATION_MS);
    return;
  }

  // Neues Abbild vorbereiten; aktive Belegung erst nach erfolgreichem
  // Speichern übernehmen (alles oder nichts).
  TzStore s = tzStore;
  char newCodes[7][4];
  if (r.type == CMD_RESET) {
    memcpy(newCodes, DEFAULT_AIRPORT_CODES, sizeof(newCodes));
    s.custom = 0;
  } else {
    memcpy(newCodes, r.codes, sizeof(newCodes));
    s.custom = 1;
  }
  for (int i = 0; i < 6; i++) memcpy(s.codes[i], newCodes[i + 1], 4);
  s.lastSctsKey = readInfo.sctsKey;
  s.lastPduCrc  = readCrc;

  if (!saveTzStore(s)) {
    // SMS bleibt im Speicher für einen neuen Versuch. Fehlermeldung nur
    // einmal je Nachricht, nach dem dritten Fehlschlag.
    if (smsCountFail(idx, smsSaveFails)) {
      smsSaveFails = 0;
      smsShowError(PSTR("Speicherfehler"), PSTR("Aenderung nicht aktiv"));
    }
    return;
  }
  // Für die Anzeige: geänderte Positionen und alte Codes
  uint8_t mask = 0;
  int firstPos = 0, n = 0;
  for (int q = 1; q <= 6; q++) {
    if (memcmp(newCodes[q], activeCodes[q], 4) != 0) {
      mask |= (uint8_t)(1 << q);
      if (!firstPos) firstPos = q;
      n++;
    }
  }
  if (r.type == CMD_RESET) {
    snprintf_P(smsOverlayLine1, sizeof(smsOverlayLine1), PSTR("TZ RESET: Standardwerte"));
    snprintf_P(smsOverlayLine2, sizeof(smsOverlayLine2), PSTR("%d Uhren zurueckgesetzt"), n);
  } else if (n == 1) {
    snprintf_P(smsOverlayLine1, sizeof(smsOverlayLine1), PSTR("TZ %d: %s > %s"),
             firstPos, activeCodes[firstPos], newCodes[firstPos]);
    snprintf_P(smsOverlayLine2, sizeof(smsOverlayLine2), PSTR("gespeichert"));
  } else {
    snprintf_P(smsOverlayLine1, sizeof(smsOverlayLine1), PSTR("TZ: %d Uhren geaendert"), n);
    snprintf_P(smsOverlayLine2, sizeof(smsOverlayLine2), PSTR("gespeichert"));
  }
  for (int q = 1; q <= 6; q++) {
    if (mask & (1 << q)) Serial.printf_P(PSTR("[SMS] Position %d: %s > %s\n"), q, activeCodes[q], newCodes[q]);
  }

  memcpy(activeCodes, newCodes, sizeof(activeCodes));
  applyCodesToTimezones();

  smsFinish(idx);               // scheitert das Löschen, schützt lastSctsKey vor Wiederholung
  smsShowOverlay(OVERLAY_OK, mask, SMS_CONFIRMATION_MS);
  logHeap(F("nach SMS-Aenderung"));
}

// ------------------------------------------------------------
// Abfrage – aus loop()
// ------------------------------------------------------------
void smsPollTask() {
  if (smsOverlayKind != OVERLAY_NONE) return;            // Meldung läuft
  uint32_t nowMs = millis();
  if (!smsPollSoon && (uint32_t)(nowMs - smsLastPoll) < SMS_POLL_INTERVAL_MS) return;
  smsPollSoon = false;
  smsLastPoll = nowMs;

  if (!smsReady && !smsInit()) return;

  // 1. Füllstand – kurze Antwort, kein Nachrichteninhalt
  scanUsed = -1;
  SmsAtResult a = smsAtP(PSTR("AT+CPMS?"), smsCpmsHandler, 5000);
  if (a != AT_R_OK || scanUsed < 0) {
    if (DEBUG) Serial.println(F("[SMS] CPMS ohne Antwort"));
    if (a == AT_R_ERROR) smsReady = false;               // z.B. nach Modemneustart
    return;
  }
  if (scanUsed == 0) return;

  // 2. Älteste Nachricht bestimmen (Liste zeilenweise, nichts gespeichert)
  scanPendingIdx = -1;
  scanBestIdx = -1;
  scanBestKey = 0xFFFFFFFF;
  scanCount = 0;
  a = smsAtP(PSTR("AT+CMGL=4"), smsCmglHandler, 30000);
  if (a != AT_R_OK || scanBestIdx < 0) {
    Serial.println(F("[SMS] Liste nicht lesbar - neuer Versuch"));
    return;
  }
  int idx = scanBestIdx;
  Serial.printf_P(PSTR("[SMS] %d Nachricht(en) im Speicher, bearbeite Nr. %d\n"), scanCount, idx);

  // 3. Nachricht vollständig lesen
  char cmd[20];
  snprintf_P(cmd, sizeof(cmd), PSTR("AT+CMGR=%d"), idx);
  readGotHeader = false;
  readGotPdu = false;
  readOverflow = false;
  readResult = PDU_INCOMPLETE;
  readCrc = 0;
  readInfo.sctsKey = 0;
  a = smsAt(cmd, smsCmgrHandler, 8000);
  if (a != AT_R_OK || !readGotPdu || readResult == PDU_INCOMPLETE) {
    // Übertragungsfehler: Nachricht behalten, später neu lesen. Erst
    // nach drei vergeblichen Versuchen gilt sie als nicht dekodierbar.
    if (!smsCountFail(idx, smsReadFails)) {
      Serial.printf_P(PSTR("[SMS] Nachricht %d unvollstaendig gelesen - neuer Versuch\n"), idx);
      return;
    }
    Serial.printf_P(PSTR("[SMS] Nachricht %d nach 3 Versuchen nicht lesbar\n"), idx);
    readResult = PDU_BAD;
    if (!readGotPdu) { readCrc = 0; readInfo.sctsKey = 0; }
  }
  smsPollSoon = (scanCount > 1);                         // weitere warten
  logHeap(F("SMS gelesen"));

  // 4. Schon behandelt? → nur löschen, keine zweite Meldung/Ausführung
  bool keyValid = (readResult == PDU_OK || readResult == PDU_MULTIPART);
  if (keyValid && tzStore.lastSctsKey != 0 &&
      (readInfo.sctsKey < tzStore.lastSctsKey ||
       (readInfo.sctsKey == tzStore.lastSctsKey && readCrc == tzStore.lastPduCrc))) {
    Serial.println(F("[SMS] Bereits ausgefuehrt oder aelter als letzte Aenderung - nur loeschen"));
    smsDelete(idx);
    return;
  }
  if (readCrc != 0 && readCrc == smsLastSeenCrc && readInfo.sctsKey == smsLastSeenKey) {
    smsDelete(idx);                                      // früheres Löschen war fehlgeschlagen
    return;
  }

  // 5. Auswerten
  if (readResult == PDU_MULTIPART) {
    bool again = (smsLastConcat == (int32_t)readInfo.concatRef);
    smsLastConcat = readInfo.concatRef;
    Serial.println(F("[SMS] Mehrteilige SMS - abgelehnt"));
    smsFinish(idx);
    if (!again) smsShowError(PSTR("SMS nicht verstanden"), PSTR(""));   // je Mehrteil-SMS nur einmal
    return;
  }
  if (readResult != PDU_OK) {
    Serial.println(F("[SMS] Nicht dekodierbar - abgelehnt"));
    smsFinish(idx);
    smsShowError(PSTR("SMS nicht verstanden"), PSTR(""));
    return;
  }

  smsNormalize(smsText);
  SmsCmdResult r;
  smsParseCommand(smsText, activeCodes, r);
  Serial.print((readInfo.dcs & 0x0C) == 0x08 ? F("[SMS] Codierung UCS2, ") : F("[SMS] Codierung GSM7, "));
  Serial.printf_P(PSTR("%u Zeichen -> "), (unsigned)strlen(smsText));
  switch (r.type) {
    case CMD_REJECT:    Serial.println(F("nicht verstanden")); break;
    case CMD_CHANGE:    Serial.printf_P(PSTR("Aenderung (Maske 0x%02X)\n"), r.changedMask); break;
    case CMD_UNCHANGED: Serial.println(F("bereits eingestellt")); break;
    case CMD_RESET:     Serial.println(F("RESET")); break;
  }
  memset(smsText, 0, sizeof(smsText));                   // Text nicht länger als nötig halten

  if (r.type == CMD_REJECT) {
    smsFinish(idx);
    smsShowError(PSTR("SMS nicht verstanden"), PSTR(""));
    return;
  }
  smsExecute(idx, r);
}

// ------------------------------------------------------------
// Selbsttest auf dem Gerät (SELFTEST true): prüft PROGMEM-Zugriffe,
// Dekoder und Parser auf der echten Plattform. Vollständige Tests:
// tests/ForEx_2_2_1/test_sms.cpp auf dem PC.
// ------------------------------------------------------------
#if SELFTEST
static int stPass = 0, stFail = 0;
static void stCheck(bool ok, const __FlashStringHelper* what) {
  if (ok) stPass++; else { stFail++; Serial.print(F("[SELFTEST] FEHLER: ")); Serial.println(what); }
}
static uint8_t stParse(const char* txt, int pos, const char* code) {
  strncpy(smsText, txt, sizeof(smsText) - 1);
  smsText[sizeof(smsText) - 1] = 0;
  smsNormalize(smsText);
  SmsCmdResult r;
  smsParseCommand(smsText, DEFAULT_AIRPORT_CODES, r);
  if (pos == 0) return r.type == CMD_REJECT;
  return (r.type == CMD_CHANGE || r.type == CMD_UNCHANGED) && strcmp(r.codes[pos], code) == 0;
}
void smsSelfTest() {
  Serial.println(F("[SELFTEST] Start"));
  SmsPduInfo info;
  stCheck(smsDecodePdu("07911497949900F0040B911400000000F000006221220285924018"
                       "CCB79BFC7683C2753308FA9EA7E9E9B71B544EBBE7", 40,
                       smsText, sizeof(smsText), info) == PDU_OK &&
          strcmp(smsText, "london auf position eins") == 0, F("PDU GSM7"));
  stCheck(smsDecodePdu("07911497949900F0040B911400000000F00008622122121071403800530"
                       "0E3006F0020005000610075006C006F002000610075006600200050006F00730069"
                       "00740069006F006E002000730065006300680073", 75,
                       smsText, sizeof(smsText), info) == PDU_OK &&
          strcmp(smsText, "sao paulo auf position sechs") == 0, F("PDU UCS2"));
  stCheck(stParse("london auf position eins", 1, "LHR"), F("London 1"));
  stCheck(stParse("sao paulo auf 6.", 6, "GRU"), F("Sao Paulo 6"));
  stCheck(stParse("tokio auf drei", 3, "HND"), F("Tokio 3"));
  stCheck(stParse("new york auf 2", 2, "JFK"), F("New York 2"));
  stCheck(stParse("bengaluru auf funf", 5, "BLR"), F("Bengaluru 5"));
  stCheck(stParse("addis abeba auf 4", 4, "ADD"), F("letzter Eintrag-Bereich"));
  stCheck(stParse("casablanca auf 4", 4, "CMN"), F("letzter Alias"));
  stCheck(stParse("tz 3 nrt", 3, "NRT"), F("TZ 3 NRT"));
  stCheck(stParse("tz dxb lhr", 1, "LHR"), F("TZ DXB LHR"));
  stCheck(stParse("london auf 7", 0, ""), F("London 7"));
  stCheck(stParse("tz 3 dbx", 0, ""), F("DBX"));
  stCheck(stParse("tz reset 1 hnd", 0, ""), F("RESET+"));
  stCheck(smsCrc32((const uint8_t*)"123456789", 9) == 0xCBF43926UL, F("CRC32"));
  memset(smsText, 0, sizeof(smsText));
  Serial.printf_P(PSTR("[SELFTEST] Ende: %d bestanden, %d fehlgeschlagen\n"), stPass, stFail);
}
#endif
