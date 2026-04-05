// HC-SR04 Distance -> 5161AS 7-Segment via 74HC595 Shift Register
//
// How it works:
// The 74HC595 is a shift register — it converts serial data (one bit
// at a time from the Arduino) into 8 parallel outputs (Q0-Q7).
// This lets us control 8 display segments using only 3 Arduino pins
// instead of 8.
//
// The 595 has two internal registers:
//   1. Shift register  - bits are clocked in one at a time via data + clock pins
//   2. Output register - holds the values that appear on Q0-Q7
// The latch pin copies the shift register to the output register,
// so all 8 outputs update simultaneously.
//
// ============================================================
// Wiring: Arduino -> 595
// ============================================================
//   Arduino D2  -> 595 pin 14 (DS)    — serial data input
//   Arduino D5  -> 595 pin 12 (ST_CP) — latch: copies shift reg to outputs
//   Arduino D6  -> 595 pin 11 (SH_CP) — clock: shifts in one bit per pulse
//   595 pin 16  -> 5V                 — power
//   595 pin 8   -> GND                — ground
//   595 pin 10  -> 5V                 — MR (master reset) held HIGH = don't reset
//   595 pin 13  -> GND                — OE (output enable) held LOW = outputs on
//
// ============================================================
// Wiring: 595 outputs -> 5161AS display
// ============================================================
//   Q0 (pin 15) -> display pin 7  -> segment A  (top bar)
//   Q1 (pin 1)  -> display pin 6  -> segment B  (upper right)
//   Q2 (pin 2)  -> display pin 4  -> segment C  (lower right)
//   Q3 (pin 3)  -> display pin 2  -> segment D  (bottom bar)
//   Q4 (pin 4)  -> display pin 1  -> segment E  (lower left)
//   Q5 (pin 5)  -> display pin 9  -> segment F  (upper left)
//   Q6 (pin 6)  -> display pin 10 -> segment G  (middle bar)
//   Q7 (pin 7)  -> display pin 5  -> segment DP (decimal point)
//
//   Display pin 8 -> 220 ohm resistor -> GND  (common cathode)
//
//   Segment layout on the display:
//       _A_
//      |   |
//     F|   |B
//      |_G_|
//      |   |
//     E|   |C
//      |_D_|  .DP

// Arduino pins connected to the 595 control lines
const int dataPin  = 2;  // DS    — serial data
const int latchPin = 5;  // ST_CP — latch (update outputs)
const int clockPin = 6;  // SH_CP — clock (shift in one bit)

// Each byte encodes which segments are ON for a given digit.
// With MSBFIRST, the first bit sent lands on Q7 (last output),
// and the last bit sent lands on Q0 (first output).
// So the bit layout in each byte is:
//
//   bit:     7   6   5   4   3   2   1   0
//   output:  Q7  Q6  Q5  Q4  Q3  Q2  Q1  Q0
//   segment: DP  G   F   E   D   C   B   A
//
const byte digits[] = {
  0b00111111, // 0: segments A B C D E F      — all outer segments
  0b00000110, // 1: segments B C              — right side only
  0b01011011, // 2: segments A B D E G        — top, upper-right, middle, lower-left, bottom
  0b01001111, // 3: segments A B C D G        — top, right side, middle, bottom
  0b01100110, // 4: segments B C F G          — right side, upper-left, middle
  0b01101101, // 5: segments A C D F G        — top, lower-right, bottom, upper-left, middle
  0b01111101, // 6: segments A C D E F G      — everything except B (upper-right)
  0b00000111, // 7: segments A B C            — top bar, right side
  0b01111111, // 8: segments A B C D E F G    — all segments
  0b01101111, // 9: segments A B C D F G      — everything except E (lower-left)
};

void displayDigit(byte data) {
  // Step 1: Clear the display by shifting in all zeros.
  // This prevents "ghosting" — leftover bits from the previous
  // value briefly showing wrong segments during the shift.
  digitalWrite(latchPin, LOW);                    // open the latch
  shiftOut(dataPin, clockPin, MSBFIRST, 0x00);    // shift in 8 zero bits
  digitalWrite(latchPin, HIGH);                   // close latch -> outputs all go LOW
  delay(1);                                       // brief pause

  // Step 2: Shift in the actual digit data and latch it to the outputs.
  digitalWrite(latchPin, LOW);                    // open the latch
  shiftOut(dataPin, clockPin, MSBFIRST, data);    // shift in 8 data bits
  digitalWrite(latchPin, HIGH);                   // close latch -> outputs update
}

// ============================================================
// Wiring: HC-SR04 Ultrasonic Sensor
// ============================================================
//   VCC  -> 5V
//   GND  -> GND
//   Trig -> Arduino D3
//   Echo -> Arduino D4
//
const int trigPin = 3;
const int echoPin = 4;

void setup() {
  pinMode(dataPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  Serial.begin(9600);
  Serial.println("HC-SR04 -> 7-Segment Display");
}

void loop() {
  // Send a 10µs trigger pulse to start measurement
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Measure the echo pulse duration (timeout after ~30ms ≈ ~5m range)
  long duration = pulseIn(echoPin, HIGH, 30000);

  // Convert to distance in cm (speed of sound ≈ 343 m/s -> 29.1 µs/cm, round trip)
  float distanceCm = duration / 29.1 / 2.0;

  // Map 0-20 cm to digits 0-9
  int digit = constrain(map((int)(distanceCm * 10), 0, 200, 0, 9), 0, 9);

  // Show nothing if no echo received (object too far or no object)
  if (duration == 0) {
    displayDigit(0x00);  // blank display
  } else {
    displayDigit(digits[digit]);
  }

  Serial.print("Distance: ");
  Serial.print(distanceCm, 1);
  Serial.print(" cm -> Digit: ");
  Serial.println(digit);

  delay(100);  // HC-SR04 needs ~60ms between measurements
}
