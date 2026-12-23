# ForEx 2.2.1 – Schaltungsschema

Hardware ForEx 2.x: ESP8266 (ESP-12), ST7735-TFT und BK-7670-LTE-Modul
(AND Global, intern SIMCom A7670E). Gegenüber 1.x entfallen BMP180, LiPo
und Ladeschaltung; GPIO 4 und GPIO 5 sind jetzt die UART zum LTE-Modul.

**Vollständiger Schaltplan:** [Cirquit/Forex_2_cirquit.pdf](../Cirquit/Forex_2_cirquit.pdf)
([SVG](../Cirquit/Forex_2_cirquit.svg), erzeugt mit `tools/schematic/gen_schematic.py`).

---

## 1. Übersichtsplan

```mermaid
graph TD
    PWR["5 V USB / Netzteil"] --> DCDC["DC/DC 5 V → 3,3 V"]
    PWR -->|5 V| LTE
    DCDC -->|3,3 V| ESP
    DCDC -->|3,3 V| TFT

    subgraph ESP["ESP8266 (ESP-12)"]
        G0["GPIO 0  – PWM Hintergrundbeleuchtung"]
        G2["GPIO 2  – TFT DC"]
        G4["GPIO 4  – LTE RX ← Modul TX"]
        G5["GPIO 5  – LTE TX → Modul RX"]
        G12["GPIO 12 – TFT Reset"]
        G13["GPIO 13 – SPI MOSI"]
        G14["GPIO 14 – SPI CLK"]
        G15["GPIO 15 – TFT CS"]
        A0["ADC     – Helligkeit"]
    end

    subgraph TFT["ST7735 TFT 1,8 Zoll (160×128 px)"]
        TSPI["CS · DC · RST · SDA · SCK"]
        TLED["LED+ / LED–"]
    end

    subgraph LTE["BK-7670 LTE-Modul (SIMCom A7670E)"]
        LUART["TXD / RXD"]
    end

    G2 & G12 & G13 & G14 & G15 --> TSPI
    G0 -->|"470 Ω → PNP"| TLED
    G4 ---|19200 Bd| LUART
    G5 --- LUART
    A0 --- LDR["LDR + 500k-Trimmer"]

    LTE -->|HTTPS| INET["api.exchangerate-api.com"]
    SMS["SMS an die SIM"] -->|Weltuhren umstellen| LTE
```

---

## 2. UART – ESP8266 ↔ BK-7670

```mermaid
graph LR
    ESP["ESP8266"] -->|GPIO 5  TX → RXD| MOD["BK-7670"]
    MOD            -->|TXD → RX  GPIO 4| ESP
```

- SoftwareSerial auf GPIO 4 (RX) und GPIO 5 (TX), **19200 Baud**, 256-Byte-Empfangspuffer.
- Die Leitungen sind direkt verbunden, ohne Pegelwandler – das funktioniert im Gerät.
- Das Modul hängt direkt an 5 V, nicht am 3,3-V-Wandler: Beim Senden zieht es
  Stromspitzen bis etwa 2 A.
- Die Hardware-UART (GPIO 1/3) bleibt für Programmierung und Diagnose am
  FTDI-Stecker frei (115200 Baud).

---

## 3. SPI – ESP8266 ↔ ST7735

```mermaid
graph LR
    ESP2["ESP8266"] -->|MOSI – GPIO 13| TFT["ST7735"]
    ESP2            -->|CLK  – GPIO 14| TFT
    ESP2            -->|CS   – GPIO 15| TFT
    ESP2            -->|DC   – GPIO 2 | TFT
    ESP2            -->|RST  – GPIO 12| TFT
```

GPIO 15 hat zusätzlich 10 kΩ nach GND (Boot-Modus des ESP8266). Die
SD-Karten-Pins 11–14 der TFT-Platine bleiben frei.

---

## 4. Helligkeit

- **Messung:** 500k-Trimmer von 3,3 V und LDR nach GND bilden einen
  Spannungsteiler am ADC. Hell ≈ 400, dunkel = 1023 (`LDR_HELL`, `LDR_DUNKEL`).
- **Ansteuerung:** GPIO 0 schaltet über 470 Ω einen PNP-Transistor in der
  Leitung LED+. PWM 0 = hellstes, 253 = dunkelstes Display (`PWM_HELL`,
  `PWM_DUNKEL`). GPIO 0 hat 10 kΩ nach 3,3 V und ist zugleich der
  Prog-Pin des FTDI-Steckers.
- Gelesen wird alle 200 ms; `analogWrite()` nur bei einer Änderung.

---

## 5. Software-Ablauf

