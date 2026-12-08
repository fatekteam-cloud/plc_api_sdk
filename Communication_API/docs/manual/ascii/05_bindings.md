# 5. C# and Python

The SDK ships language bindings that sit on top of the C++ wrapper. They are
delivered in a **separate folder from the C/C++ SDK**, because they are
optional and carry their own runtime dependencies.

## 5.1 Where the bindings live

```text
<install root>\
├── ASCII\x64\               <- C / C++ SDK (this package)
└── ..
<install binding root>\
└── ASCII\x64\
    ├── csharp\              MPlcSDK.dll + native DLLs
    ├── python\              mplc.pyd + native DLLs
    └── src\                 binding sources
```

The default installer places the C/C++ SDK under
`C:\Program Files\FATEK\PLC_SDK\ASCII\x64` and the bindings under
`C:\Program Files\FATEK\PLC_SDK_Bindings\ASCII\x64`.

!!! important "Native DLLs must sit next to the binding"
    Both bindings call into `client_lib.dll` and `ascii_protocol.dll`. Those
    DLLs are copied into the `csharp\` and `python\` folders for exactly this
    reason. If you move the binding elsewhere, move the DLLs with it.

## 5.2 C# (`MPlcSDK.dll`)

### Requirements

| Item | Requirement |
|---|---|
| .NET | .NET 8 or newer (the shipped example targets `net10.0`) |
| Platform | `x64` (or `x86` if you use the x86 package) — must match the native DLLs |
| Files needed at run time | `MPlcSDK.dll`, `client_lib.dll`, `ascii_protocol.dll` |

### Referencing the assembly

`MPlcSDK.csproj` in your project:

```xml
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <PlatformTarget>x64</PlatformTarget>
  </PropertyGroup>

  <ItemGroup>
    <Reference Include="MPlcSDK">
      <HintPath>C:\Program Files\FATEK\PLC_SDK_Bindings\ASCII\x64\csharp\MPlcSDK.dll</HintPath>
    </Reference>
  </ItemGroup>
</Project>
```

The native DLLs have to end up beside your `.exe`; copying them at build time
saves a confusing `DllNotFoundException` later:

```xml
<Target Name="CopyNativeDlls" AfterTargets="Build">
  <ItemGroup>
    <Native Include="C:\Program Files\FATEK\PLC_SDK_Bindings\ASCII\x64\csharp\*.dll" />
  </ItemGroup>
  <Copy SourceFiles="@(Native)" DestinationFolder="$(OutputPath)" />
</Target>
```

### Connecting

```csharp
using MPlc;

using var client = new PlcClient();

// FBs series: 9600 7E1 on the PLC's programming port
client.ConnectSerial("COM3", baudRate: 9600, dataBits: 7,
                     stopBits: 1, parity: 'E', stationId: 1);

// or, for FBs models with an Ethernet port / serial-to-TCP gateway
// client.ConnectEthernet("192.168.1.100", port: 500, stationId: 1);

Console.WriteLine(client.ProtocolName());   // "ASCII (FBs Series)"
```

### Reading and writing

```csharp
// string addresses
ushort d100 = client.ReadUInt16("D100");
client.WriteUInt16("D100", 1234);

uint  u = client.ReadUInt32("DD100");
float f = client.ReadFloat("DD200");
client.WriteFloat("DD200", 3.14f);

bool on = client.ReadBit("M0");
client.WriteBit("M0", true);

uint raw = client.Read("D100");          // width from the address prefix
client.Write("D100", 42);
```

### Explicit device types

```csharp
ushort v = client.ReadUInt16(ExtendedDeviceType.D, 100);
client.WriteUInt16(ExtendedDeviceType.D, 100, 1234);

float f = client.ReadFloat(ExtendedDeviceType.DD, 200);
bool  b = client.ReadBit(ExtendedDeviceType.M, 0);
```

### Batches

```csharp
ushort[] block = client.ReadRegistersEx(ExtendedDeviceType.D, 100, 10);
client.WriteRegistersEx(ExtendedDeviceType.D, 100, block);

