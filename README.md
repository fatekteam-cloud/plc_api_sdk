# M-PLC Communication SDK
[![Tests](https://img.shields.io/badge/tests-8%2F8-brightgreen)]()
[![Version](https://img.shields.io/badge/version-1.0.0-blue)]()

Professional communication SDK for Fatek M-Series PLCs.
‼️‼️Still under development and Researching ‼️‼️

## Features

- ✅ Pure C/C++ (no Qt dependencies)
- ✅ Cross-platform (Windows, Linux)
- ✅ C, C++, C#, Python APIs
- ✅ String address parser ("D100", "M0", "X10")
- ✅ Data types (Float, DWord, Int, etc.)
- ✅ Bulk operations
- ✅ Real-time subscriptions with callbacks
- ✅ Connection/Error callbacks
- ✅ Thread-safe
- ✅ Unit tested (8 tests)

## Quick Start

### C API
```c
    #include "plc_client.h"

    PlcClient* client = plc_client_create();
    ConnectionParams params = {"192.168.1.100", 500, 3000, 3, 1};
    plc_client_connect(client, &params);

    uint32_t value;
    plc_client_read_string(client, "D100", &value);
    printf("D100 = %u\n", value);
    plc_client_destroy(client);
```
---
### C++ API
```cpp
    #include "MPlcClient.hpp"

    MPlc::Client client;
    MPlc::ConnectionParams params;
    params.ipAddress = "192.168.1.100";
    client.connect(params);

    auto value = client.read("D100");
    std::cout << "D100 = " << value << std::endl;
```
---
### C# API
```c#
    using var client = new PlcClient();
    var params = new ConnectionParams { ipAddress = "192.168.1.100" };
    client.Connect(params);
    ushort value = client.ReadRegister(100);
    Console.WriteLine($"D100 = {value}");
```
---
### Python API
```python
    import mplc

    client = mplc.Client()
    params = mplc.ConnectionParams()
    params.ip_address = "192.168.1.100"
    client.connect(params)
    value = client.read_register(100)
    print(f"D100 = {value}")
```

### Building the Project
- Open the Project directory in your desired IDE
- Then run the commands:
```
    mkdir build  
    cd build
    cmake .. -DCMAKE_BUILD_TYPE=Release
    cmake --build . --config Release
```
- This will build project dependencies and .dll files in the build folder.
- The .exe for the [test,examples] will be generated here.

### For the Test and check the Examples:
-  === The commands for Running C Tests ===
```
    # Run tests
    ctest -C Release --output-on-failure

    or

    # for the ctest to run [individually]
    .\bin\test_crc.exe
    .\bin\test_protocol.exe
    .\bin\test_discrete.exe
    .\bin\test_random.exe
    .\bin\test_control.exe
    .\bin\test_enable_loopback.exe
    .\bin\test_address_parser.exe
    .\bin\test_data_types.exe  
```
-  === The commands for Running C Examples Tests ===
```
    .\bin\basic_read.exe
    .\bin\basic_write.exe
    .\bin\batch_operations.exe
    .\bin\discrete_operations.exe
    .\bin\enable_status.exe
    .\bin\loopback_test.exe
    .\bin\plc_control.exe
    .\bin\random_access.exe
    .\bin\test_real_plc.exe
```
- === The commands for Running C++ Examples Tests ===
```
    .\bin\cpp_example.exe
```

- === The commands for Testing Python ===
```
    inside build folder run 
    - "cd bin"
    run:  python -c "import mplc; print('Python module loaded successfully')" 
    python python_example.py
```

- === The command for Testing Csharp and setup ====

```
    cd ../..
    mkdir csharp_bindings\lib -Force
    copy build\bin\*.dll csharp_bindings\lib\

    cd csharp_bindings
    dotnet build -c Release
    dotnet run --no-build -c Release
```

### Generating the Documentation Process for whole API
- In the project folder [DoxyFile] is there which creates a html file for the proper browser based document.
```
    in Project folder open cmd prompt and run :
        `doxygen Doxyfile`
    "it will create a docs folder in the project directory which will have index.html documentation to run that: [paste this the same cmd prompt]"
        `start docs/html/index.html`
```


