using System;
using System.Text;
using System.Threading;

namespace MPlc
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("========================================");
            Console.WriteLine("  M-PLC C# SDK Example - Complete Test");
            Console.WriteLine("========================================");
            Console.WriteLine();

            using (var client = new PlcClient())
            {
                // ========== Connection Selection ==========
                Console.WriteLine("Connection Options:");
                Console.WriteLine("  1. Ethernet");
                Console.WriteLine("  2. Serial");
                Console.WriteLine("  3. USB");
                Console.Write("Choose (1-3): ");
                
                string choice = Console.ReadLine();
                
                try
                {
                    if (choice == "1")
                    {
                        // Ethernet Connection
                        var parameters = new ConnectionParams
                        {
                            ipAddress = "192.168.2.4",
                            port = 501,
                            timeoutMs = 3000,
                            retryCount = 3,
                            stationId = 1
                        };

                        Console.WriteLine($"\nConnecting via Ethernet to {parameters.ipAddress}:{parameters.port}...");
                        client.Connect(parameters);
                    }
                    else if (choice == "2" || choice == "3")
                    {
                        // Serial or USB Connection
                        var parameters = new ExtendedConnectionParams
                        {
                            type = (choice == "2") ? ConnectionType.SERIAL : ConnectionType.USB,
                            timeoutMs = 3000,
                            retryCount = 3,
                            stationId = 1
                        };
                        
                        Console.Write("Enter COM port (e.g., COM3): ");
                        parameters.serial.portName = Console.ReadLine();
                        
                        Console.Write("Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ");
                        string baudInput = Console.ReadLine();
                        parameters.serial.baudRate = string.IsNullOrEmpty(baudInput) ? 9600 : int.Parse(baudInput);
                        
                        parameters.serial.dataBits = 8;
                        parameters.serial.stopBits = 1;
                        parameters.serial.parity = 'N';
                        
                        string connType = (choice == "2") ? "Serial" : "USB";
                        Console.WriteLine($"\nConnecting via {connType} to {parameters.serial.portName} at {parameters.serial.baudRate} baud...");
                        client.ConnectEx(parameters);
                    }
                    else
                    {
                        Console.WriteLine("Invalid choice!");
                        return;
                    }
                    
                    Console.WriteLine("✅ Connected to PLC!");
                    Console.WriteLine();

                    // ========== Basic Register Operations (16-bit) ==========
                    Console.WriteLine("--- Basic Register Operations (16-bit) ---");
                    ushort value = client.ReadRegister(100);
                    Console.WriteLine($"D100 = {value}");

                    client.WriteRegister(200, 12345);
                    Console.WriteLine("D200 = 12345 written");

                    ushort[] values = client.ReadRegisters(100, 5);
                    Console.Write("D100-D104: ");
                    foreach (var v in values) Console.Write($"{v} ");
                    Console.WriteLine();
                    Console.WriteLine();

                    // ========== Word Device Operations (16-bit Word) ==========
                    Console.WriteLine("--- Word Device Operations (WS/WT/WC) ---");
                    
                    // Read WS100 (Word Step)
                    ushort wsValue = client.ReadWordDevice(ExtendedDeviceType.WS, 100);
                    Console.WriteLine($"WS100 = {wsValue}");
                    
                    // Write WS200
                    client.WriteWordDevice(ExtendedDeviceType.WS, 200, 5678);
                    Console.WriteLine("WS200 = 5678 written");
                    
                    // Read WT50 (Word Timer)
                    ushort wtValue = client.ReadWordDevice(ExtendedDeviceType.WT, 50);
                    Console.WriteLine($"WT50 = {wtValue}");
                    Console.WriteLine();

                    // ========== Typed Operations ==========
                    Console.WriteLine("--- Typed Operations ---");

                    // Read 32-bit unsigned
                    uint dd100 = client.ReadUInt32("DD100");
                    Console.WriteLine($"DD100 = {dd100}");

                    // Read float
                    float dd200 = client.ReadFloat("DD200");
                    Console.WriteLine($"DD200 = {dd200:F3}");

                    // Read bit - FIXED: Use string address
                    bool m0 = client.ReadBit("M0");
                    Console.WriteLine($"M0 = {(m0 ? "ON" : "OFF")}");

                    // Write float
                    client.WriteFloat("DD300", 123.456f);
                    Console.WriteLine("DD300 = 123.456 written");

                    // Write 32-bit unsigned
                    client.WriteUInt32("DD400", 0x12345678);
                    Console.WriteLine("DD400 = 0x12345678 written");
                    Console.WriteLine();

                    // ========== Extended 32-bit Device Operations ==========
                    Console.WriteLine("--- Extended 32-bit Device Operations (DWX/DWY/DWM/DWS/DWT/DWC/DRT/DRC) ---");
                    
                    // Read DWX100 (Double Word Input)
                    uint dwxValue = client.ReadUInt32(ExtendedDeviceType.DWX, 100);
                    Console.WriteLine($"DWX100 = {dwxValue}");
                    
                    // Write DWM200 (Double Word Internal)
                    client.WriteUInt32(ExtendedDeviceType.DWM, 200, 0xABCD1234);
                    Console.WriteLine("DWM200 = 0xABCD1234 written");
                    
                    // Read DRT100 (Double Retentive Timer)
                    uint drtValue = client.ReadUInt32(ExtendedDeviceType.DRT, 100);
                    Console.WriteLine($"DRT100 = {drtValue}");
                    
                    // Write float to DWS300
                    client.WriteFloat(ExtendedDeviceType.DWS, 300, 789.012f);
                    Console.WriteLine("DWS300 = 789.012 written");
                    Console.WriteLine();

                    // ========== String Address Typed Operations ==========
                    Console.WriteLine("--- String Address Typed Operations ---");
                    
                    bool bitValue = client.ReadBit("M100");
                    Console.WriteLine($"M100 = {(bitValue ? "ON" : "OFF")}");
                    
                    client.WriteFloat("DD600", 987.654f);
                    Console.WriteLine("DD600 = 987.654 written");
                    
                    client.WriteUInt16("WS300", 4321);
                    Console.WriteLine("WS300 = 4321 written");
                    
                    client.WriteUInt32("DWX400", 0xDEADBEEF);
                    Console.WriteLine("DWX400 = 0xDEADBEEF written");
                    Console.WriteLine();

                    // ========== Batch Operations ==========
                    Console.WriteLine("--- Batch Operations ---");
                    
                    string[] addresses = { "D100", "D200", "WS100", "DD300" };
                    uint[] batchValues = client.ReadMultiple(addresses);
                    for (int i = 0; i < addresses.Length; i++)
                    {
                        Console.WriteLine($"{addresses[i]} = {batchValues[i]}");
                    }
                    Console.WriteLine();

                    // ========== Discrete Operations ==========
                    Console.WriteLine("--- Discrete Operations ---");
                    bool y10 = client.ReadDiscrete(DeviceType.Y, 10);
                    Console.WriteLine($"Y10 = {(y10 ? "ON" : "OFF")}");

                    client.WriteDiscrete(DeviceType.Y, 10, true);
                    Console.WriteLine("Y10 = ON set");
                    Console.WriteLine();

                    // ========== System Status ==========
                    Console.WriteLine("--- PLC Status ---");
                    var status = client.GetSystemStatus();
                    Console.WriteLine(status);
                    Console.WriteLine();

                    // ========== Loopback Test ==========
                    Console.WriteLine("--- Diagnostics ---");
                    byte[] testData = Encoding.ASCII.GetBytes("Hello M-PLC!");
                    byte[] response = client.LoopbackTest(testData);
                    string responseStr = Encoding.ASCII.GetString(response);
                    Console.WriteLine($"Loopback test: Sent 'Hello M-PLC!'");
                    Console.WriteLine($"              Received '{responseStr}'");
                    Console.WriteLine();

                    client.Disconnect();
                    Console.WriteLine("✅ Disconnected from PLC");
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"❌ Error: {ex.Message}");
                }
            }

            Console.WriteLine();
            Console.WriteLine("✅ Done!");
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }
    }
}