#!/usr/bin/env python3
"""
M-PLC Python Example
"""

import sys
import os

# Add the build directory with the renamed module
build_path = os.path.join(os.path.dirname(__file__), '..', 'build', 'python', 'Release')
sys.path.insert(0, build_path)

# Also add the parent directory in case
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'build', 'python'))

try:
    import mplc
    print("✅ mplc module loaded successfully!")
except ImportError as e:
    print(f"Error: Cannot import mplc module - {e}")
    print(f"Looking in: {build_path}")
    
    # List files to help debug
    if os.path.exists(build_path):
        print(f"\nFiles in {build_path}:")
        for f in os.listdir(build_path):
            print(f"  - {f}")
    else:
        print(f"Directory {build_path} does not exist!")
    sys.exit(1)

def main():
    print("=" * 50)
    print("M-PLC Python SDK Example")
    print("=" * 50)
    print()
    
    # Create client
    client = mplc.Client()
    print("✅ Client created")
    
    # Configure connection
    params = mplc.ConnectionParams()
    params.ip_address = "192.168.1.100"  # Change to your PLC's IP
    params.port = 500
    params.timeout_ms = 3000
    params.retry_count = 3
    params.station_id = 1
    
    print(f"Connection parameters configured for {params.ip_address}:{params.port}")
    print()
    
    # Display available constants
    print("Available constants:")
    print(f"  DEVICE_X = 0x{mplc.DEVICE_X:02X}")
    print(f"  DEVICE_Y = 0x{mplc.DEVICE_Y:02X}")
    print(f"  DEVICE_M = 0x{mplc.DEVICE_M:02X}")
    print(f"  REGISTER_D = 0x{mplc.REGISTER_D:02X}")
    print()
    
    # Note: This will fail if no PLC is connected
    print("Note: To connect to an actual PLC, uncomment the connection code")
    print("and set the correct IP address.")
    
    # Uncomment below to actually connect to a PLC
    """
    try:
        print(f"Connecting to {params.ip_address}...")
        client.connect(params)
        print("✅ Connected to PLC!")
        
        # Read a register
        value = client.read_register(100)
        print(f"D100 = {value}")
        
        # Write a register
        client.write_register(200, 12345)
        print("D200 = 12345 written")
        
        # Read multiple registers
        values = client.read_registers(100, 5)
        print(f"D100-D104: {values}")
        
        # Disconnect
        client.disconnect()
        print("Disconnected from PLC")
        
    except mplc.PlcException as e:
        print(f"PLC Error: {e}")
    """
    
    print()
    print("Done!")
    return 0

if __name__ == "__main__":
    sys.exit(main())