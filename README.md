# EchoSweep-C Radar System

EchoSweep-C is a 180-degree ultrasonic radar system built with an Arduino Uno and a desktop graphical interface written in C using the Raylib library. The system scans the surroundings and visualizes the detected objects in real-time.

## Components Used
- Arduino Uno
- HC-SR04 Ultrasonic Sensor
- SG90 Servo Motor
- Jumper Wires
- Breadboard
- 5V Power Supply (External for Servo)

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
- `assets/`: Sound files and fonts.
- `serial_bridge.py`: Python script to read data from Arduino and write it to a text file.

## How to Run

### 1. Arduino Setup
- Open `firmware/radar_scanner.ino` in the Arduino IDE.
- Select your board (Arduino Uno) and COM port.
- Upload the code.

### 2. Hardware Connection
- Connect the components as shown in the circuit diagram.
- Connect the Arduino to your PC via USB.

### 3. Start Python Bridge
- Install Python and `pyserial` (`pip install pyserial`).
- Open `serial_bridge.py` and change `COM3` to your Arduino's port.
- Run the script:
  ```bash
  python serial_bridge.py

## Author
**LEBBAL CHARAF-EDDINE**  
1st-Year Computer Science Student, HNS-RE2SD (Batna, Algeria)  
[LinkedIn](https://linkedin.com/in/charaf-eddine-lebbal-174476449) | [GitHub](https://github.com/L-Charaf)

## License
MIT License
