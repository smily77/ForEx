# ForEx 2.2 – GSM/LTE Wechselkurs- und Weltuhren-Anzeige mit SMS-Konfiguration

ESP8266-basiertes Tischgerät mit ST7735-TFT-Display. Zeigt die lokale Uhrzeit (Zürich), sechs Weltuhren und drei CHF-Wechselkurse (USD, EUR, GBP) an. Datenverbindung und Zeitabfrage erfolgen ausschliesslich über das **BK-7670 LTE-Modul** – kein WLAN nötig.

**Neu in 2.2:** Die sechs Weltuhren lassen sich per SMS dauerhaft umstellen – per Siri-Diktat («Hey Siri, sende an ForEx: London auf Position eins») oder technisch (`TZ 3 HND`). Siehe [SMS-Konfiguration](#sms-konfiguration-der-weltuhren).

> **Sicherheitshinweis:** Es gibt bewusst keinen Absenderfilter und keine
> SMS-PIN. **Jede Person, die die Nummer der SIM kennt, kann die sechs
> Weltuhren umstellen.** Mehr kann eine SMS nicht bewirken: keine
> AT-Kommandos, keine Neustarts, keine Internetabfragen, keine Antwort-SMS.

---

## Hardware

| Bauteil | Modell | Bemerkung |
|---------|--------|-----------|
| Mikrocontroller | ESP8266 (ESP-12) | 3.3 V, 80 MHz |
| Display | ST7735 TFT 160 × 128 px | SPI |
| LTE-Modul | BK-7670 (AND Global), intern SIMCom A7670E-LASA, FW A131B04A7670M6C | UART, 19 200 Baud |
| SIM | M-Budget/Migros Mobile (Swisscom-Netz) | SMS-Speicher auf der SIM, 50 Plätze |
| Helligkeitssteuerung | LDR + 500k-Trimmer, PNP-Transistor | Messung an A0, PWM an GPIO 0 |
| Stromversorgung | 5 V USB/Netzteil, DC/DC 5 V → 3,3 V | LTE-Modul direkt an 5 V |

Schaltplan: [Cirquit/Forex_2_cirquit.pdf](../Cirquit/Forex_2_cirquit.pdf).

---

## Pin-Belegung

| GPIO | Richtung | Funktion | Bauteil |
|:----:|----------|----------|---------|
| 0 | Ausgang | PWM – Hintergrundbeleuchtung | TFT LED |
| 2 | Ausgang | TFT Data/Command | ST7735 DC |
| 4 | **Eingang** | UART RX ← Modul TX | BK-7670 TX |
| 5 | **Ausgang** | UART TX → Modul RX | BK-7670 RX |
| 12 | Ausgang | TFT Reset | ST7735 RST |
| 13 | Ausgang | SPI MOSI | ST7735 |
| 14 | Ausgang | SPI CLK | ST7735 |
| 15 | Ausgang | TFT Chip-Select | ST7735 CS |
| A0 | Eingang | Analog – Helligkeit | LDR / 500k-Trimmer |

> **UART-Verbindung:** GPIO 4/5 sind direkt mit TXD/RXD des BK-7670 verbunden, ohne Pegelwandler – das funktioniert im Gerät. Das Modul selbst hängt an 5 V, weil es beim Senden Stromspitzen bis etwa 2 A zieht.

---

## Dateistruktur

```
ForEx_2_2/
├── ForEx_2_2.ino         Hauptsketch: Konfiguration, Standard-Codes, setup(), loop(), Watchdog
├── X_InternetInfo.ino    Wechselkurse via LTE (AT+HTTPINIT / HTTPACTION)
├── x_subroutines.ino     AT-Kommunikation, LTE-Init, GSM-Zeit, DST-Berechnungen
├── x_printsubs.ino       Display-Funktionen (Hauptanzeige, SMS-Meldung)
├── x_sms.ino             SMS: Modem, Abfrage, Ausführung, EEPROM, TFT-Meldung, Diagnose
├── SmsLogic.h            hardwareunabhängig: PDU-Dekoder, Normalisierung, Parser, CRC32
├── AirportDatabase.h     Zeitzonendatenbank (84 Flughäfen) + Städteverzeichnis, PROGMEM
├── schema.md             Schaltungsschema als Mermaid-Diagramme
└── README.md             Diese Datei

tests/ForEx_2_2/
└── test_sms.cpp          Host-Test von SmsLogic.h (g++), ausserhalb des Sketch-Ordners
```

---

## Konfiguration

### Provider / APN

In `ForEx_2_2.ino`:

```cpp
#define ACTIVE_PROVIDER  0   // 0 = M-Budget Mobile (Swisscom)
                             // 1 = Digital Republic (Salt)
```

> Aktuell eingestellt: **0** (M-Budget Mobile, APN `gprs.swisscom.ch`).
> Im Betrieb bestätigt: `+COPS: 0,2,"22801",7` – MCC/MNC 228-01 (Swisscom), LTE.

| Wert | Provider | Netz | APN |
|:----:|----------|------|-----|
| `0` | M-Budget Mobile | Swisscom | `gprs.swisscom.ch` |
| `1` | Digital Republic | Salt | `internet` |

Anderen Provider: `LTE_APN` und `PROVIDER_NAME` direkt als String eintragen.

### Weltuhren (Airport-Codes)

In `ForEx_2_2.ino` – die **einzige** Stelle mit Standardwerten:

```cpp
const char DEFAULT_AIRPORT_CODES[7][4] = {
  "ZRH",  // 0: Lokale Zeit (immer Zürich)
  "DXB",  // 1: Dubai
  "SIN",  // 2: Singapore
  "IAD",  // 3: Washington DC
  "SYD",  // 4: Sydney
  "BLR",  // 5: Bangalore
  "SFO"   // 6: San Francisco
};
```

Index 0 ist immer die Heimatzone (ZRH) und per SMS nicht änderbar. Die Positionen 1–6 sind die sichtbaren Weltuhren: **oben links, Mitte, rechts = 1, 2, 3; unten links, Mitte, rechts = 4, 5, 6**. Sie können frei aus `AirportDatabase.h` gewählt werden. DST wird automatisch berechnet (EU, US, AU, NZ).

Diese Werte gelten beim Erststart, bei ungültigem EEPROM-Inhalt und nach `TZ RESET`. Per SMS gesetzte Werte haben Vorrang, bis sie zurückgesetzt werden. Ein ungültiger Standardcode wird beim Start seriell (`[FEHLER] Standardcode …`) und auf dem TFT gemeldet.

---

## Funktionsweise

### Startup-Ablauf

```
1. TFT initialisieren
2. Weltuhr-Belegung aus dem EEPROM laden (sonst Standardwerte)
3. BK-7670 initialisieren (AT, APN, PDP-Kontext)
4. Zeitzonen aus AirportDatabase.h laden (kein Datenvolumen)
5. Startzeit aus der Moduluhr (AT+CCLK?, bei der Netzanmeldung per NITZ gestellt)
6. Wechselkurse per HTTPS/LTE abrufen (bis 3 Versuche) und dabei
   die Uhr nach dem HTTP-Date-Header genau stellen
7. Display rendern, Watchdog starten
8. erst in loop(): SMS-Empfang einrichten und Speicher abfragen
```

### Hauptschleife

- Jede Minute: Display neu rendern + Statuszeile auf den seriellen Port
- Jede Minute: Sommer-/Winterzeitwechsel der Heimatzone prüfen
- Alle 6 Stunden (zur vollen Stunde): Moduluhr protokollieren; übernommen
  wird sie nur, wenn die letzte HTTP-Zeit älter als 26 h ist
- Täglich um **17:00 Uhr**: neue Kurse laden und Uhr stellen
  (Retry nach 30 s, danach LTE-Reinit und letzter Versuch)
- Ohne gültige Kurse: alle 15 min nachholen, höchstens 8 Versuche pro Tag
- A0-Analogwert → PWM-Helligkeit, alle 200 ms, unabhängig von `DEBUG`
- Alle 30 s: SIM-SMS-Speicher abfragen (nicht während einer TFT-Meldung)
- Unaufgeforderte Meldungen (URCs) des LTE-Moduls abholen und verwerfen
- Watchdog: 180 s ohne Minutenwechsel → `ESP.restart()`
  (während des Kursabrufs pausiert, da dieser länger dauern kann)

### Wechselkurs-Abfrage (`X_InternetInfo.ino`)

**API:** `https://api.exchangerate-api.com/v4/latest/EUR`
**Kein API-Key** nötig. Fastly CDN – breite TLS-Kompatibilität mit dem BK-7670.

```
Response (~2500 Bytes bis USD, alphabetische Reihenfolge):
{"base":"EUR","rates":{...,"CHF":0.9560,...,"GBP":0.8575,...,"USD":1.0853,...}}
```

**Berechnung:** Alle Kurse sind EUR-relativ. CHF/USD ergibt sich aus:

```
CHF/USD = rates["CHF"] / rates["USD"]  =  0.956 / 1.085  =  0.881
```

Analoges gilt für EUR und GBP. Das Ergebnis ist jeweils «wie viele CHF kostet 1 Einheit der Fremdwährung».

**AT-Sequenz:**
```
AT+HTTPTERM          → offene Session beenden
AT+HTTPINIT          → HTTP-Stack starten
AT+HTTPPARA="URL",…  → URL setzen (mit RX-ISR-Pause beim TX)
AT+HTTPACTION=0      → GET-Request senden
  warten auf: +HTTPACTION: 0,200,chunk
AT+HTTPHEAD          → Antwort-Header lokal lesen (Date: → Uhr stellen)
AT+HTTPREAD=0,<max>  → Body lesen (in 1024-Byte-Blöcken)
AT+HTTPTERM          → Session beenden
```

> **Achtung – zwei Eigenheiten des Moduls:**
>
> 1. Die API antwortet mit `Transfer-Encoding: chunked`. `AT+HTTPACTION`
>    meldet dann `0,200,chunk` statt einer Byte-Länge. `AT+HTTPREAD` muss
>    deshalb mit der Puffergrösse aufgerufen werden; das Ende wird am
>    Abschlussmarker `+HTTPREAD: 0` erkannt.
> 2. Das Modul liefert den Body in 1024-Byte-Blöcken und stellt **jedem
>    Block eine eigene Zeile `+HTTPREAD: <n>` voran** – mitten in den
>    Nutzdaten. Diese Marker müssen vor dem Parsen entfernt werden
>    (`stripHttpReadMarkers()`), sonst zerreissen sie Zahlenwerte.

### Uhrzeit (ohne zusätzliches Datenvolumen)

1. **HTTP-Date-Header (Hauptquelle):** Bei jedem Kursabruf liest
   `AT+HTTPHEAD` die Kopfzeilen der Antwort lokal aus dem Modul. Die Zeile
   `Date: Mon, 21 Dec 2026 14:31:50 GMT` stellt die ESP-Uhr; die seit dem
   Eintreffen der Antwort vergangene Zeit wird aufgeschlagen. Zusätzlich
   wird die Moduluhr nachgestellt.
2. **Moduluhr (Start und Notbehelf):**

   ```
   AT+CTZU=1    → NITZ aktivieren
   AT+CCLK?     → Modulzeit lesen: "YY/MM/DD,HH:MM:SS±ZZ" (ZZ = Viertelstunden)
   ```

   NITZ stellt diese Uhr nur bei der Netzanmeldung, danach läuft sie frei
   und driftet. Sie liefert deshalb nur die Startzeit und wird alle 6 h
   nur übernommen, wenn seit 26 h keine HTTP-Zeit mehr kam.

Intern läuft alles in UTC; Zürcher Lokalzeit und Sommer-/Winterzeit werden
daraus berechnet und jede Minute geprüft.

---

## Datenvolumen

| Vorgang | Methode | Volumen |
|---------|---------|:-------:|
| Wechselkurse | HTTPS GET exchangerate-api.com (inkl. TLS) | ~7 KB |
| Uhr stellen | HTTP-Date-Header derselben Antwort | **0 Byte** zusätzlich |
| Startzeit / Notbehelf | Moduluhr AT+CCLK? (NITZ) | **0 Byte** |
| Weltuhren per SMS | eingehende SMS | **0 Byte** |
| **Normalbetrieb** | ein Abruf täglich um 17:00 | **~7 KB/Tag, ~210 KB/Monat** |

Jeder Neustart löst einen zusätzlichen Abruf aus; Nachholversuche sind auf
8 pro Tag begrenzt. Damit reicht eine Prepaid-SIM mit wenigen MB im Monat.

---

## Display-Layout

```
┌─────────────────────────────────┐  160 × 128 px
│  HH:MM   DD MMM                 │  Lokalzeit ZRH (gross, fett, weiss)
│                                 │
│  DXB       SIN       IAD        │  Weltuhren Zeile 1 (gelb)
│  HH:MM    HH:MM    HH:MM        │
│                                 │
│  SYD       BLR       SFO        │  Weltuhren Zeile 2 (gelb)
│  HH:MM    HH:MM    HH:MM        │
│                                 │
│  USD       EUR       GBP        │  Wechselkurse (grün)
│  x.xxxx   x.xxxx   x.xxxx      │  CHF pro 1 Einheit
└─────────────────────────────────┘
```

Während einer SMS-Meldung ersetzt eine zweizeilige Meldung vorübergehend die Kurszeile (Standardschrift 6 × 8 px, max. 26 Zeichen). Uhrzeit, Datum und alle Weltuhren bleiben sichtbar; geänderte Codes sind während der Bestätigung grün:

```
│  SIN       SIN       HND        │  ← geänderte Codes grün
│  ...                            │
│  TZ: 3 Uhren geaendert          │  grün (Fehler: rot)
│  gespeichert                    │  weiss
```

---

## Benötigte Arduino-Bibliotheken

| Bibliothek | Zweck |
|------------|-------|
| `TimeLib` | Zeitverwaltung (`setTime`, `hour()`, `minute()` …) |
| `SoftwareSerial` | UART zum LTE-Modul |
| `Adafruit_GFX` | Grafik-Grundlage |
| `Adafruit_ST7735` | TFT-Treiber |
| `Streaming` | Komfortabler Serial-Output |
| `Ticker` | ISR-basierter Watchdog-Timer |
| `EEPROM` | Speicherung der Weltuhr-Belegung (Core-Bestandteil) |
| `ESP8266WiFi` | nur um den WiFi-Stack abzuschalten (Core-Bestandteil) |

### Credentials.h

Der Sketch bindet `Credentials.h` ein, die `GPSII_PIN` (die PIN der
SIM-Karte) definiert. Diese Datei liegt bewusst **nicht** im Sketch-Ordner,
sondern im Arduino-Bibliotheksverzeichnis, damit sie ausserhalb des Repos
bleibt und von mehreren Sketches geteilt werden kann:

```
Dokumente\Arduino\libraries\MyLGFXConfigs\Credentials.h
```

```cpp
const char* GPSII_PIN = "1234";   // "" = SIM ohne PIN-Abfrage
```

Die Zeile `SIM PIN-Sperre:` im Boot-Log zeigt, ob die PIN überhaupt
gebraucht wird: `+CLCK: 1` = PIN-Abfrage auf der Karte aktiv,
`+CLCK: 0` = deaktiviert. Der Status gehört zur Karte, nicht zur Sitzung.

> **Wichtig – keine `Credentials.h` im Sketch-Ordner anlegen!**
> `#include "Credentials.h"` durchsucht zuerst das Sketch-Verzeichnis.
> Eine Datei gleichen Namens dort verdeckt die echte lautlos, und der
> Sketch wird mit den falschen Werten gebaut. `.gitignore` enthält
> `Credentials.h` nur noch als Sicherheitsnetz.

Ob der Build die richtige Datei nimmt, zeigt `arduino-cli compile -v`:

```
Alternativen für Credentials.h: [MyLGFXConfigs@1.0.0]
```

Board: **ESP8266** (Arduino Board Manager → `esp8266 by ESP8266 Community`)

Getesteter Stand (22.12.2026):

| Komponente | Version / Einstellung |
|---|---|
| arduino-cli | 1.5.1 |
| ESP8266-Core | 3.1.2 |
| FQBN | `esp8266:esp8266:nodemcuv2:eesz=4M2M,xtal=80` (4 MB Flash, 2 MB FS, 80 MHz) |
| Adafruit GFX Library | 1.12.6 |
| Adafruit ST7735 and ST7789 Library | 1.11.0 |
| Adafruit BusIO | 1.17.4 |
| Time | 1.6.1 |
| Streaming | 6.3.0 |

```
arduino-cli compile --fqbn "esp8266:esp8266:nodemcuv2:eesz=4M2M,xtal=80" ForEx_2_2
arduino-cli upload  -p COM15 --fqbn "esp8266:esp8266:nodemcuv2:eesz=4M2M,xtal=80" ForEx_2_2
```

Ein normaler Upload löscht den Flash nicht vollständig; die gespeicherte Belegung bleibt erhalten, solange das Flash-Layout (`eesz`) gleich bleibt.

---

## Diagnose

Der serielle Port läuft **immer** mit **115200 Baud** – auch im
Produktionsbetrieb. Boot-Grund, Init-Schritte, Kursabruf und ein
Minutentakt werden grundsätzlich ausgegeben. Ohne diese Grundausgabe
liess sich ein Fehlerfall am Gerät nicht nachvollziehen.

Typischer Start (Sollzustand):

```
===== ForEx v2.2 =====
Boot-Grund : External System
Freier Heap: 46048
Provider   : M-Budget Mobile
APN        : gprs.swisscom.ch
WiFi-Modus : 0
[OK] SIM bereit
SIM PIN-Sperre: +CLCK: 1    OK
[OK] Netz-Registrierung nach 0 s
[OK] Datenverbindung: +CGPADDR: 1,10.37.16.125    OK
Operator:   +COPS: 0,2,"22801",7    OK
[OK] LTE-Init abgeschlossen
[OK] Zeit gesetzt: 22:52:06  23.08.2026
[OK] Kurse nach 6321 ms: CHF/USD 0.8000  CHF/EUR 0.9360  CHF/GBP 1.0935
[22:53] Heap 35264  A0 1024
```

Zusätzliche Zeilen in 2.2 (Beispiele aus dem Hardwaretest):

```
[EEPROM] Kein gueltiger Inhalt -> Standardwerte: DXB SIN IAD SYD BLR SFO
[SMS] Modem Model: A7670E-LASA
[SMS] Empfang eingerichtet (PDU, SIM-Speicher)
[SMS] 1 Nachricht(en) im Speicher, bearbeite Nr. 1
[SMS] Codierung UCS2, 28 Zeichen -> Aenderung (Maske 0x40)
[EEPROM] Gespeichert
[SMS] Position 6: SFO > GRU
[SMS] Nachricht 1 geloescht
[TFT] Meldung Bestaetigung sichtbar fuer 5000 ms
[TFT] Meldung beendet nach 5000 ms, Normalanzeige
[22:04] A0 321  [MEM] Minute: Heap 33200 Block 33200 Frag 0% Stack 2192 | min 33200/33200 max 0% min 2192
```

`[MEM]`: freier Heap, grösster freier Block, Fragmentierung, freier Stack, dahinter die kleinsten bzw. höchsten seit dem Start beobachteten Werte. Absender, SMS-Texte, IMEI und rohe AT-Antworten werden nie ausgegeben.

Danach je Minute eine Statuszeile. **`Heap` muss konstant bleiben** –
ein stetig fallender Wert wäre ein Speicherleck.

`Boot-Grund` ist der wichtigste Wert bei Problemen:

| Wert | Bedeutung |
|------|-----------|
| `External System` | normaler Reset (Reset-Taste, Upload, DTR) |
| `Power on` | Netzteil eingesteckt |
| `Hardware Watchdog` | Code blockierte > 8 s ohne den WDT zu füttern |
| `Software Watchdog` | Code blockierte > 3 s ohne `yield()` |
| `Exception` | Absturz – die folgende Zeile enthält `epc1`/`ctx` |

### Ausführliches AT-Protokoll

```cpp
#define DEBUG        true    // jedes AT-Kommando + jede Antwort
#define TIMINGDEBUG  true    // Kursabruf alle N Minuten statt täglich 17:00
#define TIMINGDEBUG_INTERVAL_MIN  3
```

`TIMINGDEBUG` ist zum Testen des Kursabrufs gedacht – damit muss man
nicht bis 17:00 Uhr warten. **Beide vor dem Produktivbetrieb wieder auf
`false` setzen** (`DEBUG true` erzeugt sehr viel Ausgabe).

---

## SMS-Konfiguration der Weltuhren

### Siri-Diktat

Für den spontanen Anruf bei Kunden und Tochtergesellschaften: Stadt nennen, Position nennen – Code und bisherige Belegung muss man nicht kennen.

> «Hey Siri, sende an ForEx: **London auf Position eins**»

Das iPhone übernimmt die Spracherkennung, das Gerät wertet nur den SMS-Text aus. Zwei gleichwertige Formen, das Wort «Position» ist optional:

```
<Stadt> auf <Zahl>
<Stadt> auf Position <Zahl>
```

| SMS-Text | Ergebnis |
|---|---|
| `London auf eins` / `London auf 1` / `London auf Position eins` | LHR oben links |
| `São Paulo auf Position sechs` (so schreibt Siri) | GRU unten rechts |
| `San Paulo auf fünf` | GRU unten Mitte |
| `Tokio auf Position drei` | HND oben rechts |
| `New York auf 2` | JFK oben Mitte |
| `London, auf eins!` | LHR oben links |

- Zahlen: `1`–`6` oder `eins zwei drei vier fünf (fuenf, funf) sechs`
- Gross-/Kleinschreibung, mehrfache Leerzeichen, ein Komma direkt nach der Stadt und **ein** abschliessendes `.` `?` `!` sind egal; Akzente und Umlaute werden auf den Grundbuchstaben reduziert (`São` = `Sao`, `Zürich` = `Zurich`).
- Verglichen wird der **ganze** Text. Abgelehnt werden u.a. `London auf`, `London 1`, `London auf 7`, `London auf Position Position 1`, `London auf eins zwei`, `Ich fliege nach London auf Position 1` und unbekannte Städte. Es gibt keine Ähnlichkeitssuche.
- Eine Diktat-SMS ändert genau eine Weltuhr. Die gleiche Stadt darf auf mehreren Positionen stehen.

### Technische Syntax

| SMS | Bedeutung |
|---|---|
| `TZ 3 HND` | Position 3 auf HND |
| `TZ DXB LHR` | die (eindeutig) mit DXB belegte Uhr auf LHR |
| `TZ 1 LHR 3 HND 6 JFK` | mehrere Positionen |
| `TZ DXB LHR SIN HND` | mehrere bisherige Codes ersetzen |
| `TZ 1 LHR SIN HND` | Position und bisherigen Code mischen |
| `TZ RESET` | alle sechs Standardwerte aus dem Sketch |

Regeln:
- Quellen beziehen sich auf die Belegung **vor** der SMS: Position 1–6 oder ein dort genau einmal vorhandener Code. Ist ein Code doppelt belegt, geht nur die Positionsangabe.
- Jeder Zielcode muss in `AirportDatabase.h` stehen (z.B. `TZ 3 NRT` für Tokio-Narita).
- Abgelehnt: Positionen 0/7, fehlende Paare, unbekannte Quellen oder Ziele, doppelte Zuweisung derselben Position, Zusätze bei `RESET`, `TZ` vor einem Diktat.
- Alles oder nichts: die ganze SMS wird in einer temporären Belegung geprüft.
- **iPhone-Autokorrektur:** Sie zieht doppelte Wörter zusammen (`SIN SIN` → `SIN`) – solche Befehle vermeiden oder die Korrektur prüfen.

### Rückmeldung auf dem TFT

| Fall | Anzeige | Dauer |
|---|---|---|
| Eine Uhr geändert | `TZ 3: IAD > HND` / `gespeichert`, Code grün | 5 s |
| Mehrere geändert | `TZ: 3 Uhren geaendert` / `gespeichert`, Codes grün | 5 s |
| `TZ RESET` | `TZ RESET: Standardwerte` / `5 Uhren zurueckgesetzt` | 5 s |
| Gültig, schon so eingestellt | `TZ 3: HND` / `bereits eingestellt` (kein Flash-Schreiben) | 5 s |
| Nicht verstanden (Syntax, unbekannte Stadt, gewöhnlicher Text, nicht dekodierbar, mehrteilig) | **`SMS nicht verstanden`** rot | 20 s |
| Speichern fehlgeschlagen (nach 3 Versuchen) | `Speicherfehler` rot – SMS bleibt für weitere Versuche | 20 s |

`SMS_CONFIRMATION_MS` und `SMS_ERROR_MS` stehen im Hauptsketch. Die Dauer beginnt mit der sichtbaren Meldung, wird per `millis()` überlaufsicher gemessen (kein `delay()`) und übersteht Minutenwechsel. Danach erscheint automatisch die Normalanzeige. Während einer Meldung wird keine weitere SMS gelesen; wartende SMS kommen nacheinander mit voller Anzeigedauer an die Reihe.

Kein Absender und kein Text erscheinen auf dem Display. Es wird **keine Antwort-SMS** gesendet.

### Ablauf im Gerät

1. Nach dem Kursabruf (nie davor, siehe unten) wird das Modem eingestellt: `AT+CMGF=0` (PDU-Modus), `AT+CPMS="SM","SM","SM"`, `AT+CNMI=2,1,0,0,0`. Nach jeder LTE-Reinitialisierung erneut.
2. Alle `SMS_POLL_INTERVAL_MS` (30 s): `AT+CPMS?` liefert nur den Füllstand (wenige Bytes).
3. Liegt etwas vor: `AT+CMGL=4` zeilenweise durchgehen und die **älteste** Nachricht nach Zeitstempel des SMS-Centers wählen, dann `AT+CMGR=<n>` lesen.
4. PDU dekodieren (GSM-7 inkl. Umlauten, UCS2 für `ã` und Emoji), falten, normalisieren, parsen.
5. Ausführen → EEPROM schreiben → bei Erfolg anzeigen → einzeln löschen (`AT+CMGD=<n>`).

**Warum PDU-Modus?** Im Textmodus setzt das A7670 GSM-Umlaute falsch um (`ä` kommt als `{`), und ob eine SMS GSM-7 oder UCS2 ist bzw. Teil einer mehrteiligen SMS, ist dort nicht eindeutig erkennbar. Der PDU-Modus liefert DCS und Benutzerkopf direkt. Gemessen am 22.12.2026: Siri sendet `London auf eins` als GSM-7, `São Paulo auf Position sechs` als UCS2 (`ã` = U+00E3).

**Robustheit:**
- Unvollständig gelesene Nachrichten (Timeout, Länge passt nicht zum Kopf) bleiben gespeichert und werden erneut gelesen; erst nach 3 Fehlversuchen gelten sie als nicht dekodierbar. Keine irreführende Fehlermeldung bei einem einzelnen Lesefehler.
- Zeitstempel und CRC der zuletzt ausgeführten SMS stehen im EEPROM. Scheitert das Löschen und startet das Gerät neu, wird eine schon ausgeführte oder ältere SMS nur noch gelöscht – sie überschreibt keine neuere Änderung.
- Nach einem fehlgeschlagenen Löschen erscheint keine zweite Meldung für dieselbe SMS.
- Mehrteilige SMS werden nie ausgeführt; je Mehrteil-SMS erscheint die Fehlermeldung nur einmal.
- Feste Puffer (Zeile 400 B, Text 170 B), zeilenweise Auswertung, Zeitlimits je Befehl, `ESP.wdtFeed()`/`yield()` in allen Warteschleifen. Kein `String`, keine dynamische Speicherzuweisung, keine Rekursion.
- SMS-Fehler beeinträchtigen Uhr und Kurse nicht.

**Alle SMS werden gelöscht** – auch Service-SMS des Anbieters und alte Nachrichten. Das ist so gewollt: Die Kommunikation zum Konto läuft über das Webportal.

> **Wichtig – SMS-Einrichtung nie direkt vor dem Kursabruf:** Im ersten
> Entwurf lief die SMS-Einrichtung am Ende von `initLTE()`, unmittelbar vor
> dem HTTP-Abruf. Die `+HTTPACTION`-Meldung kam dann verstümmelt an, der
> Abruf scheiterte, und während der Wartezeit folgte ein Hardware-Watchdog-
> Reset – eine Neustartschleife, die bei jedem Durchgang Datenvolumen kostet.
> Seit die Einrichtung erst in `loop()` nach dem Kursabruf läuft, tritt das
> nicht mehr auf.

### Speicherung und Reset

- ESP8266-EEPROM-Emulation (eigener Flash-Sektor vor dem Dateisystem), Struktur `TzStore`: Kennung, Version, Flag «eigene Belegung», sechs nullterminierte Codes, Zeitstempel/CRC der letzten SMS, CRC32.
- Beim Laden werden Kennung, Version, CRC32 und jeder Code gegen die Datenbank geprüft; sonst gelten die Standardwerte.
- Geschrieben wird nur bei einer tatsächlichen Änderung. Erfolg erst nach `EEPROM.commit()` **und** Vergleich mit dem Flash; vorher wird nichts angezeigt oder übernommen.
- `TZ RESET` setzt das Flag zurück. Danach gelten immer die Standardwerte des **aktuell geflashten** Sketches – auch wenn diese später geändert werden.
- Die Belegung übersteht Neustart, Stromausfall und normale Firmware-Updates mit gleichem Flash-Layout.

### Datenverbrauch

Die SMS-Funktion verursacht **keinen** zusätzlichen IP-Datenverkehr und sendet keine SMS: alle Befehle laufen lokal zwischen ESP8266 und Modem. Empfangene SMS sind beim Anbieter kostenlos. Kein WLAN, Webserver, Cloud-Dienst oder zusätzlicher API-Aufruf.

---

## Unterstützte Städte und Airport-Codes

Für das Diktat hat jede Stadt einen bevorzugten Code (Städte mit mehreren Flughäfen: Tokio → HND, New York → JFK, Washington → IAD). Andere Codes bleiben über `TZ <Position> <Code>` erreichbar. Die Namen sind normalisiert angegeben – Gross-/Kleinschreibung und Akzente spielen keine Rolle (`São Paulo`, `Zürich`, `Bogotá`, `Montréal` funktionieren).

Gegenüber 2.1 entfernt: der doppelte Eintrag `ZRH` und der Phantasiecode `DBX`.

| Code | Ort (laut Datenbank) | Standard | DST | Diktat-Namen (normalisiert) |
|---|---|---|---|---|
| `ZRH` | Zürich, Schweiz | UTC+1 | EU | zurich, zuerich |
| `GVA` | Genf, Schweiz | UTC+1 | EU | genf, geneva, geneve |
| `LHR` | London Heathrow, UK | UTC+0 | EU | london |
| `CDG` | Paris Charles de Gaulle, Frankreich | UTC+1 | EU | paris |
| `FRA` | Frankfurt, Deutschland | UTC+1 | EU | frankfurt |
| `AMS` | Amsterdam, Niederlande | UTC+1 | EU | amsterdam |
| `MAD` | Madrid, Spanien | UTC+1 | EU | madrid |
| `BCN` | Barcelona, Spanien | UTC+1 | EU | barcelona |
| `FCO` | Rom, Italien | UTC+1 | EU | rom, rome, roma |
| `MXP` | Mailand, Italien | UTC+1 | EU | mailand, milan, milano |
| `VIE` | Wien, Österreich | UTC+1 | EU | wien, vienna |
| `CPH` | Kopenhagen, Dänemark | UTC+1 | EU | kopenhagen, copenhagen |
| `OSL` | Oslo, Norwegen | UTC+1 | EU | oslo |
| `ARN` | Stockholm, Schweden | UTC+1 | EU | stockholm |
| `HEL` | Helsinki, Finnland | UTC+2 | EU | helsinki |
| `IST` | Istanbul, Türkei (kein DST mehr seit 2016) | UTC+3 | – | istanbul |
| `ATH` | Athen, Griechenland | UTC+2 | EU | athen, athens |
| `PRG` | Prag, Tschechien | UTC+1 | EU | prag, prague |
| `WAW` | Warschau, Polen | UTC+1 | EU | warschau, warsaw |
| `DXB` | Dubai, VAE | UTC+4 | – | dubai |
| `DOH` | Doha, Qatar | UTC+3 | – | doha |
| `AUH` | Abu Dhabi, VAE | UTC+4 | – | abu dhabi |
| `CAI` | Kairo, Ägypten (DST ausgesetzt) | UTC+2 | – | kairo, cairo |
| `TLV` | Tel Aviv, Israel (eigene DST-Regeln, hier EU angenähert) | UTC+2 | EU | tel aviv |
| `RUH` | Riad, Saudi-Arabien | UTC+3 | – | riad, riyadh |
| `JED` | Jeddah, Saudi-Arabien | UTC+3 | – | jeddah, dschidda |
| `SIN` | Singapore | UTC+8 | – | singapur, singapore |
| `HKG` | Hong Kong | UTC+8 | – | hongkong, hong kong |
| `BKK` | Bangkok, Thailand | UTC+7 | – | bangkok |
| `ICN` | Seoul, Südkorea | UTC+9 | – | seoul |
| `NRT` | Tokyo Narita, Japan | UTC+9 | – | – |
| `HND` | Tokyo Haneda, Japan | UTC+9 | – | tokio, tokyo |
| `PEK` | Beijing, China | UTC+8 | – | peking, beijing |
| `PVG` | Shanghai, China | UTC+8 | – | shanghai |
| `DEL` | Delhi, Indien | UTC+5:30 | – | delhi, new delhi, neu delhi |
| `BOM` | Mumbai, Indien | UTC+5:30 | – | mumbai, bombay |
| `BLR` | Bangalore, Indien | UTC+5:30 | – | bangalore, bengaluru |
| `KUL` | Kuala Lumpur, Malaysia | UTC+8 | – | kuala lumpur |
| `CGK` | Jakarta, Indonesien | UTC+7 | – | jakarta |
| `MNL` | Manila, Philippinen | UTC+8 | – | manila |
| `TPE` | Taipei, Taiwan | UTC+8 | – | taipeh, taipei |
| `SYD` | Sydney, Australien | UTC+10 | AU | sydney |
| `MEL` | Melbourne, Australien | UTC+10 | AU | melbourne |
| `BNE` | Brisbane, Australien (Queensland hat kein DST) | UTC+10 | – | brisbane |
| `PER` | Perth, Australien (Western Australia hat kein DST) | UTC+8 | – | perth |
| `AKL` | Auckland, Neuseeland | UTC+12 | NZ | auckland |
| `CHC` | Christchurch, Neuseeland | UTC+12 | NZ | christchurch |
| `ADL` | Adelaide, Australien (UTC+9:30/+10:30) | UTC+9:30 | AU | adelaide |
| `JFK` | New York JFK, USA | UTC-5 | US | new york, new york city |
| `EWR` | Newark, USA | UTC-5 | US | newark |
| `LGA` | New York LaGuardia, USA | UTC-5 | US | – |
| `IAD` | Washington Dulles, USA | UTC-5 | US | washington, washington dc |
| `DCA` | Washington National, USA | UTC-5 | US | – |
| `BOS` | Boston, USA | UTC-5 | US | boston |
| `ORD` | Chicago O'Hare, USA | UTC-6 | US | chicago |
| `DFW` | Dallas/Fort Worth, USA | UTC-6 | US | dallas, fort worth |
| `IAH` | Houston, USA | UTC-6 | US | houston |
| `DEN` | Denver, USA | UTC-7 | US | denver |
| `LAX` | Los Angeles, USA | UTC-8 | US | los angeles |
| `SFO` | San Francisco, USA | UTC-8 | US | san francisco |
| `SEA` | Seattle, USA | UTC-8 | US | seattle |
| `PDX` | Portland, USA | UTC-8 | US | portland |
| `LAS` | Las Vegas, USA | UTC-8 | US | las vegas |
| `PHX` | Phoenix, USA (Arizona hat kein DST) | UTC-7 | – | phoenix |
| `MIA` | Miami, USA | UTC-5 | US | miami |
| `ATL` | Atlanta, USA | UTC-5 | US | atlanta |
| `YYZ` | Toronto, Kanada | UTC-5 | US | toronto |
| `YVR` | Vancouver, Kanada | UTC-8 | US | vancouver |
| `YUL` | Montreal, Kanada | UTC-5 | US | montreal |
| `MEX` | Mexico City, Mexiko | UTC-6 | US | mexiko stadt, mexico city, mexiko, mexico |
| `GRU` | São Paulo, Brasilien (kein DST mehr seit 2019) | UTC-3 | – | sao paulo, san paulo, san paolo, sao paolo |
| `GIG` | Rio de Janeiro, Brasilien | UTC-3 | – | rio de janeiro, rio |
| `EZE` | Buenos Aires, Argentinien (kein DST mehr seit 2009) | UTC-3 | – | buenos aires |
| `SCL` | Santiago, Chile (DST-Regeln komplex, hier vereinfacht) | UTC-3 | – | santiago, santiago de chile |
| `LIM` | Lima, Peru | UTC-5 | – | lima |
| `BOG` | Bogotá, Kolumbien | UTC-5 | – | bogota |
| `JNB` | Johannesburg, Südafrika | UTC+2 | – | johannesburg |
| `CPT` | Kapstadt, Südafrika | UTC+2 | – | kapstadt, cape town |
| `NBO` | Nairobi, Kenia | UTC+3 | – | nairobi |
| `ADD` | Addis Abeba, Äthiopien | UTC+3 | – | addis abeba, addis ababa |
| `LOS` | Lagos, Nigeria | UTC+1 | – | lagos |
| `ALG` | Algier, Algerien | UTC+1 | – | algier, algiers |
| `TUN` | Tunis, Tunesien | UTC+1 | – | tunis |
| `CMN` | Casablanca, Marokko (DST-Regeln komplex) | UTC+1 | – | casablanca |

Bekannte Vereinfachungen der Datenbank (unverändert übernommen): Santiago `SCL` ohne chilenische Sommerzeit, Tel Aviv `TLV` mit EU-Regel angenähert, Casablanca `CMN` ohne Ramadan-Umstellung, Kairo `CAI` ohne die 2023 wieder eingeführte Sommerzeit.

---

## Ressourcen (Build mit identischer Toolchain)

| | ForEx 2.1 | 2.2 ohne Stadtparser | **ForEx 2.2** | Reserve 2.2 |
|---|---:|---:|---:|---:|
| Statisches RAM | 35 492 B | 36 356 B | **36 436 B** (+944) | 43 756 B von 80 192 |
| IRAM | 62 899 B | 62 911 B | **62 911 B** | 2 625 B von 65 536 |
| Programm-Flash (IROM) | 286 540 B | 301 384 B | **304 440 B** (+17 900) | 744 136 B von 1 048 576 |

- **Stadtparser allein** (Diktat-Syntax, Städteverzeichnis mit 119 Namen): +3 056 B Flash, +80 B RAM – deutlich unter den Zielwerten (12 KiB / 1 KiB).
- Der übrige Mehrbedarf entfällt auf die SMS-Infrastruktur (PDU-Dekoder, Modem-Ablauf, EEPROM, Anzeige, Protokoll). Davon ~1,8 KB allein für `ESP.getMaxFreeBlockSize()`/`getHeapFragmentation()`: beide rufen im Core `umm_info()` auf, das printf-Code mitbringt (abschaltbar mit `-DHEAP_DIAG=0`, nur für Messungen).
- Konstante Texte liegen per `F()`/`PSTR()` im Flash.

Gemessene Laufzeitreserven (Hardwaretest 22.12.2026, je kleinster Wert):

| Messpunkt | freier Heap | grösster Block | Fragmentierung | freier Stack |
|---|---:|---:|---:|---:|
| Boot | 43 496 | 43 496 | 0 % | 3 248 |
| nach LTE-Init | 33 440 | 33 440 | 0 % | 3 152 |
| SMS-Verarbeitung, nach EEPROM-Schreiben und Bestätigung | 33 200 | 33 200 | 0 % | 2 192 |
| Ende Stabilitätstest | 33 200 | 33 200 | 0 % | 2 192 |

Der Heap blieb über alle SMS-Vorgänge konstant (kein Leck); der Stack-Tiefstwert entsteht beim ersten SMS-Poll (AT-Zeilenleser + Parser) und ändert sich danach nicht mehr.

---

## Tests

**Automatisiert** (`tests/ForEx_2_2/test_sms.cpp`, testet den unveränderten `SmsLogic.h`):

```
cd tests/ForEx_2_2
g++ -std=c++17 -Wall -Wextra -O1 -o test_sms test_sms.cpp && ./test_sms
→ 11798 Pruefungen bestanden, 0 fehlgeschlagen
```

Abgedeckt: alle Beispiele aus diesem README, Kurz-/Langform × Ziffer/Zahlwort für jede Position, alle Zahlwörter und verbindlichen Zuordnungen, Normalisierung (`  sAN   paulo, auf Position SECHS! `, zerlegtes `ã`), alle Ablehnungsfälle, technische Syntax inkl. Teiländerung/Doppelzuweisung/mehrdeutige Quelle/`TZ RESET 1 HND`, Eindeutigkeit und Datenbank-Abdeckung aller Namen, echte und künstliche PDUs (GSM-7 mit Umlauten und Escape, UCS2, Emoji, Benutzerkopf mit Füllbits, mehrteilig, 8-Bit, komprimiert, abgeschnitten, falsche Länge, ungültige Hex-Zeichen, maximale Länge, Pufferüberlauf), Zeitstempelordnung, EEPROM-Abbild (CRC defekt, unbekannter/nicht terminierter Code, Version, gelöschter Sektor), Anzeigedauer bei 4 999/5 000 und 19 999/20 000 ms inkl. `millis()`-Überlauf.

**Auf dem Gerät:** `-DSELFTEST=true` führt beim Start 15 Prüfungen auf der echten Plattform aus (PROGMEM-Zugriffe, Dekoder, Parser): 15/15 bestanden.

**Hardwaretest 22.12.2026** (ESP8266 an COM15, echte SMS vom iPhone):

| Test | Ergebnis |
|---|---|
| Siri «London auf Position eins» / «London auf eins» (GSM-7) | LHR oben links ✓ |
| Siri «São Paulo auf Position sechs» (UCS2) | GRU unten rechts, Ortszeit korrekt ✓ |
| `San Paulo auf fünf` (Alias, ü) | GRU unten Mitte ✓ |
| `TZ 3 HND` | IAD > HND, 5 s Bestätigung grün ✓ |
| `TZ LHR SIN IAD HND 4 JFK` (Code + Position, mehrfach) | 3 Uhren geändert, ein Schreibvorgang ✓ |
| Neustart nach Firmware-Upload | Belegung SIN SIN HND / JFK GRU GRU aus EEPROM ✓ (Sichtprüfung TFT; Bootzeile vom Monitor verpasst) |
| `London auf sieben` | 20 000 ms «SMS nicht verstanden», danach Normalanzeige, Belegung unverändert, keine Wiederholung ✓ |
| «fünf ü ö» (gewöhnlicher Text) | 20 s Fehlermeldung ✓ |
| `TZ RESET` (2×) | exakt die sechs Standardwerte ✓ |
| mehrere wartende SMS | nacheinander, älteste zuerst, je volle Anzeigedauer ✓ |
| Fehlermeldung über Minutenwechsel | bleibt bis zum Ablauf stehen ✓ |
| Stabilität | Endgültige Firmware 22:00–22:13 (13 min, davon 6 min nach dem letzten Test): kein Reset, keine AT-Timeouts oder Modemfehler, Heap konstant 33 200 B, Minutentakt lückenlos ✓ |

Nicht real, nur simuliert getestet: nicht dekodierbare PDU, abgeschnittene Modemdaten, EEPROM-Schreibfehler, Löschfehler.

---

## Einschränkungen

- **Jede Person mit der SIM-Nummer** kann die Weltuhren ändern (gewollt, kein Absenderfilter).
- Während eines Kursabrufs (bis ca. 2 min inkl. Wiederholung) blockiert die Hauptschleife wie in 2.1: eine laufende Meldung steht dann entsprechend länger, eingehende SMS werden danach verarbeitet.
- Mit 30 s Abfrageintervall erscheint eine Änderung bis zu ~30 s nach dem Eintreffen.
- Mehrteilige SMS (> 160 GSM- bzw. > 70 UCS2-Zeichen) werden abgelehnt – kein gültiger Befehl ist so lang.
- Die iPhone-Autokorrektur kann technische Befehle verändern (z.B. doppelte Wörter).
- Die Stabilität wurde nur im Kurztest beobachtet; für den Dauerbetrieb siehe Abschluss.

---

## Behobene Fehler (Stand 2026-12-21)

Diese Punkte verursachten das Verhalten «läuft mal, läuft mal nicht,
stürzt manchmal ab»:

| Problem | Ursache | Behebung |
|---------|---------|----------|
| Dauernde Neustarts, sporadische AT-Fehler | WiFi war nie abgeschaltet. Im Flash standen noch Zugangsdaten aus ForEx_1_1 (`NECpresenter`); der SDK versuchte endlos zu verbinden. Die WiFi-Interrupts zerstörten das Bit-Timing des SoftwareSerial (19200 Baud). | `WiFi.persistent(false)` + `disconnect(true)` + `mode(WIFI_OFF)` + `forceSleepBegin()` am Anfang von `setup()`; Flash einmalig komplett gelöscht |
| `rst cause:4 / wdt reset` kurz nach jedem Kursabruf | Die URCs des LTE-Moduls wurden zwischen den Abrufen nie gelesen; der ISR-Puffer des SoftwareSerial lief voll und der RX-Interrupt blieb dauerhaft aktiv | `while (lteSerial.available()) lteSerial.read();` + `ESP.wdtFeed()` in `loop()` |
| `rst cause:4` mitten im Lesen des Bodys | In der `AT+HTTPREAD`-Schleife fehlte `ESP.wdtFeed()` | ergänzt, zusätzlich `delay(1)` |
| Kursabruf dauerte immer 35 s | Chunked-Antwort: das abschliessende `OK` kam nie, die Schleife lief stets ins 30-s-Timeout | Abbruch bei `+HTTPREAD: 0` bzw. nach 2 s ohne neue Bytes → jetzt ~6,5 s |
| CHF/USD war identisch mit CHF/EUR | Der Blockmarker `+HTTPREAD: 217` stand mitten im Wert: `"USD":1` ⼁ `.17` → `atof()` las 1.0 | `stripHttpReadMarkers()` vor dem Parsen |
| Retry nach Fehlversuch griff nie | Die Bedingung prüfte `fxValue[0]`, das nach dem ersten Erfolg dauerhaft gültig blieb | `catchCurrencies()` liefert jetzt `bool` |
| Watchdog-Reset während des Kursabrufs | Der 180-s-Ticker lief während eines Abrufs weiter, der inkl. Retry länger dauern kann | Ticker während des Abrufs pausiert |
| Helligkeit im Debug-Modus tot | Regelung war an `if (!DEBUG)` gekoppelt | entkoppelt, zusätzlich auf 200 ms gedrosselt |
| Projekt nicht baubar | Mehrere Bibliotheken waren nicht installiert (Adafruit GFX, ST7735, Time) | über `arduino-cli lib install` ergänzt |
| SIM-Init scheiterte beim Kaltstart | `AT` wurde nur 2x über ~6 s versucht, `AT+CPIN?` genau einmal abgefragt. Beim Warmstart (nur ESP-Reset) fiel das nie auf, weil das Modul durchlief | auf Modul (bis 30 s) und SIM (bis 25 s) wird jetzt gewartet |
| PIN-Eingabe nur bei Provider 0 | Eingabe war in `#if ACTIVE_PROVIDER == 0` eingeschlossen – die PIN gehört aber zur SIM, nicht zum Anbieter | Bedingung entfernt |
| Kursabruf scheiterte nach echtem Kaltstart | `AT+CGACT` quittiert sofort mit `OK`, die Datenverbindung ist aber noch nicht nutzbar – `AT+HTTPINIT` antwortet dann mit `ERROR`. Beim Warmstart nie sichtbar, weil das Modul die Verbindung hält | wartet jetzt über `AT+CGPADDR=1` auf eine echte IP (bis 20 s) |
| Display hätte bis 17:00 Uhr `0.0000` gezeigt | Der Startabruf hatte nur einen einzigen Retry; danach war der nächste Versuch erst am Folgetag | 3 Startversuche mit wachsendem Abstand, danach Nachholversuch alle 15 Min (max. 8), bis einer gelingt |
| Risiko SIM-Sperre | Bei abgelehnter PIN startete das Gerät neu und sendete die PIN erneut – nach drei Versuchen ist die SIM PUK-gesperrt | `haltWithMessage()`: bei abgelehnter PIN oder `SIM PUK` hält das Gerät dauerhaft an |
| Uhr ging mit der Zeit nach | Die ESP-Uhr wurde alle 6 h auf die Moduluhr gesetzt; NITZ stellt diese aber nur bei der Netzanmeldung, danach driftet sie | Uhr wird beim Kursabruf nach dem HTTP-Date-Header gestellt, Moduluhr nur noch als Notbehelf |

> **Bekannter Fehler, behoben in [ForEx 2.2.1](../ForEx_2_2_1):** Die aus 1.1
> übernommene Sommerzeitberechnung beginnt die US-Sommerzeit eine Woche zu
> spät, die australische immer am 1. Oktober und die neuseeländische 3–4
> Tage zu spät; für US/AU/NZ gilt ausserdem der UTC-Kalendertag statt der
> Ortszeit.
