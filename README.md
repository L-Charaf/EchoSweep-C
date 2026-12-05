# EchoSweep-C Radar System

# EchoSweep-C Radar System

A real-time ultrasonic radar scanner built with **Arduino**, **Python**, and **C (Raylib)**.

I built this for my 1st-year Computer Science & Embedded Systems project. It uses an SG90 servo motor to sweep an HC-SR04 ultrasonic sensor across a 15° to 165° arc, sends the distance readings over USB serial at 115200 baud, and plots detected objects on a desktop radar screen.

---

## How It Works

```text
[Arduino Uno + SG90 + HC-SR04] 
       │  USB Serial: "angle,distance." (e.g. "90,45.")
       ▼
[Python Serial Bridge (serial_bridge.py)] 
       │  Writes latest reading to radar_data.txt
       ▼
[C + Raylib Radar GUI (main.c)] 
       ├─ Auto-switches to Simulation Mode if no hardware is connected
       ├─ Shows red blips for objects closer than 40 cm
       └─ Plays a beep alert when an object gets closer than 20 cm
```

**Why use a Python script to write a text file instead of reading the COM port directly in C?**  
On Windows, including `<windows.h>` for serial ports alongside `"raylib.h"` causes annoying naming conflicts (`CloseWindow`, `Rectangle`, `DrawText`, etc.). Offloading the serial reading to a lightweight Python bridge keeps the C code clean, cross-platform, and completely free of Windows-specific headers.

---

## Wiring & Components

| Component | Pin | Arduino Uno | Notes |
| :--- | :--- | :--- | :--- |
| **SG90 Servo** | Signal (Orange/Yellow) | **D9** | PWM pin |
| **SG90 Servo** | VCC (Red) | **5V** | Use an external 5V supply if the servo jitters |
| **SG90 Servo** | GND (Brown) | **GND** | Common ground |
| **HC-SR04** | TRIG | **D10** | Output |
| **HC-SR04** | ECHO | **D11** | Input |
| **HC-SR04** | VCC | **5V** | Power |
| **HC-SR04** | GND | **GND** | Common ground |

### Circuit Diagram
![Circuit Diagram](hardware/schematic_placeholder.png)

---

## Project Files

```text
EchoSweep-C/
├── .gitignore
├── LICENSE
├── README.md
├── firmware/
│   └── radar_scanner.ino      # Arduino servo & sensor code
├── software/
│   ├── src/
│   │   └── main.c             # Raylib radar display
│   └── Makefile
├── bridge/
│   └── serial_bridge.py       # Reads serial port & updates radar_data.txt
├── hardware/
│   └── schematic_placeholder.png
└── assets/
    └── beep.wav               # Proximity alarm sound
```

---

## How to Run It

### 1. Upload the Arduino Code
1. Connect the **HC-SR04** and **SG90 Servo** to your Arduino Uno using the wiring table above.
2. Open `firmware/radar_scanner.ino` in the **Arduino IDE**.
3. Pick **Arduino Uno** and your active port (like `COM3` or `/dev/ttyACM0`), then click **Upload**.
4. *(Optional)* Open the Serial Monitor at **115200 baud** to make sure you see output like `15,42.16,41.17,40.`. **Make sure to close the Serial Monitor** before moving to the next step so it doesn't block the port.

### 2. Start the Python Serial Bridge
First, install `pyserial`:
```bash
pip install pyserial
```

Then run the bridge from the main `EchoSweep-C/` folder and pass your Arduino's port:

- **Windows:**
  ```bash
  python bridge/serial_bridge.py COM3
  ```
- **Linux:**
  ```bash
  python3 bridge/serial_bridge.py /dev/ttyACM0
  ```

Leave this terminal open—it will continuously update `radar_data.txt` in the background.

### 3. Compile the C Radar GUI

- **On Linux (Ubuntu / Debian / Arch):**  
  Make sure you have Raylib installed (e.g., `sudo apt install libraylib-dev`), then run `make` inside the `software/` folder, or compile manually:
  ```bash
  cd software
  gcc -Wall -Wextra -std=c99 -O2 src/main.c -o echosweep -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
  ```

- **On Windows (MinGW / w64devkit / MSYS2):**  
  From the `software/` folder (assuming Raylib is in your compiler's include/lib paths):
  ```bash
  gcc -Wall -Wextra -std=c99 -O2 src/main.c -o echosweep.exe -lraylib -lopengl32 -lgdi32 -lwinmm
  ```
  *(If Raylib is in a custom path like `C:/raylib`, add `-IC:/raylib/include -LC:/raylib/lib` before `-lraylib`.)*

### 4. Launch the Radar Screen
Run the compiled program from the root `EchoSweep-C/` folder:

- **Linux:** `./software/echosweep`
- **Windows:** `software\echosweep.exe`

> **Testing without the hardware?**  
> If `radar_data.txt` isn't found or is empty, the app automatically switches to **Simulation Mode** with virtual moving targets so you can still test the radar sweep, object blips, and alarm sound.
>
> **Controls:** `[M]` Toggle Simulation Mode · `[S]` Mute/Unmute Sound · `[C]` Clear Radar Blips

---

## Common Issues

- **`Access is denied` or `Port busy` in Python:** You probably left the Arduino IDE Serial Monitor open. Close it and run the Python script again.
- **`raylib.h: No such file or directory`:** The compiler can't find Raylib. Install `libraylib-dev` on Linux, or pass the `-I` and `-L` flags pointing to your Raylib folder on Windows.
- **Stuck in `SIMULATION MODE` even with the Arduino plugged in:** Make sure you run both `serial_bridge.py` and the C executable from the root `EchoSweep-C/` folder so they look for `radar_data.txt` in the same place.
- **Distance is stuck at `999` or `0`:** Check your `TRIG` (D10) and `ECHO` (D11) jumper wires, or try pointing the sensor at a flat, hard object 10–35 cm away (soft clothes absorb ultrasonic waves).
- **Arduino keeps resetting while sweeping:** The SG90 motor draws a quick spike of current when moving. Try adding a 100uF–470uF capacitor between 5V and GND, or power the servo from an external 5V source (just keep the grounds connected).


## Author
**LEBBAL CHARAF-EDDINE**  
1st-Year Computer Science Student, HNS-RE2SD (Batna, Algeria)  
[LinkedIn](https://linkedin.com/in/charaf-eddine-lebbal-174476449) | [GitHub](https://github.com/L-Charaf)

## License
MIT License