uint[] words = client.ReadRegisters32(ExtendedDeviceType.DD, 100, 5);
client.WriteRegisters32(ExtendedDeviceType.DD, 100, words);
```

Batches matter more here than on Ethernet: one request covers the whole range,
instead of one serial round trip per value.

### Discrete and control

```csharp
bool[] enabled = client.ReadEnableStatus(DeviceType.Y, 0, 8);
byte[] bits    = client.ReadDiscreteBatch(DeviceType.M, 0, 16);
client.WriteDiscreteBatch(DeviceType.M, 0, bits);

SystemStatus st = client.GetSystemStatus();
Console.WriteLine(st);          // struct ToString() prints every flag

client.SetRunStop(true);
client.ControlDiscrete(DeviceType.Y, 0, DiscreteAction.Set);
```

### Detailed system status (command `"53"`, ASCII only)

`DetailSystemStatus` and `PlcClient.GetDetailSystemStatus()` exist only in the
ASCII build:

```csharp
DetailSystemStatus d = client.GetDetailSystemStatus();

Console.WriteLine(d);                  // ToString() prints every field
Console.WriteLine(d.LadderSize + " words");
Console.WriteLine(d.CpuType);          // "MA" / "MC" / "reserved"
Console.WriteLine(d.IoPoints);         // "10" / "14" / "20"
Console.WriteLine(d.OsVersionText);    // "V4.0x"
Console.WriteLine(d.raw[28]);          // raw STATUS 29 if you need it
```

### Random access

```csharp
var items = new[]
{
    new RandomReadItem { deviceType = (uint)ExtendedDeviceType.D,  address = 100, isBit = 0 },
    new RandomReadItem { deviceType = (uint)ExtendedDeviceType.M,  address = 0,   isBit = 1 },
};
RandomReadResult[] res = client.RandomRead(items);
```

### Errors

Every failure throws `PlcException`:

```csharp
try
{
    client.WriteUInt16("D100", 1);
}
catch (PlcException ex)
{
    Console.Error.WriteLine($"{ex.Message} (code {client.GetLastErrorCode()})");
}
```

!!! note "Station mismatch looks like a read failure"
    An FBs PLC answers a wrong station number with error character `'6'`. The
    bindings surface it as a `PlcException` on the operation, not as a
    connection failure — so a connect that "succeeds" but every read fails
    usually means the station ID is wrong.

`PlcClient` implements `IDisposable`; `using` guarantees the native handle is
released.

### Building the shipped example

```bat
cd "C:\Program Files\FATEK\PLC_SDK_Bindings\ASCII\x64\src\csharp_bindings"
dotnet build -c Release
```

The project picks the native DLL folder up automatically; with no arguments the
example prompts for the transport interactively.

## 5.3 Python (`mplc.pyd`)

### Requirements

| Item | Requirement |
|---|---|
| Python | 3.8 or newer |
| Bitness | **must match** the `.pyd`: the x64 package needs 64-bit Python, the x86 package needs 32-bit Python |
| Files needed at run time | `mplc.pyd`, `client_lib.dll`, `ascii_protocol.dll` |

!!! warning "Bitness mismatch is the most common problem"
    A 64-bit Python cannot import a 32-bit `.pyd` and vice versa; the symptom is
    `ImportError: DLL load failed while importing mplc`. Check with
    `python -c "import struct; print(struct.calcsize('P')*8)"` — it must print
    `64` for the x64 package.

### Making the module importable

The `.pyd` and the two native DLLs must be in the same folder, and that folder
must be on `sys.path`. Windows also resolves dependent DLLs through the same
folder, so no `PATH` edit is needed when the files sit together:

```python
import sys
sys.path.insert(0, r"C:\Program Files\FATEK\PLC_SDK_Bindings\ASCII\x64\python")

import mplc
print(mplc.PROTOCOL_NAME)     # "ASCII (FBs Series)"
```

Installing into a virtual environment works too — copy all three files into
`Lib\site-packages\`.

### Connecting

```python
import mplc

client = mplc.Client()

# FBs series: 9600 7E1
client.connect_serial("COM3", baud_rate=9600, data_bits=7,
                      stop_bits=1, parity='E', station_id=1)

# or, for FBs models with an Ethernet port / serial-to-TCP gateway
# client.connect_ethernet("192.168.1.100", 500, station_id=1, timeout_ms=3000)

