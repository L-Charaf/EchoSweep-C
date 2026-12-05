# EchoSweep-C Radar System

EchoSweep-C is a 180-degree ultrasonic radar system built with an Arduino Uno and a desktop graphical interface written in C using the Raylib library. The system scans the surroundings and visualizes the detected objects in real-time.

## Components Used
- Arduino Uno
- HC-SR04 Ultrasonic Sensor
- SG90 Servo Motor
- Jumper Wires
- Breadboard


## Hardware Circuit

![Circuit Diagram](hardware/EchoSweep-C%20Radar%20Circuit%20Diagram.png)

## Wiring Connections

**Servo Motor:**
- Signal -> D9
- VCC -> 5V
- GND -> GND

**HC-SR04 Sensor:**
- VCC -> 5V
- GND -> GND
- TRIG -> D10
- ECHO -> D11

## Project Structure
- `firmware/`: Arduino code for controlling the servo and sensor.
- `software/`: C code for the desktop radar interface.
- `hardware/`: Circuit diagrams and hardware photos.

## How to Run

### 1. Arduino Setup
- Open `firmware/radar_scanner.ino` in the Arduino IDE.
- Select your board (Arduino Uno) and COM port.
- Upload the code.

### 2. Desktop Interface Setup
- Open a terminal in the `software/` folder.
- Compile the code using the provided Makefile:
  ```bash
  make

## Author
**LEBBAL CHARAF-EDDINE**  
1st-Year Computer Science Student, HNS-RE2SD (Batna, Algeria)  
[LinkedIn](https://linkedin.com/in/charaf-eddine-lebbal-174476449) | [GitHub](https://github.com/L-Charaf)

## License
MIT License
