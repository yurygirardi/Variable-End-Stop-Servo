#include <Wire.h>
#include <Servo.h>
#include <Adafruit_INA3221.h>

#define SERVO_PIN 6
#define CHANNEL 0

#define SHUNT_RESISTANCE 0.1f  // 0.1 ohm

#define ANG_OPEN 0
#define ANG_CLOSED 180

#define STEP 2
#define MOVE_DELAY 20

#define AVG_SAMPLES 10
#define LIMIT_PERCENTAGE 1.30
#define CONFIRMATION_TIME 80

Servo servo;
Adafruit_INA3221 ina3221;

float currentLimit = 0;

int stopAngle = ANG_CLOSED;

// =============================
float getAverageCurrent() {

  float sum = 0;

  for (int i = 0; i < AVG_SAMPLES; i++) {
    sum += ina3221.getCurrentAmps(CHANNEL);
    delay(2);
  }

  return sum / AVG_SAMPLES;
}

// =============================
void openServo() {
  Serial.println("Opening...");

  for (int ang = stopAngle; ang >= ANG_OPEN; ang -= STEP) {
    servo.write(ang);
    delay(MOVE_DELAY);
  }

  Serial.println("Opened.");
}

// =============================
void calibrate() {
  Serial.println("Calibrating free current...");

  float freeAvg = 0;
  int counter = 0;

  for (int ang = ANG_OPEN; ang <= 40; ang += STEP) {

    servo.write(ang);
    delay(MOVE_DELAY);

    freeAvg += getAverageCurrent();
    counter++;
  }

  freeAvg /= counter;
  currentLimit = freeAvg * LIMIT_PERCENTAGE;

  Serial.print("Free current avg (A): ");
  Serial.println(freeAvg, 4);

  Serial.print("Current limit (A): ");
  Serial.println(currentLimit, 4);
}

// =============================
void closeServo() {
  Serial.println("Closing...");

  unsigned long timeAbove = 0;

  for (int ang = ANG_OPEN; ang <= ANG_CLOSED; ang += STEP) {

    servo.write(ang);
    delay(MOVE_DELAY);

    float current = getAverageCurrent();

    Serial.print("Current (A): ");
    Serial.println(current, 4);

    if (current > currentLimit) {
      timeAbove += MOVE_DELAY;
    } else {
      timeAbove = 0;
    }

    if (timeAbove >= CONFIRMATION_TIME) {
      Serial.println("End stop detected!");
      stopAngle = ang;
      break;
    }
  }

  Serial.println("Stopped.");
}

// =============================
void setup() {
  Serial.begin(9600);
  servo.attach(SERVO_PIN);

  if (!ina3221.begin()) {
    Serial.println("INA3221 initialization error");
    while (1);
  }

  servo.write(ANG_OPEN);
  calibrate();
  servo.write(ANG_OPEN);

  delay(1000);

  Serial.println("Ready.");
  Serial.println("'a' = open");
  Serial.println("'f' = close");
}

// =============================
void loop() {

  if (Serial.available()) {

    char command = Serial.read();

    if (command == 'a') openServo();
    if (command == 'f') closeServo();
  }
}
