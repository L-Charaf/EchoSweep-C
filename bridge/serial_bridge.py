#!/usr/bin/env python3
"""
EchoSweep-C Radar System - Serial-to-File Bridge
------------------------------------------------
Reads "angle,distance." packets from the Arduino over USB Serial at 115200 baud
and writes the latest reading atomically to `radar_data.txt`.

Why a file bridge?
On Windows, including both <windows.h> (for Win32 COM port APIs) and "raylib.h"
causes severe symbol name collisions (CloseWindow, DrawText, Rectangle, ShowCursor).
Offloading serial I/O to this Python bridge keeps the C/Raylib GUI 100% portable
and free of Windows-specific headers.

Usage:
    python bridge/serial_bridge.py COM3
    python bridge/serial_bridge.py /dev/ttyACM0
"""

import argparse
import os
import sys
import time

try:
    import serial
except ImportError:
    print(
        "[ERROR] pyserial is not installed. Run: pip install pyserial",
        file=sys.stderr,
    )
    sys.exit(1)


DEFAULT_BAUD = 115200
DEFAULT_OUTPUT = "radar_data.txt"


def atomic_write(output_path: str, payload: str) -> None:
    """
    Writes telemetry to a temporary file and atomically swaps it into place so
    the C Raylib loop never reads a partially written file.
    """
    directory = os.path.dirname(os.path.abspath(output_path))
    if directory and not os.path.exists(directory):
        os.makedirs(directory, exist_ok=True)

    tmp_path = f"{output_path}.tmp"
    with open(tmp_path, "w", encoding="utf-8") as f:
        f.write(payload)
        f.flush()

    # Windows may briefly hold a read handle from the C process; retry briefly
    for _ in range(5):
        try:
            os.replace(tmp_path, output_path)
            return
        except PermissionError:
            time.sleep(0.002)


def parse_packet(raw_packet: str):
    """
    Validates and extracts (angle, distance) from a packet string like "90,45".
    Returns (angle, distance) tuple or None if malformed.
    """
    cleaned = raw_packet.strip().rstrip(".")
    if "," not in cleaned:
        return None

    parts = cleaned.split(",", 1)
    try:
        angle = int(parts[0].strip())
        distance = int(parts[1].strip())
    except ValueError:
        return None

    if not (0 <= angle <= 180) or distance < 0:
        return None

    return angle, distance


def run_bridge(port: str, baud: int, output_path: str) -> None:
    print(f"[EchoSweep-C Bridge] Connecting to {port} at {baud} baud...")
    try:
        ser = serial.Serial(port, baudrate=baud, timeout=1.0)
    except serial.SerialException as exc:
        print(f"[ERROR] Could not open serial port '{port}': {exc}", file=sys.stderr)
        sys.exit(1)

    # Opening serial resets Arduino Uno; wait briefly for bootloader handoff
    time.sleep(2.0)
    ser.reset_input_buffer()

    print(f"[EchoSweep-C Bridge] Streaming telemetry -> {os.path.abspath(output_path)}")
    print("[EchoSweep-C Bridge] Press Ctrl+C to stop.")

    buffer = bytearray()
    packet_count = 0

    try:
        while True:
            chunk = ser.read(ser.in_waiting or 1)
            if not chunk:
                continue

            for byte in chunk:
                if byte == ord("."):
                    raw = buffer.decode("ascii", errors="ignore")
                    buffer.clear()

                    parsed = parse_packet(raw)
                    if parsed is not None:
                        angle, distance = parsed
                        atomic_write(output_path, f"{angle},{distance}.\n")
                        packet_count += 1
                        if packet_count % 15 == 0:
                            status = (
                                "ALARM (<20cm)"
                                if distance < 20
                                else ("DETECT (<40cm)" if distance < 40 else "CLEAR")
                            )
                            print(
                                f"  Angle: {angle:3d} deg | Distance: {distance:3d} cm | {status}"
                            )
                else:
                    buffer.append(byte)
                    # Prevent unbounded buffer growth if stream has noise
                    if len(buffer) > 64:
                        buffer.clear()

    except KeyboardInterrupt:
        print("\n[EchoSweep-C Bridge] Shutting down cleanly.")
    finally:
        ser.close()


def main() -> None:
    parser = argparse.ArgumentParser(
        description="EchoSweep-C Serial-to-File Bridge for Arduino HC-SR04 Radar"
    )
    parser.add_argument(
        "port",
        help="Serial port name (e.g., COM3 on Windows or /dev/ttyACM0 on Linux)",
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=DEFAULT_BAUD,
        help=f"Serial baud rate (default: {DEFAULT_BAUD})",
    )
    parser.add_argument(
        "--output",
        default=DEFAULT_OUTPUT,
        help=f"Output file path (default: {DEFAULT_OUTPUT})",
    )
    args = parser.parse_args()
    run_bridge(args.port, args.baud, args.output)


if __name__ == "__main__":
    main()
