# ForEx 1.1 – überarbeitete WLAN-Version

Komplett überarbeitete Fassung von [ForEx 1.0](../ForEx_1_0_Code) für
ESP8266 und ST7735-Display, entstanden nach der Abschaltung des UMTS-Netzes.
Zeitzonen und Sommerzeitregeln stecken jetzt in einer lokalen
Flughafen-Datenbank statt in Online-Diensten; die Weboberfläche ist entfallen.
Nachfolger ist [ForEx 2.1](../ForEx_2_1) mit LTE-Modul statt WLAN.

## Features

- **Aktuelle Uhrzeit und Datum** (lokale Zeitzone)
- **Weltuhren**: Zeigt die Zeit in 6 verschiedenen Städten
- **Wechselkurse**: CHF zu USD, EUR, GBP
- **Automatisches DST**: Korrekte Daylight Saving Time Berechnung für EU, US, Australien und Neuseeland
- **Minimale Updates**: Nur beim Start und einmal täglich um Mitternacht
- **Einfache Konfiguration**: Nur Airport-Codes ändern!

## Konfiguration

### Städte ändern

Die Konfiguration ist sehr einfach! Öffne `ForEx_1_1.ino` und ändere nur die Airport-Codes im Konfigurations-Bereich:

```cpp
// ============================================
// KONFIGURATION: Nur Airport-Codes ändern!
// ============================================
const char* AIRPORT_CODES[7] = {
  "ZRH",  // 0: Lokale Zeit (Zürich, Schweiz)
  "DXB",  // 1: Dubai, VAE
  "SIN",  // 2: Singapore
  "IAD",  // 3: Washington DC, USA
  "SYD",  // 4: Sydney, Australien
  "BLR",  // 5: Bangalore, Indien
  "SFO"   // 6: San Francisco, USA
};
// ============================================
```

**Wichtig**: Der erste Code (Index 0) ist deine lokale Zeitzone!

### Unterstützte Airport-Codes

Die Airport-Datenbank (`AirportDatabase.h`) enthält 86 Flughäfen:

#### Europa
ZRH, GVA, LHR, CDG, FRA, AMS, MAD, BCN, FCO, MXP, VIE, CPH, OSL, ARN, HEL, IST, ATH, PRG, WAW

#### Naher Osten
DXB, DOH, AUH, CAI, TLV, RUH, JED

#### Asien-Pazifik
SIN, HKG, BKK, ICN, NRT, HND, PEK, PVG, DEL, BOM, BLR, KUL, CGK, MNL, TPE

#### Australien & Neuseeland
SYD, MEL, BNE, PER, AKL, CHC, ADL

#### Nord- & Mittelamerika
JFK, EWR, LGA, IAD, DCA, BOS, ORD, DFW, IAH, DEN, LAX, SFO, SEA, PDX, LAS, PHX, MIA, ATL, YYZ, YVR, YUL, MEX

#### Südamerika
GRU, GIG, EZE, SCL, LIM, BOG

#### Afrika
JNB, CPT, NBO, ADD, LOS, ALG, TUN, CMN

### Wechselkurse ändern

In `ForEx_1_1.ino` findest du:

```cpp
// Wechselkurs-Daten
String fxSym[4] = {"CHF", "USD", "EUR", "GBP"};
```

Ändere die Währungscodes nach Bedarf. Der erste Code (Index 0) ist die Basis-Währung.

## Hardware

- **ESP8266** (ESP-12)
- **ST7735 TFT Display** (160 × 128 Pixel)
- **LDR** an A0 für die Helligkeit, PNP-Transistor für die Hintergrundbeleuchtung
- **BMP180** an I²C (SDA GPIO 4, SCL GPIO 5): wird initialisiert, die
  Messwerte werden aber nicht angezeigt
- Stromversorgung wie 1.0 mit LiPo, Lader und DC/DC-Wandler

Schaltplan: [Cirquit/Forex_cirquit.pdf](../Cirquit/Forex_cirquit.pdf)

### Pin-Belegung

```
TFT_CS  = GPIO 15
TFT_DC  = GPIO 2
TFT_RST = GPIO 12
SPI     = GPIO 13 (MOSI), GPIO 14 (CLK)
LED     = GPIO 0 (PWM Hintergrundbeleuchtung)
I2C     = GPIO 4 (SDA), GPIO 5 (SCL) – BMP180
A0      = Helligkeit (LDR)
```

## Installation

