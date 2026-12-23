# ForEx 2.1 – GSM/LTE Wechselkurs- und Weltuhren-Anzeige

ESP8266-basiertes Tischgerät mit ST7735-TFT-Display. Zeigt die lokale Uhrzeit (Zürich), sechs Weltuhren und drei CHF-Wechselkurse (USD, EUR, GBP) an. Datenverbindung und Zeitabfrage erfolgen ausschliesslich über das **BK-7670 LTE-Modul** – kein WLAN nötig.

---

## Hardware

| Bauteil | Modell | Bemerkung |
|---------|--------|-----------|
| Mikrocontroller | ESP8266 (ESP-12) | 3.3 V, 80 MHz |
| Display | ST7735 TFT 160 × 128 px | SPI |
| LTE-Modul | BK-7670 (AND Global) | UART, 19 200 Baud |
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
ForEx_2_1/
├── ForEx_2_1.ino         Hauptsketch: Konfiguration, setup(), loop(), Watchdog
├── X_InternetInfo.ino    Wechselkurse via LTE (AT+HTTPINIT / HTTPACTION)
├── x_subroutines.ino     AT-Kommunikation, LTE-Init, GSM-Zeit, DST-Berechnungen
├── x_printsubs.ino       Display-Funktionen (clearTFTScreen, displayMainScreen)
├── AirportDatabase.h     Zeitzonendatenbank (86 Flughäfen, im PROGMEM)
├── schema.md             Schaltungsschema als Mermaid-Diagramme
└── README.md             Diese Datei
```

---

## Konfiguration

### Provider / APN

In `ForEx_2_1.ino`:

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

In `ForEx_2_1.ino`:

```cpp
const char* AIRPORT_CODES[7] = {
  "ZRH",  // 0: Lokale Zeit (immer Zürich)
  "DXB",  // 1: Dubai
  "SIN",  // 2: Singapore
  "IAD",  // 3: Washington DC
  "SYD",  // 4: Sydney
  "BLR",  // 5: Bangalore
  "SFO"   // 6: San Francisco
};
```

Index 0 ist immer die Heimatzone (ZRH). Die übrigen sechs können frei aus `AirportDatabase.h` gewählt werden. DST wird automatisch berechnet (EU, US, AU, NZ).

---

## Funktionsweise

### Startup-Ablauf

```
1. TFT initialisieren
2. BK-7670 initialisieren (AT, APN, PDP-Kontext)
3. Zeitzonen aus AirportDatabase.h laden (kein Datenvolumen)
4. Startzeit aus der Moduluhr (AT+CCLK?, bei der Netzanmeldung per NITZ gestellt)
5. Wechselkurse per HTTPS/LTE abrufen (bis 3 Versuche) und dabei
   die Uhr nach dem HTTP-Date-Header genau stellen
6. Display rendern, Watchdog starten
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

---

## Diagnose

Der serielle Port läuft **immer** mit **115200 Baud** – auch im
Produktionsbetrieb. Boot-Grund, Init-Schritte, Kursabruf und ein
Minutentakt werden grundsätzlich ausgegeben. Ohne diese Grundausgabe
liess sich ein Fehlerfall am Gerät nicht nachvollziehen.

Typischer Start (Sollzustand):

```
===== ForEx v2.1 =====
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
