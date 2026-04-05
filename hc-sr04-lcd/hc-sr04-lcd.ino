// HC-SR04 Ultrasonic Distance Sensor -> 1602A LCD Display
//
// Measures distance using an HC-SR04 sensor and displays it on a 16x2 LCD.
// Row 1 shows the current visualization name and right-aligned distance.
// Row 2 cycles through three visualizations every 10 seconds:
//   1. Waveform — scrolling 16-column history graph using custom chars
//      with 8 vertical fill levels, giving a mini oscilloscope view.
//   2. Bar graph — horizontal bar where farther = longer bar.
//      Uses custom block/dot characters.
//   3. Radar — a dot that slides across the row proportional to distance.
//
// Readings are smoothed with an exponential moving average (EMA) to reduce
// sensor noise while staying responsive to real movement.
//
// Each visualization uses different LCD custom characters (max 8 slots),
// so they are reloaded on every mode switch.
//
// ============================================================
// Wiring: Arduino Uno -> 1602A LCD (4-bit mode)
// ============================================================
//   LCD VSS  (pin 1)  -> GND
//   LCD VDD  (pin 2)  -> 5V
//   LCD V0   (pin 3)  -> 10K pot wiper (contrast)
//   LCD RS   (pin 4)  -> Arduino D7
//   LCD RW   (pin 5)  -> GND
//   LCD E    (pin 6)  -> Arduino D6
//   LCD D4   (pin 11) -> Arduino D5
//   LCD D5   (pin 12) -> Arduino D4
//   LCD D6   (pin 13) -> Arduino D3
//   LCD D7   (pin 14) -> Arduino D2
//   LCD A    (pin 15) -> 5V  (backlight)
//   LCD K    (pin 16) -> GND
//
//   Pot: 5V — wiper to V0 — GND
//
// ============================================================
// Wiring: HC-SR04 Ultrasonic Sensor
// ============================================================
//   VCC  -> 5V
//   GND  -> GND
//   Trig -> Arduino D8
//   Echo -> Arduino D9

#include <LiquidCrystal.h>

LiquidCrystal lcd(7, 6, 5, 4, 3, 2); // RS, E, D4, D5, D6, D7

const int trigPin = 8;
const int echoPin = 9;

const int NUM_VIZ = 3;          // number of visualization modes
const float MAX_RANGE = 25.0;   // cm — visualizations map 0 to this value
const unsigned long VIZ_INTERVAL = 10000; // ms between viz switches

int vizMode = 0;                // current visualization (0=wave, 1=bar, 2=radar)
unsigned long lastVizSwitch = 0;
int lastVizMode = -1;           // detect mode changes to reload custom chars

float history[16];              // ring of last 16 readings for the waveform

// EMA smoothing — alpha controls responsiveness vs smoothness.
// 0.7 = 70% newest sample, 30% previous smoothed value.
const float SMOOTH_ALPHA = 0.7;
float smoothed = 0.0;

float distanceCm = 0.0;        // latest (smoothed) distance
bool outOfRange = false;        // true when sensor gets no echo back

// --- Custom character definitions ---
// The HD44780 LCD has 8 programmable character slots (indices 0-7).
// Each char is a 5x8 pixel bitmap. We redefine them per visualization mode.

// Waveform: 8 levels of vertical fill (bottom-up)
// Level 1 = one row lit at the bottom, level 8 = fully filled.
byte waveChars[8][8] = {
  {B00000, B00000, B00000, B00000, B00000, B00000, B00000, B11111}, // 1
  {B00000, B00000, B00000, B00000, B00000, B00000, B11111, B11111}, // 2
  {B00000, B00000, B00000, B00000, B00000, B11111, B11111, B11111}, // 3
  {B00000, B00000, B00000, B00000, B11111, B11111, B11111, B11111}, // 4
  {B00000, B00000, B00000, B11111, B11111, B11111, B11111, B11111}, // 5
  {B00000, B00000, B11111, B11111, B11111, B11111, B11111, B11111}, // 6
  {B00000, B11111, B11111, B11111, B11111, B11111, B11111, B11111}, // 7
  {B11111, B11111, B11111, B11111, B11111, B11111, B11111, B11111}, // 8
};

// Bar graph: full block and empty dot
byte barFull[8] =  {B11111, B11111, B11111, B11111, B11111, B11111, B11111, B11111};
byte barEmpty[8] = {B00000, B00000, B00000, B00100, B00000, B00000, B00000, B00000};

// Radar: dot character
byte radarDot[8] = {B00000, B00000, B01110, B11111, B11111, B01110, B00000, B00000};

void loadWaveformChars() {
  for (int i = 0; i < 8; i++) {
    lcd.createChar(i, waveChars[i]);
  }
}

void loadBarChars() {
  lcd.createChar(0, barFull);
  lcd.createChar(1, barEmpty);
}

void loadRadarChars() {
  lcd.createChar(0, radarDot);
}

