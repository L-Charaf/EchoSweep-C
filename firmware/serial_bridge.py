import serial
import time

def main():
    try:
        ser = serial.Serial('COM3', 115200, timeout=1)
        print("Connected to Arduino on COM3")
    except:
        print("Could not connect to COM3. Change the port if needed.")
        return

    while True:
        try:
            line = ser.readline().decode('utf-8').strip()
            if line and ',' in line:
                with open('radar_data.txt', 'w') as f:
                    f.write(line)
        except KeyboardInterrupt:
            break

    ser.close()

if __name__ == "__main__":
    main()