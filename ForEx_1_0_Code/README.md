# ForEx 1.0 – Originalversion (2016)

Die erste Version des ForEx Display, wie sie 2016 auf
[Hackaday](https://hackaday.io/project/11081-forex-display) veröffentlicht
und beim Hackaday Prize 2016 eingereicht wurde (Stand der letzten Änderung
im Juni 2017).

> **Nur noch historisch:** Diese Version läuft heute nicht mehr. fixer.io
> verlangt inzwischen einen API-Schlüssel, und die übrigen kostenlosen
> Dienste haben ihre Schnittstellen geändert. Die Anpassungen der Jahre
> danach sind nicht im Repository dokumentiert. Die Nachfolger sind
> [ForEx 1.1](../ForEx_1_1) (WLAN) und [ForEx 2.x](../ForEx_2_2_1) (LTE).

---

## Funktionen

- Lokale Uhrzeit und Datum, sechs Weltuhren, drei Wechselkurse
- Zeit per **NTP** (`0.ch.pool.ntp.org`) über WLAN, zwei WLANs als Fallback
- Zeitzonen werden **online** ermittelt: Stadtname → Koordinaten
  (openweathermap.org) → UTC-Abweichung inkl. Sommerzeit (timezonedb.com,
  bis 2017 worldweatheronline.com)
- Wechselkurse von **fixer.io**, je Währung ein Abruf
- Aktualisierung von Zeitzonen, Zeit und Kursen **jede Stunde**
- **Weboberfläche** auf Port 80: Stadt, Flughafenkürzel der sechsten
  Weltuhr und die dritte Währung lassen sich im Browser ändern
- Software-Watchdog (60 s), Helligkeit über LDR an A0
- `screenTest`: zeichnet farbige Rahmen, um den sichtbaren Bereich des
  Displays im Gehäuse zu prüfen

---

## Hardware

| Bauteil | Bemerkung |
|---------|-----------|
| ESP8266 (ESP-12E) | Arduino-IDE |
| ST7735 TFT 1,8" | 160 × 128 px, SPI |
| DC/DC 5 V → 3,3 V | AMS1117 |
| LiPo 370 mAh + Lader TP4056 | optional, Betrieb ohne Netzteil, braucht einen Schalter |
| LDR | Helligkeit an A0 |

Schaltplan: [Cirquit/Forex_cirquit.pdf](../Cirquit/Forex_cirquit.pdf)
(Stand 1.x mit Akku und BMP180).

| GPIO | Funktion |
|:----:|----------|
| 2 | TFT DC |
| 4 | PWM Hintergrundbeleuchtung (`ledPin`) |
| 12 | TFT Reset |
| 13 / 14 | SPI MOSI / CLK |
| 15 | TFT CS |
| A0 | LDR |

> Im Code dieser Version liegt die Hintergrundbeleuchtung auf **GPIO 4**;
> der Schaltplan und ab 1.1 der Code verwenden GPIO 0.

---

## Konfiguration

Alle Einstellungen stehen direkt in `ForEx_1_0.ino`:

- `ssid1` / `password1`, optional `ssid2` / `password2`
- `TZapi` – API-Schlüssel für timezonedb.com (der Kommentar im Code nennt
  noch worldweatheronline)
- `OPWMapi` – API-Schlüssel für openweathermap.org
- in `setup()`: `location[]` (Stadt, Land) und `airCode[]` der Weltuhren,
  `fxSym[]` der Währungen; Index 0 ist jeweils der Heimatort bzw. die
  Basiswährung

## Dateien

```
ForEx_1_0_Code/
├── ForEx_1_0.ino        Konfiguration, setup(), loop(), Weboberfläche, Watchdog
├── X_InternetInfo.ino   Abfragen openweathermap, timezonedb, fixer.io
├── x_subroutines.ino    NTP
└── x_printsubs.ino      Display und HTML-Seite
```

## Bibliotheken

ESP8266-Core, `TimeLib`, `Adafruit_GFX`, `Adafruit_ST7735`, `TextFinder`,
`Ticker`.
