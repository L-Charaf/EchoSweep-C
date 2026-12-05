/**
 * EchoSweep-C Radar System - Arduino Firmware
 * Hardware: Arduino Uno, HC-SR04 Ultrasonic Sensor, SG90 Micro Servo
 *
 * Sweeps the SG90 servo between 15 and 165 degrees, measures target distance
 * using the HC-SR04 sensor, and streams formatted packets over USB Serial
 * at 115200 baud using the exact protocol: "angle,distance." (e.g., "90,45.")
 */

#include <Servo.h>

// Pin Assignments
const int TRIG_PIN  = 10;
const int ECHO_PIN  = 11;
const int SERVO_PIN = 9;

// Sweep Configuration
const int MIN_ANGLE     = 15;
const int MAX_ANGLE     = 165;
const int STEP_DELAY_MS = 30;   // Allows SG90 to settle before ultrasonic ping

// HC-SR04 Timing Constants
const unsigned long PULSE_TIMEOUT_US = 25000UL; // ~4.3m max wait; prevents blocking
const int OUT_OF_RANGE_CM            = 999;

Servo radarServo;

/**
 * Triggers the HC-SR04 ultrasonic burst and computes distance in centimeters.
 * Returns OUT_OF_RANGE_CM (999) if no echo is detected within the timeout window.
 */
int calculateDistance() {
    // Ensure trigger pin starts clean LOW
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    // Send 10-microsecond HIGH pulse to initiate 40kHz ultrasonic burst
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Measure echo pulse width in microseconds
    unsigned long duration = pulseIn(ECHO_PIN, HIGH, PULSE_TIMEOUT_US);
    if (duration == 0) {
        return OUT_OF_RANGE_CM;
    }

    // Speed of sound ~343 m/s -> 0.0343 cm/us (divide by 2 for round trip)
    int distanceCm = (int)((duration * 0.0343f) / 2.0f);
    if (distanceCm <= 0) {
        return OUT_OF_RANGE_CM;
    }
    return distanceCm;
}

/**
 * Transmits a single telemetry packet over Serial in "angle,distance." format.
 */
void sendTelemetry(int angle, int distance) {
    Serial.print(angle);
    Serial.print(',');
    Serial.print(distance);
    Serial.print('.');
}

void setup() {
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);

    Serial.begin(115200);
    radarServo.attach(SERVO_PIN);

    // Move servo to initial home position before starting sweep
    radarServo.write(MIN_ANGLE);
    delay(400);
}

void loop() {
    // Forward sweep: 15 deg -> 165 deg
    for (int angle = MIN_ANGLE; angle <= MAX_ANGLE; angle++) {
        radarServo.write(angle);
        delay(STEP_DELAY_MS);
        int distance = calculateDistance();
        sendTelemetry(angle, distance);
    }

    // Reverse sweep: 165 deg -> 15 deg
    for (int angle = MAX_ANGLE; angle >= MIN_ANGLE; angle--) {
        radarServo.write(angle);
        delay(STEP_DELAY_MS);
        int distance = calculateDistance();
        sendTelemetry(angle, distance);
    }
}
