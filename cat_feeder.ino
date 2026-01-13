// ==== ESP32-C3 Pet Feeder with Stepper Motor and Potentiometers ====
// Motor: 28BYJ-48 + ULN2003
// Pot1: Interval between doses (GPIO0)
// Pot2: Steps per dose (GPIO1)
// Optional: Manual feed button (GPIO6)

#include <Arduino.h>

// Stepper motor pins
#define IN1 2
#define IN2 3
#define IN3 4
#define IN4 5

// Potentiometers
#define POT_INTERVAL 0  // GPIO0
#define POT_STEPS    1  // GPIO1

// Optional manual feed button
#define BTN_MANUAL   6

// Timing
unsigned long lastFeedTime = 0;
unsigned long intervalMs = 3600000; // default 1h
unsigned int stepsPerDose = 512;    // default steps

// Safety
const unsigned int MAX_STEPS = 1500;
const unsigned long MAX_FEED_TIME_MS = 15000;

// Stepper sequence (half-step mode for smoother motion)
const uint8_t stepSequence[8][4] = {
  {1, 0, 0, 0},
  {1, 1, 0, 0},
  {0, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 0},
  {0, 0, 1, 1},
  {0, 0, 0, 1},
  {1, 0, 0, 1}
};

void setStep(uint8_t s) {
  digitalWrite(IN1, stepSequence[s][0]);
  digitalWrite(IN2, stepSequence[s][1]);
  digitalWrite(IN3, stepSequence[s][2]);
  digitalWrite(IN4, stepSequence[s][3]);
}

void runStepper(unsigned int steps, unsigned int delayMs = 2) {
  unsigned long start = millis();
  for (unsigned int i = 0; i < steps; i++) {
    setStep(i % 8);
    delay(delayMs);
    if (millis() - start > MAX_FEED_TIME_MS) break; // safety timeout
  }
  // Turn off coils
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(BTN_MANUAL, INPUT_PULLUP);

  analogReadResolution(12); // ESP32-C3 ADC: 0–4095
  Serial.begin(115200);
}

void loop() {
  // Read potentiometers
  int rawInterval = analogRead(POT_INTERVAL);
  int rawSteps = analogRead(POT_STEPS);

  // Map values
  intervalMs = map(rawInterval, 0, 4095, 3600000, 21600000); // 1h to 6h
  stepsPerDose = map(rawSteps, 0, 4095, 100, MAX_STEPS);

  // Manual feed
  if (digitalRead(BTN_MANUAL) == LOW) {
    runStepper(stepsPerDose);
    lastFeedTime = millis();
  }

  // Automatic feed
  if (millis() - lastFeedTime >= intervalMs) {
    runStepper(stepsPerDose);
    lastFeedTime = millis();
  }

  delay(50); // loop delay
}