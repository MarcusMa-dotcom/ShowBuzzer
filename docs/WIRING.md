# Schaltplan — ShowBuzzer

## Übersicht: Pinbelegung Arduino Uno

| Funktion          | Arduino Pin | Anschluss        |
|-------------------|-------------|------------------|
| Buzzer Spieler 1  | Pin 2       | gegen GND        |
| Buzzer Spieler 2  | Pin 3       | gegen GND        |
| Buzzer Spieler 3  | Pin 4       | gegen GND        |
| Taster FREIGEBEN  | Pin 5       | gegen GND        |
| Taster SPERREN    | Pin 6       | gegen GND        |
| Taster MIDI-TEST  | Pin 7       | gegen GND        |
| MIDI TX           | Pin 11      | 220 Ω → DIN-5    |
| MIDI RX           | Pin 10      | nicht belegt     |
| LCD SDA           | A4          | I²C SDA          |
| LCD SCL           | A5          | I²C SCL          |
| LCD VCC           | 5V          | —                |
| LCD GND           | GND         | —                |

> Alle Taster und Buzzer-Knöpfe liegen zwischen dem jeweiligen Pin
> und GND. Es werden **keine externen Pull-Up-Widerstände** benötigt —
> `INPUT_PULLUP` aktiviert den internen 20–50 kΩ Pull-Up des ATmega328P.

---

## Buzzer / Taster-Schaltung

Jeder Buzzer oder Taster wird einfach zwischen Pin und GND geschaltet:

```
Arduino Pin X ──────┤ Taster/Buzzer ├────── GND
```

Interner Pull-Up sorgt für definierten HIGH-Pegel im Ruhezustand.
Wenn gedrückt: LOW (active-low Logik).

**Empfehlung für Bühnenbetrieb:**
- Bühnenbuzzer mit Kabelabschirmung (XLR oder Klinke auf Terminal) verwenden
- Kabelschirm an GND legen
- Für Kabellängen > 10 m einen externen 4,7 kΩ Pull-Up an 5V empfehlenswert

---

## MIDI-Ausgangsschaltung

Standard-MIDI-Output-Schaltung nach MIDI 1.0 Spezifikation:

```
Arduino Pin 11 (TX)
        │
       220 Ω
        │
        ├──────────────── DIN-5 Pin 5  (Data)
        
+5V ───┤
       220 Ω
        │
        └──────────────── DIN-5 Pin 4  (Data Return / +Vcc)

GND ────────────────────── DIN-5 Pin 2  (Shield / GND)
```

### DIN-5 Buchse (5-polig, 180°) — Pinout von vorne:

```
        ┌─────┐
    4 ● │     │ ● 5
        │  2  │
    3 ● │  ●  │ ● 1
        └─────┘
```

| DIN-5 Pin | Funktion        | Anschluss                  |
|-----------|-----------------|----------------------------|
| Pin 1     | —               | nicht belegt               |
| Pin 2     | Ground (Shield) | Arduino GND                |
| Pin 3     | —               | nicht belegt               |
| Pin 4     | Data Return     | +5V über 220 Ω             |
| Pin 5     | Data            | Arduino Pin 11 über 220 Ω  |

> Die zwei 220 Ω Widerstände schützen den Optokoppler im MIDI-Empfänger
> vor Überstrom und den Arduino vor Rückspannung.

### Anschluss an MIDI-Interface (USB MIDI)

Für den Anschluss an Computer/Lichtpult/Soundkonsole:
1. MIDI-Ausgang (DIN-5) → MIDI-USB-Interface (z. B. Roland UM-ONE, Miditech i2o)
2. USB-Interface an Computer/Pult
3. In der Lichtsteuersoftware (MA3, ETC Eos, QLC+) MIDI-Eingang aktivieren

---

## LCD I²C (16×2)

```
LCD-Modul        Arduino Uno
─────────        ───────────
VCC      ──────  5V
GND      ──────  GND
SDA      ──────  A4
SCL      ──────  A5
```

**I²C-Adresse ermitteln:**
Die meisten I²C-LCD-Adapter verwenden `0x27`. Falls das Display leer
bleibt, die Adresse mit dem I²C-Scanner-Sketch ermitteln:
[github.com/nickgammon/I2C_scanner](https://github.com/nickgammon/I2C_scanner)

Dann in `ShowBuzzer.ino` anpassen:
```cpp
#define LCD_I2C_ADDR    0x3F  // oder 0x20, je nach Modul
```

---

## Kompletter Aufbau (ASCII-Übersicht)

```
                        ┌──────────────────────────┐
                        │       ARDUINO UNO        │
  ┌────────────┐        │                          │
  │  Buzzer 1  ├── P2 ──┤ 2                        │
  └────────────┘        │                          │
  ┌────────────┐        │                          │
  │  Buzzer 2  ├── P3 ──┤ 3                        │
  └────────────┘        │                          │
  ┌────────────┐        │                          │
  │  Buzzer 3  ├── P4 ──┤ 4                        │
  └────────────┘        │                          │
                        │                          │
  ┌──────────────┐      │                          │
  │   FREIGEBEN  ├──────┤ 5                        │
  └──────────────┘      │                          │
  ┌──────────────┐      │                          │
  │   SPERREN    ├──────┤ 6                        │
  └──────────────┘      │                          │
  ┌──────────────┐      │                          │
  │  MIDI-TEST   ├──────┤ 7                        │
  └──────────────┘      │                          │
                        │                          │
  ┌───────────────┐     │                    11 TX ├─ 220Ω ─┐
  │  16×2 LCD     │     │                       5V ├─ 220Ω ─┤─ DIN-5
  │  (I²C Modul)  ├─────┤ A4 (SDA)             GND ├────────┘
  │               ├─────┤ A5 (SCL)                 │
  └───────────────┘     │                          │
                        └──────────────────────────┘
                          (alle GND gemeinsam verbunden)
```

---

## Materialien

| Bauteil | Menge | Hinweis |
|---------|-------|---------|
| Arduino Uno (oder Clone) | 1 | ATmega328P, 16 MHz |
| 16×2 LCD mit I²C-Modul | 1 | PCF8574-basiert, 0x27 oder 0x3F |
| Buzzer-Taster (groß, beleuchtet) | 3 | z. B. 60 mm Arcade-Taster |
| Taster (klein, Bedienpult) | 3 | für FREIGEBEN, SPERREN, TEST |
| DIN-5 Buchse (180°) | 1 | MIDI-OUT |
| Widerstand 220 Ω | 2 | für MIDI-Schaltung |
| Breadboard oder Lochraster | 1 | |
| Jumper-Kabel | diverse | |
