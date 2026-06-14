# ShowBuzzer

**Arduino Uno Quiz-Buzzer-System für Fernsehproduktionen und Live-Events**

Ein vollständiges Buzzer-System für drei Spieler mit Prioritätssperre,
MIDI-Ausgang, Reaktionszeitmessung und 16×2 LCD-Anzeige.
Entwickelt für den professionellen Einsatz in TV-Sendungen, Bühnenquizzen
und Live-Events — einfach, robust, direkt einsetzbar.

```
Spieler 1 ──┐
Spieler 2 ──┼──► Arduino Uno ──► MIDI-OUT ──► Lichtkonsole / Soundtrigger
Spieler 3 ──┘         │
                   LCD-Display
                 (Gewinner + Zeit)
```

---

## Features

- **Prioritätssperre** — der erste Buzzer sperrt sofort alle anderen aus
- **Reaktionszeitmessung** — Zeit von Freigabe bis Buzzer-Druck, angezeigt auf LCD (z. B. `2.34s`)
- **MIDI-Ausgang** — jeder Buzzer sendet eine eigene MIDI-Note; Licht, Sound und Grafik können direkt getriggert werden
- **3 Bedienpult-Taster** — FREIGEBEN, SPERREN, MIDI-TEST
- **LCD-Statusanzeige** — zeigt Spielstatus, Gewinner und Reaktionszeit
- **MIDI-Test-Modus** — sendet alle drei Noten nacheinander zum Testen der MIDI-Kette
- **Nicht-blockierendes MIDI-Note-Off** — Hauptschleife läuft unterbrechungsfrei
- **Hardware-Entprellung** (Software, 20 ms) für alle 6 Eingänge
- **Läuft auf Arduino Uno** — keine externe Hardware außer LCD, Tastern und MIDI-Buchse

---

## Hardware

| Bauteil | Menge | Hinweis |
|---------|-------|---------|
| Arduino Uno (oder Clone) | 1 | ATmega328P, 16 MHz |
| 16×2 LCD mit I²C-Modul | 1 | PCF8574-basiert, Adresse 0x27 oder 0x3F |
| Buzzer-Taster (Spieler) | 3 | z. B. 60 mm beleuchtete Arcade-Taster |
| Operator-Taster (Bedienpult) | 3 | FREIGEBEN / SPERREN / TEST |
| DIN-5 Buchse (180°) | 1 | Standard MIDI-OUT |
| Widerstand 220 Ω | 2 | MIDI-Schaltung |
| Kabel, Breadboard / Lochraster | — | |

**Geschätzte Materialkosten:** ca. 25–40 €

---

## Voraussetzungen (Software)

- **Arduino IDE 2.x** (oder 1.8.x)
- Bibliothek **LiquidCrystal_I2C** installieren:
  `Tools → Bibliotheken verwalten → "LiquidCrystal I2C" → installieren`
  (von Frank de Brabander / johnrickman)
- **SoftwareSerial** ist in der Arduino IDE bereits enthalten

---

## Installation

```bash
git clone https://github.com/MarcusMa-dotcom/ShowBuzzer.git
```

1. Ordner `ShowBuzzer/ShowBuzzer/` in Arduino IDE öffnen
2. Board `Arduino Uno` wählen, COM-Port setzen
3. Sketch hochladen (`→`)

---

## Schnellstart

### 1. Hardware verkabeln

Vollständiger Schaltplan: [docs/WIRING.md](docs/WIRING.md)

Kurzübersicht:

| Signal           | Arduino Pin | Anschluss            |
|------------------|-------------|----------------------|
| Buzzer Spieler 1 | Pin 2       | → GND                |
| Buzzer Spieler 2 | Pin 3       | → GND                |
| Buzzer Spieler 3 | Pin 4       | → GND                |
| Taster FREIGEBEN | Pin 5       | → GND                |
| Taster SPERREN   | Pin 6       | → GND                |
| Taster MIDI-TEST | Pin 7       | → GND                |
| MIDI TX          | Pin 11      | → 220 Ω → DIN-5 Pin 5 |
| +5V              | 5V          | → 220 Ω → DIN-5 Pin 4 |
| GND              | GND         | → DIN-5 Pin 2        |
| LCD SDA          | A4          | I²C SDA              |
| LCD SCL          | A5          | I²C SCL              |

### 2. Sketch hochladen und testen

1. Arduino Uno anschließen → Sketch hochladen
2. LCD zeigt `ShowBuzzer v1 / Ready...`
3. Danach: `GESPERRT / Bitte warten...`

### 3. Ablauf einer Runde

```
Operator drückt FREIGEBEN
        │
        ▼
   LCD: "BEREIT! / Drueck Buzzer!"
   Timer startet
        │
   Spieler drückt Buzzer
        │
        ▼
   LCD: ">> BUZZER 2 ! << / Zeit:  1.87s"
   MIDI Note-On gesendet (Note 62 für Spieler 2)
   Andere Buzzer gesperrt
        │
   Operator drückt FREIGEBEN → neue Runde
   Operator drückt SPERREN   → Pause
```

---

## LCD-Anzeige

### Zustand: GESPERRT

```
┌────────────────┐
│   GESPERRT     │
│Bitte warten... │
└────────────────┘
```

### Zustand: BEREIT