```mermaid
flowchart TD
    START([Start / Reset]) --> INIT_TFT[TFT initialisieren]
    INIT_TFT --> EEP[Weltuhr-Belegung aus EEPROM\nsonst Standardwerte]
    EEP --> INIT_LTE[LTE-Modul initialisieren\nSIM-PIN, APN, PDP-Kontext]
    INIT_LTE --> OK{Init\nerfolgreich?}
    OK -- Nein --> RESET1([Neustart nach 15 s])
    OK -- Ja --> TZ[Zeitzonen laden\nAirportDatabase.h + DstRules.h]
    TZ --> MODTIME[Startzeit aus der Moduluhr\nAT+CCLK? – bei Netzanmeldung per NITZ gestellt]
    MODTIME --> FX[Wechselkurse abrufen\nbis 3 Versuche]
    FX --> HTTPDATE[Uhr genau stellen\nnach dem HTTP-Date-Header]
    HTTPDATE --> DISP[Display rendern\nWatchdog starten 180 s]

    DISP --> LOOP([Hauptschleife])
    LOOP --> HELL[alle 200 ms: Helligkeit]
    LOOP --> SMS[alle 30 s: SIM-Speicher abfragen\nSMS auswerten, EEPROM, löschen]
    LOOP --> MIN{Neue Minute?}
    MIN -- Ja --> SHOW[Display aktualisieren\nSommer-/Winterzeit prüfen]
    SHOW --> H6{volle Stunde\n0/6/12/18 Uhr?}
    H6 -- Ja --> RESYNC[Moduluhr nur nutzen, wenn die\nletzte HTTP-Zeit > 26 h alt ist]
    SHOW --> RETRY{Noch keine Kurse?}
    RETRY -- Ja --> FXR[alle 15 min nachholen\nhöchstens 8 Versuche]
    SHOW --> H17{17:00 Uhr?}
    H17 -- Ja --> FX2[Kurse laden + Uhr stellen\nRetry nach 30 s, dann LTE-Reinit]

    LOOP -. Watchdog 180 s ohne Minutenwechsel .-> RESET2([ESP8266 Neustart])
```

Die SMS-Einrichtung im Modem läuft erst in der Hauptschleife, nach dem
ersten Kursabruf – direkt davor störte sie die HTTP-Antwort.

---

## 6. Display-Layout

```mermaid
block-beta
    columns 1
    block:ROW0["Zeile 0 – Lokale Zeit & Datum (gross, fett, weiss)"]
        LOCAL["ZRH  HH:MM  DD MMM"]
    end
    block:ROW1["Zeile 1 – Weltuhren 1 (gelb)"]
        WC1["DXB  HH:MM"] WC2["SIN  HH:MM"] WC3["IAD  HH:MM"]
    end
    block:ROW2["Zeile 2 – Weltuhren 2 (gelb)"]
        WC4["SYD  HH:MM"] WC5["BLR  HH:MM"] WC6["SFO  HH:MM"]
    end
    block:ROW3["Zeile 3 – Wechselkurse (grün), CHF pro Einheit"]
        FX1["USD x.xxxx"] FX2["EUR x.xxxx"] FX3["GBP x.xxxx"]
    end
```

Die Weltuhren sind die Standardwerte aus `DEFAULT_AIRPORT_CODES` und lassen
sich per SMS umstellen. Nach einer SMS ersetzt eine zweizeilige Meldung
vorübergehend die Kurszeile (Bestätigung 5 s, Fehler 20 s).

---

## 7. Pin-Übersicht

| GPIO | Richtung | Funktion | Bauteil |
|------|----------|----------|---------|
| 0 | Ausgang | PWM Hintergrundbeleuchtung, Prog-Pin | PNP → TFT LED+ |
| 1 / 3 | – | Hardware-UART, Diagnose 115200 Bd | FTDI-Stecker |
| 2 | Ausgang | TFT Data/Command | ST7735 DC |
| 4 | **Eingang** | UART RX ← Modul TX | BK-7670 TXD |
| 5 | **Ausgang** | UART TX → Modul RX | BK-7670 RXD |
| 12 | Ausgang | TFT Reset | ST7735 RST |
| 13 | Ausgang | SPI MOSI | ST7735 SDA |
| 14 | Ausgang | SPI CLK | ST7735 SCK |
| 15 | Ausgang | TFT Chip-Select (10 kΩ nach GND) | ST7735 CS |
| ADC | Eingang | Helligkeit | LDR / 500k-Trimmer |

---

## 8. Provider-Konfiguration

Der APN wird als Konstante in `ForEx_2_2_1.ino` gewählt:

```cpp
#define ACTIVE_PROVIDER  0   // 0 = M-Budget Mobile, 1 = Digital Republic
```

| `ACTIVE_PROVIDER` | Provider | Netz | APN |
|:-----------------:|----------|------|-----|
| `0` | M-Budget Mobile | Swisscom | `gprs.swisscom.ch` |
| `1` | Digital Republic | Salt | `internet` |

Die SIM-PIN steht in der lokalen `Credentials.h` (nicht auf GitHub).

---

## 9. Datenvolumen

| Vorgang | Methode | Volumen |
|---------|---------|:-------:|
| Wechselkurse | HTTPS GET api.exchangerate-api.com | ~7 KB |
| Uhr stellen | HTTP-Date-Header derselben Antwort | 0 Byte zusätzlich |
| Startzeit / Notbehelf | Moduluhr (AT+CCLK?, NITZ) | 0 Byte |
| Weltuhren umstellen | eingehende SMS | 0 Byte |
| **Normalbetrieb** | ein Abruf täglich um 17:00 | **~7 KB/Tag, ~210 KB/Monat** |

Jeder Neustart des ESP löst einen zusätzlichen Kursabruf aus. Schlägt der
Abruf fehl, sind die Nachholversuche auf 8 pro Tag begrenzt, weil die
Prepaid-SIM nur wenige MB im Monat frei hat.
