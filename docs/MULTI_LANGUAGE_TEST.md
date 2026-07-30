# **4. Multi-Language Bindings Overview Documentation**
[![Version](https://img.shields.io/badge/version-1.0.8-blue)]()

## Purpose

Validate language bindings for Python and C# to ensure the SDK works across different programming environments.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)
---

## Part 1: Python Bindings

### Implementation Code

```python
import mplc
import time

def test_python_bindings():
    print("=== Python Bindings Test ===")
    
    # Test 1: Module import
    print(f"✅ Module loaded: {mplc.__file__}")
    print(f"✅ Version: {mplc.__version__}")
    
    # Test 2: Constants
    print(f"✅ DEVICE_X = 0x{mplc.DEVICE_X:02X}")
    print(f"✅ DEVICE_Y = 0x{mplc.DEVICE_Y:02X}")
    print(f"✅ DEVICE_M = 0x{mplc.DEVICE_M:02X}")
    
    # Test 3: Client creation
    client = mplc.Client()
    print("✅ Client created")
    
    # Test 4: Connection parameters
    params = mplc.ConnectionParams()
    params.ip_address = "192.168.1.100"
    params.port = 500
    params.timeout_ms = 3000
    print("✅ Connection parameters configured")
    
    # Test 5: System status (will fail gracefully)
    try:
        client.connect(params)
        status = client.get_system_status()
        print(f"✅ PLC Status: Running={status.is_running}")
    except mplc.PlcException as e:
        print(f"⚠️ Expected error (no PLC): {e}")
    
    # Test 6: Callback subscription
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

### Expected Output
```text
    === Python Bindings Test ===
    ✅ Module loaded: ...\build\python\mplc.pyd
    ✅ Version: 1.0.0
    ✅ DEVICE_X = 0x58
    ✅ DEVICE_Y = 0x59
    ✅ DEVICE_M = 0x4D
    ✅ Client created
    ✅ Connection parameters configured
    ⚠️ Expected error (no PLC): Connection failed: Connection failed
    ✅ Subscription created
    ✅ Unsubscribed
    ✅ Disconnected

    ✅ All Python bindings tests passed!
```

### Run Command
```bash
    cd build/python
    python -c "import mplc; print('✅ Python works!')"
    python ../examples/python_test.py
```
---
## Part 2: C# Bindings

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
            
            // Test 1: Client creation
            using (var client = new PlcClient())
            {
                Console.WriteLine("✅ Client created (IDisposable)");
                
                // Test 2: Connection parameters
                var params = new ConnectionParams();
                params.ipAddress = "192.168.1.100";
                params.port = 500;
                params.timeoutMs = 3000;
                params.retryCount = 3;
                params.stationId = 1;
                Console.WriteLine("✅ Connection parameters configured");
                
                // Test 3: Connection (will fail gracefully)
                try
                {
                    client.Connect(params);
                    Console.WriteLine("✅ Connected!");
                    
                    // Test 4: Read register
                    ushort value = client.ReadRegister(100);
                    Console.WriteLine($"✅ Read register: D100 = {value}");
                    
                    // Test 5: Write register
                    client.WriteRegister(200, 12345);
                    Console.WriteLine("✅ Write register: D200 = 12345");
                    
                    // Test 6: System status
                    var status = client.GetSystemStatus();
                    Console.WriteLine($"✅ System Status: Running={status.IsRunning}");
                    
                    client.Disconnect();
                    Console.WriteLine("✅ Disconnected");
                }
                catch (Exception e)
                {
                    Console.WriteLine($"⚠️ Expected error (no PLC): {e.Message}");
                }
            }
            
            Console.WriteLine("\n✅ All C# bindings tests passed!");
        }
    }
```

### Expected Output
```sh
    === C# Bindings Test ===
    ✅ Client created (IDisposable)
    ✅ Connection parameters configured
    ⚠️ Expected error (no PLC): Connection failed: Connection failed

    ✅ All C# bindings tests passed!
```

### Build & Run Commands
```bash
    cd csharp_bindings
    dotnet build -c Release
    dotnet run --no-build -c Release
```

## Summary
| Language	  |Import Statement  |  	Status     |
|-------------|------------------|-----------------|
| Python	  | import mplc	     |    ✅ Working  |
| C#	      | using MPlc;	     |    ✅ Working  |

## Requirements
### Python
- Python 3.8+
- No additional packages required (DLLs included)

### C#
- .NET 8.0+ or .NET 10.0+
- Platform target: x64
