#!/usr/bin/env python3
"""
M-PLC Python Example - For Installed SDK
"""

import sys
import os

# Get the SDK root directory (where this script is located)
# Script is in: SDK_ROOT\examples\Python\
script_dir = os.path.dirname(os.path.abspath(__file__))
sdk_root = os.path.dirname(os.path.dirname(script_dir))  # Go up 2 levels to SDK root

# The python module is in: SDK_ROOT\python\
python_path = os.path.join(sdk_root, 'python')

# Add to Python path
sys.path.insert(0, python_path)

# Add to PATH for DLL loading
os.environ['PATH'] = python_path + os.pathsep + os.environ.get('PATH', '')

print(f"SDK Root: {sdk_root}")
print(f"Python Path: {python_path}")
print()

try:
    import mplc
    print("✅ mplc module loaded successfully!")
    print(f"   Module path: {mplc.__file__}")
except ImportError as e:
    print(f"Error: Cannot import mplc module - {e}")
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
    params.ip_address = "192.168.2.4"  # Change to your PLC's IP
    params.port = 501
    params.timeout_ms = 3000
    params.retry_count = 3
    params.station_id = 1
    
    print(f"Connection: {params.ip_address}:{params.port}")
    print()
    
    # Display constants
    print("Constants:")
    print(f"  DEVICE_X = 0x{mplc.DEVICE_X:02X}")
    print(f"  DEVICE_Y = 0x{mplc.DEVICE_Y:02X}")
    print(f"  DEVICE_M = 0x{mplc.DEVICE_M:02X}")
    print()
    
    try:
        print(f"Connecting...")
        client.connect(params)
        print("✅ Connected to PLC!")
        
        # Read register
        value = client.read_register(100)
        print(f"D100 = {value}")
        
        # Write register
        client.write_register(200, 12345)
        print("D200 = 12345 written")
        
        # Batch read
        values = client.read_registers(100, 5)
        print(f"D100-D104: {values}")
        
        client.disconnect()
        print("Disconnected")
        
    except mplc.PlcException as e:
        print(f"PLC Error: {e} (This is expected if no PLC connected)")
    
    print()
    print("Done!")
    return 0

if __name__ == "__main__":
    sys.exit(main())