1. Öffne `ForEx_1_1.ino` in der Arduino IDE
2. Erstelle eine Datei `Credentials.h` mit deinen WiFi-Zugangsdaten:

```cpp
// Credentials.h
const char* ssid1 = "DeinWiFiName";
const char* password1 = "DeinWiFiPasswort";
const char* ssid2 = "AlternativesWiFi";  // Optional
const char* password2 = "AlternativesPasswort";  // Optional
```

   `DEBUG true` (Standard) verbindet zuerst mit `ssid1`, `DEBUG false`
   mit `ssid2`; scheitert die Verbindung, wird gewechselt. Mit `DEBUG`
   laufen Ausgaben über die serielle Schnittstelle mit 9600 Baud.
3. Wähle die Airport-Codes wie oben beschrieben
4. Kompiliere und lade das Programm auf den ESP8266 hoch

## Bibliotheken

Folgende Bibliotheken werden benötigt:

- `TimeLib` by Michael Margolis
- `ESP8266WiFi` (im ESP8266 Board Package enthalten)
- `Adafruit_GFX` by Adafruit
- `Adafruit_ST7735` by Adafruit
- `SFE_BMP180` by Sparkfun
- `Streaming`

## Wie es funktioniert

### Beim Start
1. Verbindung mit WiFi
2. Laden der Timezone-Daten aus der Airport-Datenbank
3. NTP-Zeit synchronisieren
4. Wechselkurse von api.frankfurter.app laden (HTTPS, Basis EUR)
5. Display aktualisieren

### Im Betrieb
- Display wird jede Minute aktualisiert
- Um Mitternacht (00:00): Automatische Aktualisierung von NTP-Zeit und Wechselkursen
- Helligkeit: A0-Wert direkt als PWM-Wert auf GPIO 0 (max. 1010)
- Watchdog: 60 s ohne Durchlauf der Hauptschleife → Neustart

### DST-Berechnung
Das Programm berechnet Daylight Saving Time automatisch basierend auf den regionalen Regeln:

- **EU**: Letzter Sonntag März bis letzter Sonntag Oktober
- **US/Kanada**: Zweiter Sonntag März bis erster Sonntag November
- **Australien**: Erster Sonntag Oktober bis erster Sonntag April
- **Neuseeland**: Letzter Sonntag September bis erster Sonntag April
- Viele Länder haben **kein DST** (z.B. Dubai, Singapore, Bangalore)

> **Bekannter Fehler, behoben in [ForEx 2.2.1](../ForEx_2_2_1):** Die
> Umsetzung dieser Regeln beginnt die US-Sommerzeit eine Woche zu spät, die
> australische immer am 1. Oktober und die neuseeländische 3–4 Tage zu spät;
> für US/AU/NZ gilt ausserdem der UTC-Kalendertag statt der Ortszeit.

## Fehlerbehebung

### Airport-Code nicht gefunden
Wenn ein Airport-Code nicht in der Datenbank gefunden wird:
- Der Display zeigt "ERROR: XXX not found!"
- Der Airport wird mit UTC (Zeitzone 0) als Fallback verwendet
- Füge den Airport-Code in `AirportDatabase.h` hinzu

### Neue Airport-Codes hinzufügen
Bearbeite `AirportDatabase.h` und füge einen Eintrag hinzu:

```cpp
{"XXX", stdOffset, dstOffset, dstType},
```

Wobei:
- `XXX` = 3-Buchstaben IATA Code
- `stdOffset` = Standard UTC Offset in Sekunden (z.B. 3600 für UTC+1)
- `dstOffset` = DST UTC Offset in Sekunden (z.B. 7200 für UTC+2)
- `dstType` = 0 (kein DST), 1 (EU), 2 (US), 3 (AU), 4 (NZ)

Beispiel für Berlin (UTC+1/+2, EU DST):
```cpp
{"TXL", 3600, 7200, 1},  // Berlin Tegel
```

## Änderungen gegenüber 1.0

1. **Keine Wetter-API mehr** für Timezone-Daten
2. **Keine TimezoneDB-API** mehr nötig
3. **Kein Web-Interface** (weniger Code, mehr RAM)
4. **Lokale DST-Berechnung** (schnell und zuverlässig)
5. **Einfache Konfiguration** (nur Airport-Codes)
6. **Seltener Updates** (nur beim Start und täglich)
7. **Airport-Datenbank im PROGMEM** (spart RAM)

## Lizenz

CC BY-SA 3.0, siehe [Haupt-README](../README.md#license).
