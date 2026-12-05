#include <Servo.h>

const int trigPin = 10;
const int echoPin = 11;
const int servoPin = 9;

Servo radarServo;

void setup() {
  Serial.begin(115200); 
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  radarServo.attach(servoPin);
}

int rawDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 25000);
  if (duration == 0) return 999;
  return (int)(duration * 0.034 / 2);
}

int getFilteredDistance() {
  int a = rawDistance();
  delay(5);
  int b = rawDistance();
  delay(5);
  int c = rawDistance();

  if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

void loop() {
  for (int angle = 15; angle <= 165; angle++) {
    radarServo.write(angle);
    delay(25);
    
    int dist = getFilteredDistance();
    
    Serial.print(angle);
    Serial.print(",");
    Serial.print(dist);
    Serial.print(".");
  }

  for (int angle = 165; angle >= 15; angle--) {
    radarServo.write(angle);
    delay(25);
    
    int dist = getFilteredDistance();
    
    Serial.print(angle);
    Serial.print(",");
    Serial.print(dist);
    Serial.print(".");
  }
}