# **4. Multi-Language Bindings Overview**
[![Version](https://img.shields.io/badge/version-1.1.0-blue)]()

## Purpose

Validate language bindings for Python and C# to ensure the SDK works across different programming environments — across both binary and ASCII builds.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

---

## Part 1: Python Bindings

### Build modes

The `mplc.pyd` extension inherits the C library's build mode.

```powershell
# BINARY
cmake -S . -B build-binary -DFATEK_PROTOCOL=BINARY
cmake --build build-binary --config Release

# ASCII
cmake -S . -B build-ascii -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii --config Release

# COMBINED
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
```

### Implementation Code

```python
import mplc
import time

def test_python_bindings():
    print("=== Python Bindings Test ===")
    
    # Test 1: Module import + version
    print(f"✅ Module loaded: {mplc.__file__}")
    print(f"✅ Version: {mplc.__version__}")
    print(f"✅ Built for: {mplc.PROTOCOL_NAME}")
    
    # Test 2: Constants
    print(f"✅ DEVICE_X = 0x{mplc.DEVICE_X:02X}")
    print(f"✅ DEVICE_Y = 0x{mplc.DEVICE_Y:02X}")
    print(f"✅ DEVICE_M = 0x{mplc.DEVICE_M:02X}")
    
    # Test 3: Client creation
    client = mplc.Client()
    print("✅ Client created")
    
    # Test 4: Runtime protocol selection (COMBINED only)
    if hasattr(mplc, "ProtocolType"):
        client.set_protocol(mplc.ProtocolType.ASCII)
        print(f"✅ Protocol set to: {client.protocol_name()}")
    else:
        print(f"✅ Single-protocol build — protocol: {client.protocol_name()}")
    
    # Test 5: Connection parameters
    params = mplc.ConnectionParams()
    params.ip_address = "192.168.1.100"
    params.port = 500
    params.timeout_ms = 3000
    print("✅ Connection parameters configured")
    
    # Test 6: System status (will fail gracefully)
    try:
        client.connect(params)
        status = client.get_system_status()
        print(f"✅ PLC Status: Running={status.is_running}")
    except mplc.PlcException as e:
        print(f"⚠️ Expected error (no PLC): {e}")
    
    # Test 7: Callback subscription
    def on_change(address, value):
        print(f"  [Callback] {address} = {value}")
    
    handle = client.subscribe_register(100, on_change, 1000)
    print("✅ Subscription created")
    
    client.unsubscribe(handle)
    print("✅ Unsubscribed")
    
    client.disconnect()
    print("✅ Disconnected")
    
    print("\n✅ All Python bindings tests passed!")

if __name__ == "__main__":
    test_python_bindings()
```

### Expected Output — Binary build
```text
    === Python Bindings Test ===
    ✅ Module loaded: ...\build-binary\python\mplc.pyd
    ✅ Version: 1.5.0
    ✅ Built for: Binary (M Series)
    ✅ DEVICE_X = 0x58
    ✅ DEVICE_Y = 0x59
    ✅ DEVICE_M = 0x4D
    ✅ Client created
    ✅ Single-protocol build — protocol: Binary (M Series)
    ✅ Connection parameters configured
    ⚠️ Expected error (no PLC): Connection failed: Connection failed
    ✅ Subscription created
    ✅ Unsubscribed
    ✅ Disconnected

    ✅ All Python bindings tests passed!
```

### Expected Output — COMBINED build (with set_protocol called)
```text
    === Python Bindings Test ===
    ✅ Module loaded: ...\build-combined\python\mplc.pyd
    ✅ Version: 1.5.0
    ✅ Built for: Binary + ASCII (Combined)
    ✅ DEVICE_X = 0x58
    ✅ Client created
    ✅ Protocol set to: ASCII (FBs Series)
    ✅ Connection parameters configured
    ⚠️ Expected error (no PLC): Connection failed: Connection failed
    ✅ Subscription created
    ✅ Unsubscribed
    ✅ Disconnected

    ✅ All Python bindings tests passed!
```

### Run Command
```powershell
cd build-binary\python
python -c "import mplc; print('✅ Python works:', mplc.PROTOCOL_NAME)"
python ..\..\examples\python\python_example.py

cd ..\..\build-ascii\python
python -c "import mplc; print('✅ Python works:', mplc.PROTOCOL_NAME)"
python ..\..\examples\python\python_example.py
```
---
## Part 2: C# Bindings

### Native DLL staging (required before `dotnet build`)

The C# assembly P/Invokes into `client_lib.dll` and the protocol DLL matching its build mode. Stage them first:

```powershell
New-Item -ItemType Directory csharp_bindings\lib -Force
Copy-Item build-binary\bin\client_lib.dll      tools\MPlcDebugTool\bin\ -Force
Copy-Item build-binary\bin\client_lib.dll      csharp_bindings\lib\
Copy-Item build-binary\bin\packet_maker.dll    csharp_bindings\lib\
Copy-Item build-ascii\bin\ascii_protocol.dll   csharp_bindings\lib\
```

### Implementation Code
```csharp
    using System;
    using System.Threading;
    using MPlc;

    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("=== C# Bindings Test ===");
            Console.WriteLine($"✅ Build: {MPlcBuildInfo.ProtocolName} (BuildId={MPlcBuildInfo.BuildId})");
            
            using (var client = new PlcClient())
            {
                Console.WriteLine("✅ Client created (IDisposable)");
                
                Console.WriteLine($"✅ Active protocol: {client.ProtocolName()}");
                
#if FATEK_HAS_BOTH_PROTOCOLS
                // Runtime protocol selection is available only in COMBINED builds
                client.SetProtocol(ProtocolType.ASCII);
                Console.WriteLine($"✅ Protocol set to: {client.ProtocolName()}");
#endif
                
                // Connection parameters
                var ethParams = new ExtendedConnectionParams
                {
                    type = ConnectionType.ETHERNET,
                    ipAddress = "192.168.1.100",
                    port = 500,
                    timeoutMs = 3000,
                    retryCount = 3,
                    stationId = 1
                };
                Console.WriteLine("✅ Connection parameters configured");
                
                try
                {
                    client.ConnectEthernet(ethParams.ipAddress, ethParams.port,
                                            ethParams.stationId, ethParams.timeoutMs);
                    Console.WriteLine("✅ Connected!");
                    
                    ushort value = client.ReadUInt16(ExtendedDeviceType.D, 100);
                    Console.WriteLine($"✅ Read register: D100 = {value}");
                    
                    client.WriteUInt16(ExtendedDeviceType.D, 200, 12345);
                    Console.WriteLine("✅ Write register: D200 = 12345");
                    
                    var status = client.GetSystemStatus();
                    Console.WriteLine($"✅ System Status: Running={status.IsRunning}");
                    
                    client.Disconnect();
                    Console.WriteLine("✅ Disconnected");
                }
                catch (PlcException e)
                {
                    Console.WriteLine($"⚠️ Expected error (no PLC): {e.Message}");
                }
            }
            
            Console.WriteLine("\n✅ All C# bindings tests passed!");
        }
    }
```

### Expected Output — Binary assembly
```sh
    === C# Bindings Test ===
    ✅ Build: Binary (M Series) (BuildId=0)
    ✅ Client created (IDisposable)
    ✅ Active protocol: Binary (M Series)
    ✅ Connection parameters configured
    ⚠️ Expected error (no PLC): Ethernet connection failed: Connection failed

    ✅ All C# bindings tests passed!
```

### Expected Output — ASCII assembly
```sh
    === C# Bindings Test ===
    ✅ Build: ASCII (FBs Series) (BuildId=1)
    ✅ Client created (IDisposable)
    ✅ Active protocol: ASCII (FBs Series)
    ✅ Connection parameters configured
    ⚠️ Expected error (no PLC): Ethernet connection failed: Connection failed

    ✅ All C# bindings tests passed!
```

### Build & Run Commands
```powershell
cd csharp_bindings

# Binary assembly
dotnet build -c Release -p:FATEK_PROTOCOL=BINARY
dotnet run   --no-build -c Release

# ASCII assembly
dotnet build -c Release -p:FATEK_PROTOCOL=ASCII
dotnet run   --no-build -c Release
```

## Summary
| Language	  |Import Statement  |  Build modes  |  	Status     |
|-------------|------------------|---------------|-----------------|
| Python	  | import mplc	     | build-binary, build-ascii, build-combined |    ✅ Working  |
| C#	      | using MPlc;	     | -p:FATEK_PROTOCOL=BINARY, -p:FATEK_PROTOCOL=ASCII |    ✅ Working  |

## Requirements
### Python
- Python 3.8+
- No additional packages required (DLLs included)
- The `mplc.pyd` module from the matching build directory must be on `PYTHONPATH`

### C#
- .NET 8.0+ or .NET 10.0+
- Platform target: x64
- Native DLLs staged in `csharp_bindings\lib\`:
    - `client_lib.dll` (from either build)
    - `packet_maker.dll` (from `build-binary\bin\`)
    - `ascii_protocol.dll` (from `build-ascii\bin\`)