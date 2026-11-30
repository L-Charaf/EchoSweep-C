/*
 * EchoSweep-C - Firmware (Arduino Uno)
 * Copyright (c) 2026 LEBBAL CHARAF-EDDINE (HNS-RE2SD, Batna)
 * Licensed under the MIT License
 */

#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int trigPin = 10;
const int echoPin = 11;
const int servoPin = 9;
const int ledPin = 7;
const int buzzPin = 6;

Servo radarServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzPin, OUTPUT);
  radarServo.attach(servoPin);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("EchoSweep-C Pro");
  lcd.setCursor(0, 1);
  lcd.print("By C.E. Lebbal");
  delay(1500);
  lcd.clear();
}

int rawDist() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long t = pulseIn(echoPin, HIGH, 25000);
  if (t == 0) return 999;
  return (int)(t * 0.034 / 2);
}

// 3-sample median filter to remove ultrasonic noise
int getFilteredDist() {
  int a = rawDist();
  delay(4);
  int b = rawDist();
  delay(4);
  int c = rawDist();

  if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

void sweep(int ang) {
  radarServo.write(ang);
  delay(25);
  int d = getFilteredDist();

  // Proximity alert (< 20 cm): Red LED + Buzzer
  if (d > 0 && d < 20) {
    digitalWrite(ledPin, HIGH);
    tone(buzzPin, 1200, 30);
  } else {
    digitalWrite(ledPin, LOW);
    noTone(buzzPin);
  }

  // Update LCD every 5 degrees
  if (ang % 5 == 0) {
    lcd.setCursor(0, 0);
    lcd.print("ANG:");
    if (ang < 100) lcd.print("0");
    lcd.print(ang);
    lcd.print("deg ");
    lcd.print((d < 20) ? "[!]" : "OK ");

    lcd.setCursor(0, 1);
    if (d <= 40) {
      lcd.print("DIST: ");
      lcd.print(d);
      lcd.print(" cm     ");
    } else {
      lcd.print("SCANNING...     ");
    }
  }

  // Send telemetry to C desktop radar
  Serial.print(ang);
  Serial.print(",");
  Serial.println(d);
}

void loop() {
  for (int i = 15; i <= 165; i++) sweep(i);
  for (int i = 165; i >= 15; i--) sweep(i);
}
