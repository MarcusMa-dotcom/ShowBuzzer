/*
  ShowBuzzer.ino — TV Quiz-Buzzer-System für Arduino Uno
  =======================================================

  Drei Spieler-Buzzer mit Prioritätssperre, MIDI-Ausgang und
  16×2 I²C-LCD-Anzeige. Entwickelt für Fernsehproduktionen,
  Bühnenquizze und Live-Events.

  Bibliotheken (Arduino IDE → Bibliotheken verwalten):
    ► LiquidCrystal_I2C  (Suche: "LiquidCrystal I2C")
    ► SoftwareSerial      (bereits in Arduino IDE enthalten)

  Board: Arduino Uno (ATmega328P, 16 MHz)

  ── Anschlüsse ──────────────────────────────────────────────
    Buzzer Spieler 1  →  Pin 2  (anderes Ende an GND)
    Buzzer Spieler 2  →  Pin 3
    Buzzer Spieler 3  →  Pin 4
    Taster FREIGEBEN  →  Pin 5  (anderes Ende an GND)
    Taster SPERREN    →  Pin 6
    Taster MIDI-TEST  →  Pin 7
    MIDI TX           →  Pin 11 → 220 Ω → DIN-5 Pin 5
                         +5 V   → 220 Ω → DIN-5 Pin 4
                         GND               DIN-5 Pin 2
    LCD SDA           →  A4
    LCD SCL           →  A5

  Alle Taster und Buzzer liegen zwischen Pin und GND.
  Kein externer Pull-Up nötig (INPUT_PULLUP wird verwendet).

  Detaillierter Schaltplan: docs/WIRING.md

  ── LCD-Anzeige ─────────────────────────────────────────────
    GESPERRT  »    GESPERRT     / Bitte warten...
    BEREIT    »     BEREIT!     / Drueck Buzzer!
    GEBUZZERT »  >> BUZZER 1 !<< / Zeit:  2.34s

  ── MIDI-Noten (Kanal 1) ────────────────────────────────────
    Buzzer 1  →  Note 60  (C4)
    Buzzer 2  →  Note 62  (D4)
    Buzzer 3  →  Note 64  (E4)
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// ══════════════════════════════════════════════════════════════
//  KONFIGURATION — hier alle Parameter anpassen
// ══════════════════════════════════════════════════════════════

// ── Buzzer-Pins (Spieler) ─────────────────────────────────────
#define PIN_BUZ1        2
#define PIN_BUZ2        3
#define PIN_BUZ3        4

// ── Operator-Taster ───────────────────────────────────────────
#define PIN_BTN_RELEASE 5   // Spiel freigeben (neue Runde)
#define PIN_BTN_LOCK    6   // Spiel sperren
#define PIN_BTN_TEST    7   // MIDI-Test-Signal senden

// ── MIDI ──────────────────────────────────────────────────────
#define PIN_MIDI_TX     11  // TX → 220 Ω → DIN-5 Pin 5
#define PIN_MIDI_RX     10  // RX unbenutzt; SoftwareSerial benötigt beide
#define MIDI_CHANNEL    1   // MIDI-Kanal 1–16
#define MIDI_VELOCITY   127 // Anschlagstärke (0–127)
#define MIDI_NOTE_DUR   200 // Note-On-Dauer in ms (dann automatisch Note-Off)

// MIDI-Noten je Buzzer: Index 1–3 (Index 0 unbenutzt)
const uint8_t BUZZER_NOTE[4] = { 0, 60, 62, 64 };

// ── LCD ───────────────────────────────────────────────────────
// I²C-Adresse: meist 0x27, manchmal 0x3F — ggf. anpassen
// I²C-Scanner-Sketch: github.com/nickgammon/I2C_scanner
#define LCD_I2C_ADDR    0x27
#define LCD_COLS        16
#define LCD_ROWS        2

// ── Entprellzeit ──────────────────────────────────────────────
#define DEBOUNCE_MS     20

// ══════════════════════════════════════════════════════════════
//  OBJEKTE
// ══════════════════════════════════════════════════════════════

LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
SoftwareSerial    midiOut(PIN_MIDI_RX, PIN_MIDI_TX);

// ══════════════════════════════════════════════════════════════
//  SPIELZUSTAND
// ══════════════════════════════════════════════════════════════

enum GameState : uint8_t { LOCKED, READY, BUZZED };
GameState gameState = LOCKED;

uint8_t  winner    = 0;     // Gewinner-Buzzer (1–3), 0 = noch keiner
float    reactionS = 0.0f;  // Reaktionszeit in Sekunden

unsigned long releaseMs = 0; // millis() beim Übergang in READY
unsigned long buzzMs    = 0; // millis() beim Buzzer-Druck

// ══════════════════════════════════════════════════════════════
//  MIDI NOTE-OFF (nicht-blockierend)
// ══════════════════════════════════════════════════════════════

bool          midiActive  = false;
uint8_t       midiCurNote = 0;
unsigned long midiOffMs   = 0;

// ══════════════════════════════════════════════════════════════
//  ENTPRELLUNG
// ══════════════════════════════════════════════════════════════

static const uint8_t NUM_INPUTS = 6;
static const uint8_t INPUT_PINS[NUM_INPUTS] = {
    PIN_BUZ1, PIN_BUZ2, PIN_BUZ3,
    PIN_BTN_RELEASE, PIN_BTN_LOCK, PIN_BTN_TEST
};

enum InputIdx : uint8_t {
    BUZ1 = 0, BUZ2 = 1, BUZ3 = 2,
    RELEASE = 3, LOCK_BTN = 4, TEST_BTN = 5
};

bool          rawLast   [NUM_INPUTS] = {};
bool          stableVal [NUM_INPUTS] = {};
bool          prevStable[NUM_INPUTS] = {};
unsigned long debounceAt[NUM_INPUTS] = {};

// Muss am Anfang jedes loop()-Durchlaufs aufgerufen werden
void updateDebounce() {
    unsigned long now = millis();
    for (uint8_t i = 0; i < NUM_INPUTS; i++) {
        bool raw = (digitalRead(INPUT_PINS[i]) == LOW); // INPUT_PULLUP: LOW = gedrückt
        if (raw != rawLast[i]) {
            rawLast[i]    = raw;
            debounceAt[i] = now;
        }
        if ((now - debounceAt[i]) >= DEBOUNCE_MS) {
            stableVal[i] = raw;
        }
    }
}

// Gibt true genau einmal zurück, wenn eine Taste neu gedrückt wurde (steigende Flanke)
bool justPressed(uint8_t idx) {
    bool curr = stableVal[idx];
    bool prev = prevStable[idx];
    prevStable[idx] = curr; // Zustand für nächsten Aufruf merken
    return curr && !prev;
}

// ══════════════════════════════════════════════════════════════
//  LCD-HILFSFUNKTIONEN
// ══════════════════════════════════════════════════════════════

// Schreibt eine LCD-Zeile mit automatischem Padding auf 16 Zeichen (verhindert Geisterzeichen)
void lcdRow(uint8_t row, const char *text) {
    char buf[LCD_COLS + 1];
    snprintf(buf, sizeof(buf), "%-*s", LCD_COLS, text);
    lcd.setCursor(0, row);
    lcd.print(buf);
}

void refreshDisplay() {
    char r0[LCD_COLS + 1];
    char r1[LCD_COLS + 1];

    switch (gameState) {

        case LOCKED:
            strncpy(r0, "   GESPERRT     ", sizeof(r0));
            strncpy(r1, "Bitte warten... ", sizeof(r1));
            break;

        case READY:
            strncpy(r0, "    BEREIT!     ", sizeof(r0));
            strncpy(r1, "Drueck Buzzer!  ", sizeof(r1));
            break;

        case BUZZED:
            snprintf(r0, sizeof(r0), ">> BUZZER %d ! <<", winner);
            // Formatierung je nach Anzahl der Stellen vor dem Komma
            if (reactionS < 10.0f)
                snprintf(r1, sizeof(r1), "Zeit:  %.2fs     ", reactionS);
            else
                snprintf(r1, sizeof(r1), "Zeit: %.2fs     ", reactionS);
            break;
    }

    lcdRow(0, r0);
    lcdRow(1, r1);
}

// ══════════════════════════════════════════════════════════════
//  MIDI-FUNKTIONEN
// ══════════════════════════════════════════════════════════════

void midiNoteOn(uint8_t ch, uint8_t note, uint8_t vel) {
    midiOut.write(0x90 | ((ch - 1) & 0x0F));
    midiOut.write(note & 0x7F);
    midiOut.write(vel  & 0x7F);
}

void midiNoteOff(uint8_t ch, uint8_t note) {
    midiOut.write(0x80 | ((ch - 1) & 0x0F));
    midiOut.write(note & 0x7F);
    midiOut.write(0x00);
}

// Sendet Note-On und plant Note-Off nach MIDI_NOTE_DUR ms (nicht-blockierend)
void triggerNote(uint8_t note) {
    if (midiActive) {
        midiNoteOff(MIDI_CHANNEL, midiCurNote); // vorherige Note sauber beenden
    }
    midiNoteOn(MIDI_CHANNEL, note, MIDI_VELOCITY);
    midiActive  = true;
    midiCurNote = note;
    midiOffMs   = millis() + MIDI_NOTE_DUR;
}

// ══════════════════════════════════════════════════════════════
//  ZUSTANDSÜBERGÄNGE
// ══════════════════════════════════════════════════════════════

void enterLocked() {
    gameState = LOCKED;
    refreshDisplay();
}

void enterReady() {
    gameState = READY;
    winner    = 0;
    releaseMs = millis(); // Timer für Reaktionszeitmessung starten
    refreshDisplay();
}

void enterBuzzed(uint8_t buzzerNum) {
    buzzMs    = millis();
    winner    = buzzerNum;
    reactionS = (float)(buzzMs - releaseMs) / 1000.0f;
    gameState = BUZZED;
    triggerNote(BUZZER_NOTE[buzzerNum]);
    refreshDisplay();
}

// MIDI-Test: alle drei Buzzer-Noten kurz nacheinander senden
void runMidiTest() {
    lcdRow(0, "  MIDI-TEST...  ");
    lcdRow(1, "Buz 1 > 2 > 3   ");

    for (uint8_t i = 1; i <= 3; i++) {
        midiNoteOn(MIDI_CHANNEL, BUZZER_NOTE[i], MIDI_VELOCITY);
        delay(MIDI_NOTE_DUR);
        midiNoteOff(MIDI_CHANNEL, BUZZER_NOTE[i]);
        delay(150);
    }
    midiActive = false; // Timer-Flag zurücksetzen nach blockierendem Test

    refreshDisplay();
}

// ══════════════════════════════════════════════════════════════
//  SETUP
// ══════════════════════════════════════════════════════════════

void setup() {
    // Alle Eingänge mit internem Pull-Up konfigurieren
    for (uint8_t i = 0; i < NUM_INPUTS; i++) {
        pinMode(INPUT_PINS[i], INPUT_PULLUP);
    }

    midiOut.begin(31250); // Standard-MIDI-Baudrate

    lcd.init();
    lcd.backlight();
    lcdRow(0, " ShowBuzzer  v1 ");
    lcdRow(1, "   Ready...     ");
    delay(1500);

    enterLocked(); // Startzustand: gesperrt
}

// ══════════════════════════════════════════════════════════════
//  HAUPTSCHLEIFE
// ══════════════════════════════════════════════════════════════

void loop() {
    unsigned long now = millis();

    // 1. Entprellung aller Eingänge aktualisieren
    updateDebounce();

    // 2. MIDI Note-Off nicht-blockierend abarbeiten
    if (midiActive && now >= midiOffMs) {
        midiNoteOff(MIDI_CHANNEL, midiCurNote);
        midiActive = false;
    }

    // 3. Alle Eingänge einmalig auslesen (steigende Flanke je Loop-Durchlauf)
    bool pressRelease = justPressed(RELEASE);
    bool pressLock    = justPressed(LOCK_BTN);
    bool pressTest    = justPressed(TEST_BTN);
    bool pressBuz[4]  = { false,
                          justPressed(BUZ1),
                          justPressed(BUZ2),
                          justPressed(BUZ3) };

    // 4. Operator-Kontrollen (höchste Priorität)
    if (pressRelease) {
        enterReady();
    } else if (pressLock) {
        enterLocked();
    } else if (pressTest) {
        runMidiTest();

    // 5. Buzzer-Auswertung — nur im READY-Zustand
    } else if (gameState == READY) {
        for (uint8_t i = 1; i <= 3; i++) {
            if (pressBuz[i]) {
                enterBuzzed(i); // Erster gewinnt, Rest gesperrt
                break;
            }
        }
    }
}
