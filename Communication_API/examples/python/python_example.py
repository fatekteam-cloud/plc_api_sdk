#!/usr/bin/env python3
"""
M-PLC Python SDK Example
Demonstrates the ASCII protocol (FBs Series) over Serial/USB and
the Binary protocol (M Series) over Ethernet.
"""

import sys
import os
import struct

script_dir = os.path.dirname(os.path.abspath(__file__))
sdk_root   = os.path.dirname(os.path.dirname(script_dir))
python_path = os.path.join(sdk_root, 'python')

sys.path.insert(0, python_path)
os.environ['PATH'] = python_path + os.pathsep + os.environ.get('PATH', '')

try:
    import mplc
    print("mplc module loaded successfully!")
except ImportError as e:
    print(f"Error: Cannot import mplc module - {e}")
    print()
    print("Make sure python_example.py, mplc.pyd and the native DLLs")
    print("(client_lib.dll, packet_maker.dll, ascii_protocol.dll)")
    print("are all in the SAME directory.")
    print()
    print(f"Current script directory: {__file__}")
    print(f"Python search path: {sys.path}")
    sys.exit(1)


def print_separator(title):
    print("\n" + "=" * 60)
    print(f"  {title}")
    print("=" * 60)


def connect(client):
    """Interactive connection using the primitive-only connect methods."""
    print("\nConnection Options:")
    print("  1. Ethernet (TCP/IP)         — typically M Series / Binary")
    print("  2. Serial   (physical COM)   — FBs Series / ASCII")
    print("  3. USB      (USB-to-Serial)  — FBs Series / ASCII")
    choice = input("Choose (1-3): ").strip()

    if choice == '1':
        print("\n--- Ethernet Connection ---")
        ip = input("IP address [192.168.1.100]: ").strip() or "192.168.1.100"
        port_in = input("Port [500]: ").strip()
        port = int(port_in) if port_in else 500
        stn_in = input("Station ID [1]: ").strip()
        station = int(stn_in) if stn_in else 1
        
        print(f"\nConnecting to {ip}:{port}...")
        if hasattr(mplc, 'ProtocolType'):
            # COMBINED build — ask the user which protocol
            proto_in = input("Protocol (B=Binary M / A=ASCII FBs) [B]: ").strip().upper()
            protocol = mplc.ProtocolType.ASCII if proto_in == 'A' else mplc.ProtocolType.BINARY
            client.connect_ethernet(ip, port, station_id=station,
                                    timeout_ms=3000, protocol=protocol)
        else:
            # Single-protocol build — protocol is fixed at compile time
            print(f"Protocol: {mplc.PROTOCOL_NAME}")
            client.connect_ethernet(ip, port, station_id=station,
                                    timeout_ms=3000)
        return

    if choice in ('2', '3'):
        label = "Serial" if choice == '2' else "USB"
        print(f"\n--- {label} Connection ---")

        port = input("COM port [COM7]: ").strip() or "COM7"
        baud_in = input("Baud rate (9600/19200/38400/57600/115200) [9600]: ").strip()
        baud = int(baud_in) if baud_in else 9600
        db_in = input("Data bits (7 or 8) [7]: ").strip()
        data_bits = int(db_in) if db_in else 7
        sb_in = input("Stop bits (1 or 2) [1]: ").strip()
        stop_bits = int(sb_in) if sb_in else 1
        parity_in = input("Parity (N/E/O) [E]: ").strip().upper()
        parity = parity_in[0] if parity_in else 'E'

        print(f"\nConnecting to {port} at {baud} {data_bits}{parity}{stop_bits}...")
        # USB and Serial both route to the same method — the OS decides
        # whether the COM port is physical or virtual.
        if hasattr(mplc, 'ProtocolType'):
            # COMBINED build — ask the user which protocol
            proto_in = input("Protocol (A=ASCII FBs / B=Binary M) [A]: ").strip().upper()
            protocol = mplc.ProtocolType.BINARY if proto_in == 'B' else mplc.ProtocolType.ASCII
            client.connect_serial(port, baud, data_bits, stop_bits, parity,
                                  station_id=1, timeout_ms=3000, protocol=protocol)
        else:
            # Single-protocol build — protocol is fixed at compile time
            print(f"Protocol: {mplc.PROTOCOL_NAME}")
            client.connect_serial(port, baud, data_bits, stop_bits, parity,
                                  station_id=1, timeout_ms=3000)
        return

    raise mplc.PlcException("Invalid connection choice")


