# EchoSweep-C

A 180-degree ultrasonic radar system built with an Arduino Uno and a desktop graphical interface written in C using Raylib.

## Overview
This project uses an HC-SR04 ultrasonic sensor mounted on an SG90 servo motor to scan the surrounding area from 15° to 165°. Distance measurements are displayed locally on a 16x2 I2C LCD and sent over USB Serial to a C application that draws a real-time polar radar screen.

## Hardware Components
* Arduino Uno
* SG90 Micro Servo Motor
* HC-SR04 Ultrasonic Sensor
* LCD 16x2 with I2C Module
* Red LED + 220 Ohm Resistor
* Breadboard and Jumper Wires

## Wiring

| Component | Pin | Arduino Uno |
| :--- | :--- | :--- |
| SG90 Servo | Signal | D9 |
| HC-SR04 | Trig | D10 |
| HC-SR04 | Echo | D11 |
| Red LED | Anode (+) | D7 (via 220Ω resistor) |
| LCD I2C | SDA | A4 |
| LCD I2C | SCL | A5 |
| All Modules | VCC / GND | 5V / GND |

## Project Structure
* `firmware/radar_scanner.ino`: Arduino code for servo control, distance calculation, LCD display, and serial output.
* `software/main.c`: C program using Raylib to render the radar interface and read serial data.
* `hardware/`: Wiring schematics and build photos.

## How to Run
1. Upload `firmware/radar_scanner.ino` to the Arduino Uno using the Arduino IDE.
2. Compile the C interface (requires GCC and Raylib):
   ```bash
   gcc software/main.c -o radar -lraylib -lopengl32 -lgdi32 -lwinmm
   ./radar
   ```

## Author
**LEBBAL CHARAF-EDDINE**  
1st-Year Computer Science Student, HNS-RE2SD (Batna, Algeria)  
[LinkedIn](https://linkedin.com/in/charaf-eddine-lebbal-174476449) | [GitHub](https://github.com/L-Charaf)

## License
MIT License