// Send a 10us trigger pulse and measure the echo return time.
// Speed of sound = 343 m/s -> 29.1 us/cm; divide by 2 for round trip.
float readDistanceRaw() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    outOfRange = true;
    return 0.0;
  }
  outOfRange = false;
  return duration / 29.1 / 2.0;
}

// Apply EMA smoothing to the raw sensor reading.
float readDistance() {
  float raw = readDistanceRaw();
  if (outOfRange) return 0.0;
  smoothed = SMOOTH_ALPHA * raw + (1.0 - SMOOTH_ALPHA) * smoothed;
  return smoothed;
}

const char* vizNames[] = {"Wave", "Bar", "Radar"};

// Row 1: viz name left-aligned, distance right-aligned with "cm" flush to edge.
// Example: "Wave      12.3 cm"
void updateRow1() {
  lcd.setCursor(0, 0);

  // Viz name on the left
  lcd.print(vizNames[vizMode]);

  if (outOfRange) {
    lcd.print("    no echo ");
  } else {
    // Format distance string right-aligned: "XX.X cm"
    // Total right side = 7 chars for value+unit (e.g. " 5.2 cm")
    // Pad middle with spaces to push it to the end
    char buf[8];
    dtostrf(distanceCm, 5, 1, buf); // 5 wide, 1 decimal
    int nameLen = strlen(vizNames[vizMode]);
    int padding = 16 - nameLen - 5 - 3; // 3 for " cm"
    for (int i = 0; i < padding; i++) lcd.print(" ");
    lcd.print(buf);
    lcd.print(" cm");
  }
}

// --- Visualization draw functions (row 2 only) ---

// Scrolling waveform: each of the 16 columns represents a past reading.
// New readings enter on the right, old ones scroll left.
// Each column uses one of 8 custom chars to show the distance as a bar height.
void drawWaveform() {
  for (int i = 0; i < 15; i++) history[i] = history[i + 1];
  history[15] = distanceCm;

  lcd.setCursor(0, 1);
  for (int i = 0; i < 16; i++) {
    float val = history[i];
    if (val <= 0) {
      lcd.print(" ");
    } else {
      int level = map(constrain((long)val, 0, (long)MAX_RANGE), 0, (long)MAX_RANGE, 1, 8);
      lcd.write((byte)(level - 1));
    }
  }
}

// Bar graph: horizontal bar where farther distance = longer bar.
// Uses custom full-block and empty-dot characters.
void drawBar() {
  lcd.setCursor(0, 1);
  if (outOfRange) {
    for (int i = 0; i < 16; i++) lcd.write((byte)1);
    return;
  }
  int filled = map(constrain((long)distanceCm, 0, (long)MAX_RANGE), 0, (long)MAX_RANGE, 0, 16);
  for (int i = 0; i < 16; i++) {
    lcd.write((byte)(i < filled ? 0 : 1));
  }
}

// Radar: a single dot slides across 16 columns proportional to distance.
// 0 cm = far left, MAX_RANGE = far right. Background uses HD44780's
// built-in middle-dot character (0xA5).
void drawRadar() {
  lcd.setCursor(0, 1);
  if (outOfRange) {
    lcd.print("    no echo     ");
    return;
  }

  int pos = map(constrain((long)distanceCm, 0, (long)MAX_RANGE), 0, (long)MAX_RANGE, 0, 15);

  for (int i = 0; i < 16; i++) {
    if (i == pos) {
      lcd.write((byte)0); // dot
    } else {
      lcd.print("\xA5"); // middle dot character on HD44780
    }
  }
}

void setup() {
  lcd.begin(16, 2);
  lcd.print("HC-SR04 + LCD");

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  for (int i = 0; i < 16; i++) history[i] = 0;

  delay(1000);
  lcd.clear();
  lastVizSwitch = millis();
  loadWaveformChars();
}

void loop() {
  distanceCm = readDistance();

  // Always keep waveform history updated even when not displayed
  if (vizMode != 0) {
    for (int i = 0; i < 15; i++) history[i] = history[i + 1];
    history[15] = distanceCm;
  }

  updateRow1();

  // Cycle to the next visualization after VIZ_INTERVAL ms
  if (millis() - lastVizSwitch >= VIZ_INTERVAL) {
    vizMode = (vizMode + 1) % NUM_VIZ;
    lastVizSwitch = millis();
  }

  // When the mode changes, clear row 2 and load the custom characters
  // needed by the new visualization into the LCD's CGRAM.
  if (vizMode != lastVizMode) {
    lcd.setCursor(0, 1);
    lcd.print("                ");

    switch (vizMode) {
      case 0: loadWaveformChars(); break;
      case 1: loadBarChars(); break;
      case 2: loadRadarChars(); break;
    }
    lastVizMode = vizMode;
  }

  // Draw current visualization on row 2
  switch (vizMode) {
    case 0: drawWaveform(); break;
    case 1: drawBar(); break;
    case 2: drawRadar(); break;
  }

  delay(200);
}
