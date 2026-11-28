# 📡 SonarPulse-C

![Language](https://shields.io)
![Platform](https://shields.io)
![Graphics](https://shields.io)
![License](https://shields.io)

**SonarPulse-C** is a real-time 180° ultrasonic radar system powered by an **Arduino Uno** and a native **C desktop GUI (Raylib)**. It sweeps the surrounding environment, measures object distances via ultrasonic telemetry, and renders a live 60 FPS sweeping radar scope using polar-to-cartesian trigonometry.

---

## 🎯 Project Motivation
As a 1st-year Computer Science student at the **Higher National School of Renewable Energies, Environment & Sustainable Development (HNS-RE2SD)** in Batna, Algeria, I built this project to take my **C programming** skills beyond standard console applications—combining low-level hardware interfacing, serial communication protocols, and real-time graphics rendering.

---

## ⚙️ System Architecture

```text
[HC-SR04 Ultrasonic + SG90 Servo] 
               │
               ▼ (GPIO & PWM)
        [Arduino Uno SMD] 
               │
               ▼ (USB Serial: "ANGLE,DISTANCE\n" @ 9600 baud)
    [Native C App + Raylib UI] ──► Real-Time Polar Radar Display
```

---

## 🛠️ Hardware Components
* **Microcontroller:** Arduino Uno DIP
* **Actuator:** SG90 Micro Servo Motor (180° sweep)
* **Sensor:** HC-SR04 Ultrasonic Distance Sensor
* **Alert Indicators (Optional):** Active Buzzer (5V) & Red LED (with 220Ω resistor)
* **Prototyping:** Breadboard & Male-to-Male / Male-to-Female Jumper Wires

---

## 🔌 Wiring & Pinout

| Component | Module Pin | Arduino Uno Pin |
| :--- | :--- | :--- |
| **SG90 Servo** | `GND` (Brown/Black) | `GND` |
| **SG90 Servo** | `VCC` (Red) | `5V` |
| **SG90 Servo** | `Signal` (Orange) | `D9` (PWM) |
| **HC-SR04 Ultrasonic** | `GND` | `GND` |
| **HC-SR04 Ultrasonic** | `VCC` | `5V` |
| **HC-SR04 Ultrasonic** | `Trig` | `D10` |
| **HC-SR04 Ultrasonic** | `Echo` | `D11` |

---

## 📂 Repository Structure

```text
SonarPulse-C/
├── firmware/
│   └── radar_scanner.ino     # Arduino firmware for servo sweep & ultrasonic ranging
├── software/
│   └── main.c                # Pure C application using Raylib & Serial API for radar rendering
├── hardware/
│   └── wiring_diagram.png    # Circuit schematic (coming soon)
├── LICENSE                   # MIT License
└── README.md                 # Project documentation
```

---

## 🚀 Getting Started

### 1. Upload Arduino Firmware
1. Open `firmware/radar_scanner.ino` in the **Arduino IDE**.
2. Select **Board:** `Arduino Uno` and the corresponding **COM Port**.
3. Click **Upload**.

### 2. Compile & Run the C Radar GUI
Make sure you have a C compiler (`gcc`) and **Raylib** installed on your machine:
```bash
git clone https://github.com
cd SonarPulse-C/software
gcc main.c -o radar -lraylib -lopengl32 -lgdi32 -lwinmm
./radar
```
*(Note: Update the `COM_PORT` macro inside `software/main.c` to match your Arduino's serial port).*

---

## 📸 Demo & Preview
> *Hardware prototype photos and live radar screen capture will be added here once assembly is complete.*

---

## 👨‍💻 Author
**LEBBAL-CHARAF-EDDINE**
1st-Year Computer Science Student at **HNS-RE2SD (Batna, Algeria)**  
[![LinkedIn](https://shields.io)](https://linkedin.com/charaf-eddine-lebbal-174476449)


## 📄 License
This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.