print(client.protocol_name())
```

The struct form gives you every option at once:

```python
params = mplc.ExtendedConnectionParams()
params.type        = mplc.ConnectionType.SERIAL
params.serial.port_name = "COM3"
params.serial.baud_rate = 9600
params.serial.data_bits = 7
params.serial.stop_bits = 1
params.serial.parity    = 'E'
params.station_id  = 1
params.timeout_ms  = 3000
params.retry_count = 3
client.connect_ex(params)
```

### Reading and writing

```python
d100 = client.read_uint16("D100")
client.write_uint16("D100", 1234)

u = client.read_uint32("DD100")
f = client.read_float("DD200")
client.write_float("DD200", 3.14)

on = client.read_bit("M0")
client.write_bit("M0", True)

raw = client.read("D100")     # width from the address prefix
client.write("D100", 42)
```

### Explicit device types

```python
v = client.read_uint16(mplc.ExtendedDeviceType.D, 100)
client.write_uint16(mplc.ExtendedDeviceType.D, 100, 1234)

f = client.read_float(mplc.ExtendedDeviceType.DD, 200)
b = client.read_bit(mplc.ExtendedDeviceType.M, 0)
```

### Batches

```python
block = client.read_registers_ex(mplc.ExtendedDeviceType.D, 100, 10)
client.write_registers_ex(mplc.ExtendedDeviceType.D, 100, block)

words = client.read_registers_32(mplc.ExtendedDeviceType.DD, 100, 5)
client.write_registers_32(mplc.ExtendedDeviceType.DD, 100, words)

values = client.read_multiple(["D100", "D101", "M0"])
client.write_multiple(["D100", "D101"], [10, 20])
```

### Discrete and control

```python
enabled = client.read_enable_status(mplc.DEVICE_Y, 0, 8)
bits    = client.read_discrete(mplc.DEVICE_M, 0)
client.write_discrete(mplc.DEVICE_M, 0, True)

st = client.get_system_status()
print(st)                     # __str__ prints every flag

client.set_run_stop(True)
client.control_discrete(mplc.DEVICE_Y, 0, mplc.ACTION_SET)
```

### Detailed system status (command `"53"`, ASCII only)

`mplc.DetailSystemStatus` and `Client.get_detail_system_status()` exist only in
the ASCII build:

```python
d = client.get_detail_system_status()

print(d)                      # __str__ prints every decoded field
print(d.ladder_size, "words")
print(d.plc_type)             # 0 = MA, 1 = MC
print(d.discrete_input, d.discrete_output)
print(bytes(d.raw)[28])       # raw STATUS 29 if you need it
```

### Loopback

```python
echo = client.loopback_test(b"\x01\x02\x03")
print(echo)
```

Useful on a serial link: if the loopback succeeds but register reads fail, the
problem is the address or the PLC program, not the wiring.

### Errors

Failures raise `mplc.PlcException`:

```python
try:
    client.write_uint16("D100", 1)
except mplc.PlcException as ex:
    print("PLC error:", ex)
```

### Subscriptions

```python
import time

def on_change(address, value):
    print(f"{address} -> {value}")

handle = client.subscribe_register(100, on_change, interval_ms=500)
time.sleep(5)
client.unsubscribe(handle)
```

Callbacks run on a background thread; keep them short and do not call back into
the same client from inside them. On a 9600-baud link, keep `interval_ms`
realistic — every poll is a full serial round trip.

### Building the bindings yourself

If you need a Python version or architecture that the shipped `.pyd` does not
cover, build from `src\python_bindings`:

```bat
cmake -S src\python_bindings -B build-py -G "Visual Studio 17 2022" -A x64 ^
      -DFATEK_PROTOCOL=ASCII ^
      -DPython_ROOT_DIR=C:\Python312
cmake --build build-py --config Release
```

`Python_ROOT_DIR` must point at a Python installation of the same bitness as
`-A`. The configure step fails with an explicit message if the bitness does not
match, rather than producing a `.pyd` that cannot be imported.

## 5.4 Next step

Return to [1. Library Environment](01_environment.html) for the platform
matrix, or [2. Quick Start](02_quickstart.html) for the C/C++ walkthrough.
