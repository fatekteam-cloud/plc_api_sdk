#!/usr/bin/env python3
"""
M-PLC Python Example - Complete with All Device Types and USB Support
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
    print("✅ mplc module loaded successfully!")
except ImportError as e:
    print(f"❌ Error: Cannot import mplc module - {e}")
    sys.exit(1)

def main():
    print("=" * 60)
    print("  M-PLC Python SDK Example - Complete Test")
    print("=" * 60)
    print()
    
    client = mplc.Client()
    print("✅ Client created")
    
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
        
        print("✅ Connected to PLC!")
        
        # ========== Basic Register Operations (16-bit) ==========
        print("\n--- Basic Register Operations (16-bit) ---")
        value = client.read_register(100)
        print(f"D100 = {value}")
        
        client.write_register(200, 12345)
        print("D200 = 12345 written")
        
        values = client.read_registers(100, 5)
        print(f"D100-D104: {values}")
        
        # ========== Word Device Operations (16-bit Word) ==========
        print("\n--- Word Device Operations (WS/WT/WC) ---")
        
        # Read WS100 (Word Step)
        ws_value = client.read_uint16(mplc.ExtendedDeviceType.WS, 100)
        print(f"WS100 = {ws_value}")
        
        # Write WS200
        client.write_uint16(mplc.ExtendedDeviceType.WS, 200, 5678)
        print("WS200 = 5678 written")
        
        # Read WT50 (Word Timer)
        wt_value = client.read_uint16(mplc.ExtendedDeviceType.WT, 50)
        print(f"WT50 = {wt_value}")
        
        # ========== Typed Operations (32-bit) ==========
        print("\n--- Typed Operations (32-bit) ---")
        
        # Read 32-bit unsigned integer from DD100
        dd100 = client.read_uint32(mplc.ExtendedDeviceType.DD, 100)
        print(f"DD100 = {dd100} (0x{dd100:08X})")
        
        # Read float from DD200
        dd200 = client.read_float(mplc.ExtendedDeviceType.DD, 200)
        print(f"DD200 = {dd200}")
        
        # Read bit from M0
        m0 = client.read_bit(mplc.ExtendedDeviceType.M, 0)
        print(f"M0 = {'ON' if m0 else 'OFF'}")
        
        # Write float to DD300
        client.write_float(mplc.ExtendedDeviceType.DD, 300, 123.456)
        print("DD300 = 123.456 written")
        
        # Write 32-bit unsigned to DD400
        client.write_uint32(mplc.ExtendedDeviceType.DD, 400, 0x12345678)
        print("DD400 = 0x12345678 written")
        
        # ========== Extended 32-bit Device Operations ==========
        print("\n--- Extended 32-bit Device Operations (DWX/DWY/DWM/DWS/DWT/DWC/DRT/DRC) ---")
        
        # Read DWX100 (Double Word Input)
        dwx_value = client.read_uint32(mplc.ExtendedDeviceType.DWX, 100)
        print(f"DWX100 = {dwx_value}")
        
        # Write DWM200 (Double Word Internal)
        client.write_uint32(mplc.ExtendedDeviceType.DWM, 200, 0xABCD1234)
        print("DWM200 = 0xABCD1234 written")
        
        # Read DRT100 (Double Retentive Timer)
        drt_value = client.read_uint32(mplc.ExtendedDeviceType.DRT, 100)
        print(f"DRT100 = {drt_value}")
        
        # Write float to DWS300
        client.write_float(mplc.ExtendedDeviceType.DWS, 300, 789.012)
        print("DWS300 = 789.012 written")
        
        # ========== String Address Typed Operations ==========
        print("\n--- String Address Typed Operations ---")
        
        plc_val = client.read_typed("D500")
        if plc_val.is_word():
            print(f"D500 = {plc_val.as_word()}")
        
        client.write_typed("DD600", mplc.PlcValue(987.654))
        print("DD600 = 987.654 written")
        
        client.write_typed("WS300", mplc.PlcValue(4321))
        print("WS300 = 4321 written")
        
        client.write_typed("DWX400", mplc.PlcValue(0xDEADBEEF))
        print("DWX400 = 0xDEADBEEF written")
        
        # ========== Batch Operations ==========
        print("\n--- Batch Operations ---")
        
        addresses = ["D100", "D200", "WS100", "DD300"]
        multi_values = client.read_multiple(addresses)
        for addr, val in zip(addresses, multi_values):
            print(f"{addr} = {val}")
        
        # ========== Discrete Operations ==========
        print("\n--- Discrete Operations ---")
        
        y10 = client.read_discrete(mplc.DeviceType.Y, 10)
        print(f"Y10 = {'ON' if y10 else 'OFF'}")
        
        client.write_discrete(mplc.DeviceType.Y, 10, True)
        print("Y10 = ON set")
        
        # ========== System Status ==========
        status = client.get_system_status()
        print(f"\nPLC Status:")
        print(f"  RUN: {'RUNNING' if status.is_running else 'STOPPED'}")
        print(f"  Battery: {'LOW' if status.battery_low else 'OK'}")
        print(f"  SD Card: {'Present' if status.memory_card_present else 'None'}")
        
        # ========== Loopback Test ==========
        print("\n--- Loopback Test ---")
        test_data = b"Hello M-PLC!"
        response = client.loopback_test(test_data)
        print(f"Sent: {test_data}")
        print(f"Received: {response}")
        
        client.disconnect()
        print("\n✅ Disconnected from PLC")
        
    except mplc.PlcException as e:
        print(f"❌ PLC Error: {e}")
    
    print("\n✅ Done!")
    return 0

if __name__ == "__main__":
    sys.exit(main())