def main():
    print("=" * 60)
    print("  M-PLC Python SDK Example")
    print("=" * 60)

    client = mplc.Client()
    print("Client created")

    try:
        connect(client)
        print(f"Protocol: {client.protocol_name()}")
        print("Connected.")

        # ====================================================================
        # Loopback (safest first test)
        # ====================================================================
        print_separator("Loopback Test")
        sent = list(b"Hello M-PLC!")
        received = client.loopback_test(sent)
        text = bytes(received).decode('ascii', errors='replace')
        print(f"  Sent:     'Hello M-PLC!'")
        print(f"  Received: '{text}'")
        print(f"  Result:   {'PASS' if text == 'Hello M-PLC!' else 'MISMATCH'}")

        # ====================================================================
        # 16-bit Registers (D)
        # ====================================================================
        print_separator("16-bit Registers")

        d100 = client.read_uint16(mplc.ExtendedDeviceType.D, 100)
        print(f"  D100 = {d100}")

        client.write_uint16(mplc.ExtendedDeviceType.D, 200, 12345)
        print("  D200 <- 12345")

        d200 = client.read_uint16(mplc.ExtendedDeviceType.D, 200)
        print(f"  D200 = {d200} ({'OK' if d200 == 12345 else 'MISMATCH'})")

        batch = client.read_registers_ex(mplc.ExtendedDeviceType.D, 100, 5)
        print(f"  D100..D104: {batch}")

        # ====================================================================
        # 32-bit Registers (DD)
        # ====================================================================
        print_separator("32-bit Registers")

        client.write_uint32(mplc.ExtendedDeviceType.DD, 100, 0x12345678)
        print("  DD100 <- 0x12345678")

        dd100 = client.read_uint32(mplc.ExtendedDeviceType.DD, 100)
        print(f"  DD100 = 0x{dd100:08X} ({'OK' if dd100 == 0x12345678 else 'MISMATCH'})")

        # ====================================================================
        # Floats (IEEE 754)
        # ====================================================================
        print_separator("Floats (IEEE 754)")

        client.write_float(mplc.ExtendedDeviceType.DD, 200, 123.456)
        print("  DD200 <- 123.456")

        v = client.read_float(mplc.ExtendedDeviceType.DD, 200)
        print(f"  DD200 = {v:.6f} ({'OK' if abs(v - 123.456) < 0.001 else 'MISMATCH'})")

        client.write_float("DR300", 3.14159)
        print("  DR300 <- 3.14159")

        pi = client.read_float("DR300")
        print(f"  DR300 = {pi:.6f} ({'OK' if abs(pi - 3.14159) < 0.0001 else 'MISMATCH'})")

        # ====================================================================
        # Discrete
        # ====================================================================
        print_separator("Discrete Bits")

        y0 = client.read_discrete(mplc.DeviceType.Y, 0)
        print(f"  Y0 = {'ON' if y0 else 'OFF'}")

        client.write_discrete(mplc.DeviceType.Y, 0, True)
        print("  Y0 <- ON")

        y0b = client.read_discrete(mplc.DeviceType.Y, 0)
        print(f"  Y0 = {'ON' if y0b else 'OFF'} ({'OK' if y0b else 'MISMATCH'})")

        # ====================================================================
        # String Addresses
        # ====================================================================
        print_separator("String Addresses")

        client.write_uint16("D500", 999)
        print("  D500 <- 999")
        print(f"  D500 = {client.read_uint16('D500')}")

        client.write_uint32("DD500", 0xDEADBEEF)
        print("  DD500 <- 0xDEADBEEF")
        print(f"  DD500 = 0x{client.read_uint32('DD500'):08X}")

        # ====================================================================
        # Batch mixed read
        # ====================================================================
        print_separator("Batch Read")

        addresses = ["D100", "D200", "DD100", "D500"]
        values = client.read_multiple(addresses)
        for addr, val in zip(addresses, values):
            print(f"    {addr} = {val} (0x{val:X})")

        # ====================================================================
        # System Status
        # ====================================================================
        print_separator("System Status")
        print(client.get_system_status())

        client.disconnect()
        print("\nDisconnected.")

    except mplc.PlcException as e:
        print(f"\nPLC Error: {e}")
        return 1

    print("\nDone!")
    return 0


if __name__ == "__main__":
    sys.exit(main())