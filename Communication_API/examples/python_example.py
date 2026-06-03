#!/usr/bin/env python3
"""
M-PLC Python Example - Complete with All Device Types and USB Support
Includes extensive float operations (DR as float, type conversion)
"""

import sys
import os
import struct

script_dir = os.path.dirname(os.path.abspath(__file__))
sdk_root = os.path.dirname(os.path.dirname(script_dir))
python_path = os.path.join(sdk_root, 'python')

sys.path.insert(0, python_path)
os.environ['PATH'] = python_path + os.pathsep + os.environ.get('PATH', '')

try:
    import mplc
    print("mplc module loaded successfully!")
except ImportError as e:
    print(f"Error: Cannot import mplc module - {e}")
    sys.exit(1)

def float_to_hex(f):
    """Convert float to hex representation"""
    return hex(struct.unpack('<I', struct.pack('<f', f))[0])

def hex_to_float(h):
    """Convert hex to float"""
    return struct.unpack('<f', struct.pack('<I', int(h, 16)))[0]

def print_separator(title):
    print("\n" + "=" * 50)
    print(f"  {title}")
    print("=" * 50)

def main():
    print("=" * 60)
    print("  M-PLC Python SDK Example - Complete Test")
    print("=" * 60)
    print()
    
    client = mplc.Client()
    print("Client created")
    
    # ========== Connection Selection ==========
    print("\nConnection Options:")
    print("  1. Ethernet")
    print("  2. Serial")
    print("  3. USB")
    
    choice = input("Choose (1-3): ").strip()
    
    try:
        if choice == '1':
            # Ethernet Connection
            params = mplc.ConnectionParams()
            params.ip_address = "192.168.2.4"
            params.port = 501
            params.timeout_ms = 3000
            params.retry_count = 3
            params.station_id = 1
            
            print(f"\nConnecting via Ethernet to {params.ip_address}:{params.port}...")
            client.connect(params)
            
        elif choice == '2' or choice == '3':
            # Serial or USB Connection
            params = mplc.ExtendedConnectionParams()
            params.type = mplc.ConnectionType.SERIAL if choice == '2' else mplc.ConnectionType.USB
            params.timeout_ms = 3000
            params.retry_count = 3
            params.station_id = 1
            
            port = input("Enter COM port (e.g., COM3): ").strip()
            params.serial.port_name = port
            
            baud_input = input("Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ").strip()
            params.serial.baud_rate = int(baud_input) if baud_input else 9600
            params.serial.data_bits = 8
            params.serial.stop_bits = 1
            params.serial.parity = 'N'
            
            conn_type = "Serial" if choice == '2' else "USB"
            print(f"\nConnecting via {conn_type} to {params.serial.port_name} at {params.serial.baud_rate} baud...")
            client.connect_ex(params)
        
        print("Connected to PLC!")
        
        # ========== Basic Register Operations (16-bit) ==========
        print_separator("16-bit Register Operations")
        value = client.read_register(100)
        print(f"  D100 = {value}")
        
        client.write_register(200, 12345)
        print("  D200 = 12345 written")
        
        # ========== 16-bit Word Device Operations ==========
        print_separator("16-bit Word Device Operations")
        
        ws100 = client.read_uint16(mplc.ExtendedDeviceType.WS, 100)
        print(f"  WS100 = {ws100}")
        
        client.write_uint16(mplc.ExtendedDeviceType.WS, 200, 5678)
        print("  WS200 = 5678 written")
        
        rt50 = client.read_uint16(mplc.ExtendedDeviceType.RT, 50)
        print(f"  RT50 = {rt50}")
        
        # ========== 32-bit Register Operations (Unsigned) ==========
        print_separator("32-bit Register Operations (Unsigned)")
        
        dd100 = client.read_uint32(mplc.ExtendedDeviceType.DD, 100)
        print(f"  DD100 = {dd100} (0x{dd100:08X})")
        
        dr200 = client.read_uint32(mplc.ExtendedDeviceType.DR, 200)
        print(f"  DR200 = {dr200} (0x{dr200:08X})")
        
        # ========== Float Operations (IMPORTANT - MOST COMMON) ==========
        print_separator("Float Operations (IEEE 754)")
        
        # Example 1: Read DD100 as float
        dd100_float = client.read_float(mplc.ExtendedDeviceType.DD, 100)
        print(f"  DD100 as float = {dd100_float:.6f}")
        
        # Example 2: Write float to DD200
        client.write_float(mplc.ExtendedDeviceType.DD, 200, 123.456)
        print("  DD200 = 123.456 written as float")
        
        # Verify by reading back
        verify_float = client.read_float(mplc.ExtendedDeviceType.DD, 200)
        print(f"  DD200 read back = {verify_float:.6f}")
        
        # Example 3: Read DR300 as float (Double Register interpreted as float)
        dr300_float = client.read_float(mplc.ExtendedDeviceType.DR, 300)
        print(f"  DR300 as float = {dr300_float:.6f}")
        
        # Example 4: Write float to DR400
        client.write_float(mplc.ExtendedDeviceType.DR, 400, 789.012)
        print("  DR400 = 789.012 written as float")
        
        # Example 5: Write float to DF500
        client.write_float(mplc.ExtendedDeviceType.DF, 500, -987.654)
        print("  DF500 = -987.654 written as float")
        
        # ========== DR as Float (MOST COMMON USE CASE) ==========
        print_separator("DR Register as Float (Most Common Use Case)")
        
        # Read DR100 as float using string address (simplest)
        dr100_float = client.read_float("DR100")
        print(f"  DR100 as float = {dr100_float:.6f}")
        
        # Write float to DR200 using string address
        client.write_float("DR200", 3.14159)
        print("  DR200 = 3.14159 written as float")
        
        # Verify
        dr200_verify = client.read_float("DR200")
        print(f"  DR200 read back = {dr200_verify:.6f}")
        
        # Write float to DF300
        client.write_float("DF300", 2.71828)
        print("  DF300 = 2.71828 written as float")
        
        # ========== Type Conversion Examples ==========
        print_separator("Type Conversion Examples")
        
        # Write hex value (0x40490FDB = 3.14159) to DD600, then read as float
        client.write_uint32(mplc.ExtendedDeviceType.DD, 600, 0x40490FDB)
        pi_value = client.read_float(mplc.ExtendedDeviceType.DD, 600)
        print(f"  DD600 as float (from hex 0x40490FDB) = {pi_value:.6f}")
        
        # Write float to DR700, then read raw hex
        client.write_float(mplc.ExtendedDeviceType.DR, 700, 123.456)
        raw_hex = client.read_uint32(mplc.ExtendedDeviceType.DR, 700)
        print(f"  DR700 raw hex = 0x{raw_hex:08X}")
        
        # ========== String Address Operations ==========
        print_separator("String Address Operations")
        
        d100 = client.read_uint16("D100")
        print(f"  D100 (string) = {d100}")
        
        ws100 = client.read_uint16("WS100")
        print(f"  WS100 (string) = {ws100}")
        
        dd100 = client.read_uint32("DD100")
        print(f"  DD100 (string) = {dd100}")
        
        # ========== Batch Operations ==========
        print_separator("Batch Operations")
        
        addresses = ["D100", "D200", "WS100", "DD100", "DR200", "RT50"]
        multi_values = client.read_multiple(addresses)
        print("  Batch read results:")
        for addr, val in zip(addresses, multi_values):
            print(f"    {addr} = {val}")
        
        # ========== Extended 32-bit Device Operations ==========
        print_separator("Extended 32-bit Device Operations")
        
        dwx100 = client.read_uint32(mplc.ExtendedDeviceType.DWX, 100)
        print(f"  DWX100 = {dwx100}")
        
        client.write_uint32(mplc.ExtendedDeviceType.DWM, 200, 0xABCD1234)
        print("  DWM200 = 0xABCD1234 written")
        
        drt100_float = client.read_float(mplc.ExtendedDeviceType.DRT, 100)
        print(f"  DRT100 as float = {drt100_float:.6f}")
        
        # ========== System Status ==========
        print_separator("PLC System Status")
        
        status = client.get_system_status()
        print(f"  RUN: {'RUNNING' if status.is_running else 'STOPPED'}")
        print(f"  Battery: {'LOW' if status.battery_low else 'OK'}")
        print(f"  SD Card: {'Present' if status.memory_card_present else 'None'}")
        print(f"  WDT: {'TIMEOUT' if status.watchdog_timeout else 'OK'}")
        
        client.disconnect()
        print("\nDisconnected from PLC")
        
    except mplc.PlcException as e:
        print(f"PLC Error: {e}")
    
    print("\nDone!")
    return 0

if __name__ == "__main__":
    sys.exit(main())