```
┌────────────────┐
│    BEREIT!     │
│Drueck Buzzer!  │
└────────────────┘
```

### Zustand: BUZZER GEDRÜCKT (Spieler 2, 1.87 Sekunden)

```
┌────────────────┐
│>> BUZZER 2 ! <<│
│Zeit:  1.87s    │
└────────────────┘
```

---

## MIDI-Konfiguration

### Noten und Kanal (Standard)

| Ereignis       | MIDI-Note | Ton  | Kanal |
|----------------|-----------|------|-------|
| Buzzer 1       | 60        | C4   | 1     |
| Buzzer 2       | 62        | D4   | 1     |
| Buzzer 3       | 64        | E4   | 1     |

Note-On wird beim Drücken gesendet, Note-Off automatisch nach 200 ms.

### Anpassen in `ShowBuzzer.ino`

```cpp
// Andere Noten verwenden:
const uint8_t BUZZER_NOTE[4] = { 0, 36, 38, 40 }; // C2, D2, E2

// Anderen Kanal verwenden:
#define MIDI_CHANNEL    2

// Längere Note-On-Dauer:
#define MIDI_NOTE_DUR   500  // ms
```

### MIDI-Test-Modus

Operator drückt **MIDI-TEST**:
- LCD zeigt `MIDI-TEST... / Buz 1 > 2 > 3`
- Note 60, dann 62, dann 64 werden mit 200 ms Abstand gesendet
- Ideal zum Prüfen der MIDI-Kette vor der Sendung

---

## Broadcast-Integration

### Anschluss an Lichtkonsole

```
Arduino Pin 11 → DIN-5 MIDI-OUT → MIDI-USB-Interface → USB → Lichtkonsole
```

Empfohlene MIDI-USB-Interfaces:
- Roland UM-ONE mk2
- Miditech i2o Express
- Kenton USB MIDI Host (für Konsolen ohne USB-MIDI-Treiber)

In der Lichtsoftware:
- **grandMA3 / MA2:** Macro → MIDI Input → Note On, Kanal 1, Note 60/62/64
- **ETC Eos:** Learn → MIDI → Note On Trigger
- **QLC+:** Virtual Console → MIDI-Eingang konfigurieren

### Anschluss an Soundsystem / Playback

- MIDI-Note triggert Stinger-Sound, Jingle, oder Videoplayback
- Kompatibel mit: Ableton Live, QLab (macOS), Reaper, usw.
- QLab-Einstellung: MIDI Trigger → Note On, Kanal 1, Note 60 → Cue starten

### Anschluss an Grafiksystem (CG / Virtual Sets)

Grafiksysteme wie Vizrt, Ross Xpression, Brainstorm können MIDI-Eingänge
verarbeiten und Overlays, Einblendungen oder Namensunterschriften steuern.

---

## Zustandsdiagramm

```
              ┌─────────┐
    Start ───►│ LOCKED  │◄─── Taster SPERREN
              └────┬────┘
                   │ Taster FREIGEBEN
                   ▼
              ┌─────────┐
              │  READY  │
              │ (Timer  │
              │ läuft)  │
              └────┬────┘
                   │ Buzzer 1, 2 oder 3 gedrückt
                   ▼
              ┌─────────┐
              │ BUZZED  │
              │ (Gewinn-│
              │ er + t) │
              └────┬────┘
                   │ Taster FREIGEBEN ─► READY
                   │ Taster SPERREN   ─► LOCKED
```

---

## Konfigurationsübersicht

Alle anpassbaren Parameter befinden sich am Anfang von `ShowBuzzer.ino`:

```cpp
// Pins
#define PIN_BUZ1        2
#define PIN_BUZ2        3
#define PIN_BUZ3        4
#define PIN_BTN_RELEASE 5
#define PIN_BTN_LOCK    6
#define PIN_BTN_TEST    7
#define PIN_MIDI_TX     11

// MIDI
#define MIDI_CHANNEL    1
#define MIDI_VELOCITY   127
#define MIDI_NOTE_DUR   200  // ms
const uint8_t BUZZER_NOTE[4] = { 0, 60, 62, 64 };

// LCD
#define LCD_I2C_ADDR    0x27  // alternativ 0x3F
#define DEBOUNCE_MS     20
```

---

## Troubleshooting

| Problem | Lösung |
|---------|--------|
| LCD bleibt leer | I²C-Adresse prüfen: `0x27` oder `0x3F` in `#define LCD_I2C_ADDR` ändern |
| Kein MIDI-Signal | Schaltung prüfen: 220 Ω Widerstände, DIN-5 Pin 4 & 5 |
| Buzzer prellt | `DEBOUNCE_MS` erhöhen (z. B. auf 30) |
| Reaktionszeit immer 0 | `enterReady()` aufgerufen? FREIGEBEN-Taster testen |
| Buzzer reagiert nicht | INPUT_PULLUP aktiv? Pin gegen GND kurzschließen testen |

---

## Lizenz

MIT License — frei für private und kommerzielle Verwendung.

---

## Entwickelt von

Marcus Mathy — Broadcast Engineer  
Projekt-Motivation: Einfache, robuste Spieletechnik für TV-Produktionen,
die mit Standard-Arduino-Hardware und handelsüblichen MIDI-Geräten funktioniert.
