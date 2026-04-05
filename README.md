# Arduino Projects

A collection of Arduino projects exploring sensors, displays, and shift registers.

## Projects

### HC-SR04 Ultrasonic Sensor + LCD Display

Measures distance with an HC-SR04 ultrasonic sensor and displays it on a 16x2 LCD. Cycles through three visualizations every 10 seconds: a scrolling waveform, a horizontal bar graph, and a radar-style dot. Readings are smoothed with an exponential moving average.

**Components:** Arduino Uno, HC-SR04, 1602A LCD, 10K potentiometer

![HC-SR04 LCD Demo](hc-sr04-lcd/ezgif-7f2bf6bf1c8cade0.gif)

---

### HC-SR04 Ultrasonic Sensor + 7-Segment Display

Maps ultrasonic distance (0-20 cm) to a digit (0-9) shown on a 5161AS 7-segment display driven through a 74HC595 shift register. Only 3 Arduino pins control all 8 display segments.

**Components:** Arduino Uno, HC-SR04, 5161AS 7-segment display, 74HC595 shift register

![HC-SR04 7-Segment Demo](hc-sro4-7-segments/ezgif-7059005f8d787bd6.gif)

---

### Potentiometer + 7-Segment Display

Reads a potentiometer's analog value and maps it to a digit (0-9) on a 7-segment display via a 74HC595 shift register.

**Components:** Arduino Uno, potentiometer, 5161AS 7-segment display, 74HC595 shift register

![Potentiometer 7-Segment Demo](potentio-7-segments/ezgif-78c7bfbe1d1467f2.gif)
