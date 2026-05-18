#!/usr/bin/env python3
"""
M-PLC Python Example - With Typed Operations
"""

import sys
import os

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

def main():
    print("=" * 50)
    print("M-PLC Python SDK Example")
    print("=" * 50)
    print()
    
    client = mplc.Client()
    print("Client created")
    
    params = mplc.ConnectionParams()
    params.ip_address = "192.168.2.4"
    params.port = 501
    params.timeout_ms = 3000
    params.retry_count = 3
    params.station_id = 1
    
    print(f"Connection: {params.ip_address}:{params.port}")
    print()
    
    try:
        client.connect(params)
        print("Connected to PLC!")
        
        # ========== Basic Operations ==========
        print("\n--- Basic Register Operations ---")
        value = client.read_register(100)
        print(f"D100 = {value}")
        
        client.write_register(200, 12345)
        print("D200 = 12345 written")
        
        values = client.read_registers(100, 5)
        print(f"D100-D104: {values}")
        
        # ========== Typed Operations ==========
        print("\n--- Typed Operations ---")
        
        # Read 32-bit unsigned using extended device type
        dd100 = client.read_uint32(mplc.ExtendedDeviceType.DD, 100)
        print(f"DD100 = {dd100}")
        
        # Read float
        dd200 = client.read_float(mplc.ExtendedDeviceType.DD, 200)
        print(f"DD200 = {dd200}")
        
        # Read bit
        m0 = client.read_bit(mplc.ExtendedDeviceType.M, 0)
        print(f"M0 = {'ON' if m0 else 'OFF'}")
        
        # Write float
        client.write_float(mplc.ExtendedDeviceType.DD, 300, 123.456)
        print("DD300 = 123.456 written")
        
        # Write 32-bit unsigned
        client.write_uint32(mplc.ExtendedDeviceType.DD, 400, 0x12345678)
        print("DD400 = 0x12345678 written")
        
        # ========== String Address Typed Operations ==========
        print("\n--- String Address Typed Operations ---")
        
        plc_val = client.read_typed("D500")
        if plc_val.is_word():
            print(f"D500 = {plc_val.as_word()}")
        
        client.write_typed("DD600", mplc.PlcValue(987.654))
        print("DD600 = 987.654 written")
        
        # ========== System Status ==========
        status = client.get_system_status()
        print(f"\nPLC Status:")
        print(f"  RUN: {'RUNNING' if status.is_running else 'STOPPED'}")
        
        client.disconnect()
        print("\nDisconnected")
        
    except mplc.PlcException as e:
        print(f"PLC Error: {e}")
    
    print("\nDone!")
    return 0

if __name__ == "__main__":
    sys.exit(main())