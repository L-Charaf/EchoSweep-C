import serial
import sys

def main():
    port = 'COM3'
    if len(sys.argv) > 1:
        port = sys.argv[1]
        
    try:
        ser = serial.Serial(port, 115200, timeout=1)
        print(f"Connected to Arduino on {port}")
    except:
        print(f"Could not connect to {port}. Please check the port.")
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