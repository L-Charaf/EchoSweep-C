# EchoSweep-C Radar System

A 180-degree ultrasonic radar system built with an Arduino Uno and a desktop graphical interface written in C using the Raylib library. The system scans the surroundings and visualizes the detected objects in real-time.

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

## How to Run (Step-by-Step)

### 1. Prerequisites
Make sure you have installed:
- **Arduino IDE**
- **Python 3** and `pyserial` (`pip install pyserial`)
- **GCC (MinGW)**
- **Raylib** library

### 2. Hardware Setup
- Connect the components as shown in the circuit diagram.
- Connect the Arduino to your PC via USB.

### 3. Upload Arduino Code (First Time Only)
- Open `firmware/radar_scanner.ino` in **Arduino IDE**.
- Select your board (Arduino Uno).
- Select your COM port (e.g., COM3, COM4).
- Click **Upload**. (You only need to do this once).

### 4. Compile the C Interface (First Time Only)
- Open a terminal (CMD) in the `software/` folder.
- Compile the code (ensure Raylib path is correct):
```bash
gcc src/main.c -o radar.exe -I"C:\raylib\include" -L"C:\raylib\lib" -lraylib -lopengl32 -lgdi32 -lwinmm
```
- This creates `radar.exe`.

### 5. Run the Project (Every Time)
To run the project, you must open two terminals at the same time:

**Terminal 1: Start Python Bridge**
- Open a terminal in the project root.
- Run the script by passing your specific COM port as an argument (replace `COM3` with your actual port):
```bash
python serial_bridge.py COM3
```
- Keep this running (it will say "Connected...").

**Terminal 2: Run C Interface**
- Open a second terminal.
- Navigate to the `software` folder:
```bash
cd software
```
- Run the interface:
```bash
./radar.exe
```

> **Important Note:** If you are on Linux, your port will look like `/dev/ttyACM0`. Run the Python script like this:
> ```bash
> sudo python3 serial_bridge.py /dev/ttyACM0
> ```

### 6. Troubleshooting
- **"STATUS: WAITING FOR DATA..."**: The C interface is waiting. Make sure the Python script is running and the Arduino is connected.
- **"Could not connect to COMx"**: Check if the Arduino is plugged in, and make sure you replaced `COM3` with the correct port in your Device Manager (or `/dev/ttyACM0` on Linux).
- **Compilation Errors**: Ensure Raylib is installed and the paths `-I` and `-L` point to your Raylib installation folder.
- **Arduino not sending data**: Make sure you uploaded the firmware code in Step 3.


## Author
**LEBBAL CHARAF-EDDINE**  
1st-Year Computer Science Student, HNS-RE2SD (Batna, Algeria)  
[LinkedIn](https://linkedin.com/in/charaf-eddine-lebbal-174476449) | [GitHub](https://github.com/L-Charaf)

## License
MIT License
