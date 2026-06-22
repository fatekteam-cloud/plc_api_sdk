using System;
using System.Text;
using System.Threading;

namespace MPlc
{
    class Program
    {
        static void PrintSeparator(string title)
        {
            Console.WriteLine("\n========================================");
            Console.WriteLine($"  {title}");
            Console.WriteLine("========================================");
        }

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
                    
                    Console.WriteLine("Connected to PLC!");
                    Console.WriteLine();

                    // ========== SECTION 1: 16-bit Register Operations ==========
                    PrintSeparator("16-bit Register Operations");
                    
                    // ✅ UPDATED: Use ReadUInt16 with ExtendedDeviceType.D
                    ushort d100 = client.ReadUInt16(ExtendedDeviceType.D, 100);
                    Console.WriteLine($"  D100 = {d100}");

                    // ✅ UPDATED: Use WriteUInt16 with ExtendedDeviceType.D
                    client.WriteUInt16(ExtendedDeviceType.D, 200, 12345);
                    Console.WriteLine("  D200 = 12345 written");

                    // ✅ UPDATED: Use ReadRegistersEx for batch read
                    ushort[] batch16 = client.ReadRegistersEx(ExtendedDeviceType.D, 100, 5);
                    Console.Write("  D100-D104: ");
                    foreach (var v in batch16) Console.Write($"{v} ");
                    Console.WriteLine();

                    // ========== SECTION 2: 16-bit Word Device Operations ==========
                    PrintSeparator("16-bit Word Device Operations (WS/WT/WC/RT/RC)");
                    
                    // Read WS100 (Word Step)
                    ushort ws100 = client.ReadWordDevice(ExtendedDeviceType.WS, 100);
                    Console.WriteLine($"  WS100 = {ws100}");
                    
                    // Write WS200
                    client.WriteWordDevice(ExtendedDeviceType.WS, 200, 5678);
                    Console.WriteLine("  WS200 = 5678 written");
                    
                    // Read WT50 (Word Timer)
                    ushort wt50 = client.ReadWordDevice(ExtendedDeviceType.WT, 50);
                    Console.WriteLine($"  WT50 = {wt50}");
                    
                    // Read RT50 (Retentive Timer)
                    ushort rt50 = client.ReadWordDevice(ExtendedDeviceType.RT, 50);
                    Console.WriteLine($"  RT50 = {rt50}");
                    
                    // Write RT100
                    client.WriteWordDevice(ExtendedDeviceType.RT, 100, 4321);
                    Console.WriteLine("  RT100 = 4321 written");
                    
                    // Read RC50 (Retentive Counter)
                    ushort rc50 = client.ReadWordDevice(ExtendedDeviceType.RC, 50);
                    Console.WriteLine($"  RC50 = {rc50}");

                    // ========== SECTION 3: 32-bit Unsigned Operations ==========
                    PrintSeparator("32-bit Unsigned Operations (DD/DR/DF)");
                    
                    uint dd100 = client.ReadUInt32(ExtendedDeviceType.DD, 100);
                    Console.WriteLine($"  DD100 = {dd100} (0x{dd100:X8})");
                    
                    uint dr200 = client.ReadUInt32(ExtendedDeviceType.DR, 200);
                    Console.WriteLine($"  DR200 = {dr200} (0x{dr200:X8})");
                    
                    client.WriteUInt32(ExtendedDeviceType.DD, 300, 0x12345678);
                    Console.WriteLine("  DD300 = 0x12345678 written");

                    // ========== SECTION 4: Float Operations (IMPORTANT - MOST COMMON) ==========
                    PrintSeparator("Float Operations (IEEE 754)");
                    
                    // Read DD100 as float
                    float dd100Float = client.ReadFloat(ExtendedDeviceType.DD, 100);
                    Console.WriteLine($"  DD100 as float = {dd100Float:F6}");
                    
                    // Write float to DD200
                    client.WriteFloat(ExtendedDeviceType.DD, 200, 123.456f);
                    Console.WriteLine("  DD200 = 123.456 written as float");
                    
                    // Verify by reading back
                    float dd200Verify = client.ReadFloat(ExtendedDeviceType.DD, 200);
                    Console.WriteLine($"  DD200 read back = {dd200Verify:F6}");
                    
                    // Read DR300 as float (Double Register interpreted as float)
                    float dr300Float = client.ReadFloat(ExtendedDeviceType.DR, 300);
                    Console.WriteLine($"  DR300 as float = {dr300Float:F6}");
                    
                    // Write float to DR400
                    client.WriteFloat(ExtendedDeviceType.DR, 400, 789.012f);
                    Console.WriteLine("  DR400 = 789.012 written as float");
                    
                    // Write float to DF500
                    client.WriteFloat(ExtendedDeviceType.DF, 500, -987.654f);
                    Console.WriteLine("  DF500 = -987.654 written as float");

                    // ========== SECTION 5: DR as Float (MOST COMMON USE CASE) ==========
                    PrintSeparator("DR as Float (Most Common Use Case)");
                    
                    // Read DR100 as float using string address (simplest)
                    float dr100Float = client.ReadFloat("DR100");
                    Console.WriteLine($"  DR100 as float = {dr100Float:F6}");
                    
                    // Write float to DR200 using string address
                    client.WriteFloat("DR200", 3.14159f);
                    Console.WriteLine("  DR200 = 3.14159 written as float");
                    
                    // Verify
                    float dr200Float = client.ReadFloat("DR200");
                    Console.WriteLine($"  DR200 read back = {dr200Float:F6}");
                    
                    // Write float to DF300
                    client.WriteFloat("DF300", 2.71828f);
                    Console.WriteLine("  DF300 = 2.71828 written as float");

                    // ========== SECTION 6: Type Conversion Examples ==========
                    PrintSeparator("Type Conversion Examples");
                    
                    // Write hex value (0x40490FDB = 3.14159) to DD600, then read as float
                    client.WriteUInt32("DD600", 0x40490FDB);
                    float piValue = client.ReadFloat("DD600");
                    Console.WriteLine($"  DD600 as float (from hex 0x40490FDB) = {piValue:F6}");
                    
                    // Write float to DR700, then read raw hex
                    client.WriteFloat("DR700", 123.456f);
                    uint rawHex = client.ReadUInt32("DR700");
                    Console.WriteLine($"  DR700 raw hex = 0x{rawHex:X8}");

                    // ========== SECTION 7: String Address Operations ==========
                    PrintSeparator("String Address Operations");
                    
                    ushort d100Str = client.ReadUInt16("D100");
                    Console.WriteLine($"  D100 (string) = {d100Str}");
                    
                    ushort ws100Str = client.ReadUInt16("WS100");
                    Console.WriteLine($"  WS100 (string) = {ws100Str}");
                    
                    ushort rt50Str = client.ReadUInt16("RT50");
                    Console.WriteLine($"  RT50 (string) = {rt50Str}");
                    
                    uint dd100Str = client.ReadUInt32("DD100");
                    Console.WriteLine($"  DD100 (string) = {dd100Str}");

                    // ========== SECTION 8: Extended 32-bit Device Operations ==========
                    PrintSeparator("Extended 32-bit Device Operations");
                    
                    // Read DWX100 (Double Word Input)
                    uint dwx100 = client.ReadUInt32(ExtendedDeviceType.DWX, 100);
                    Console.WriteLine($"  DWX100 = {dwx100}");
                    
                    // Write DWM200 (Double Word Internal)
                    client.WriteUInt32(ExtendedDeviceType.DWM, 200, 0xABCD1234);
                    Console.WriteLine("  DWM200 = 0xABCD1234 written");
                    
                    // Read DRT100 as float
                    float drt100Float = client.ReadFloat(ExtendedDeviceType.DRT, 100);
                    Console.WriteLine($"  DRT100 as float = {drt100Float:F6}");
                    
                    // Write DRC200 (Double Retentive Counter)
                    client.WriteUInt32(ExtendedDeviceType.DRC, 200, 0x55556666);
                    Console.WriteLine("  DRC200 = 0x55556666 written");

                    // ========== SECTION 9: Batch Operations ==========
                    PrintSeparator("Batch Operations");
                    
                    string[] addresses = { "D100", "D200", "WS100", "DD100", "DR200", "RT50", "RC50" };
                    uint[] batchValues = client.ReadMultiple(addresses);
                    Console.WriteLine("  Batch read results:");
                    for (int i = 0; i < addresses.Length; i++)
                    {
                        Console.WriteLine($"    {addresses[i]} = {batchValues[i]}");
                    }

                    // ========== SECTION 10: Discrete Operations ==========
                    PrintSeparator("Discrete Operations");
                    
                    bool y10 = client.ReadDiscrete(DeviceType.Y, 10);
                    Console.WriteLine($"  Y10 = {(y10 ? "ON" : "OFF")}");

                    client.WriteDiscrete(DeviceType.Y, 10, true);
                    Console.WriteLine("  Y10 = ON set");
                    
                    bool m100 = client.ReadDiscrete(DeviceType.M, 100);
                    Console.WriteLine($"  M100 = {(m100 ? "ON" : "OFF")}");

                    // ========== SECTION 11: System Status ==========
                    PrintSeparator("PLC System Status");
                    
                    var status = client.GetSystemStatus();
                    Console.WriteLine(status);

                    // ========== SECTION 12: Loopback Test ==========
                    PrintSeparator("Loopback Test");
                    
                    byte[] testData = Encoding.ASCII.GetBytes("Hello M-PLC!");
                    byte[] response = client.LoopbackTest(testData);
                    string responseStr = Encoding.ASCII.GetString(response);
                    Console.WriteLine($"  Sent: 'Hello M-PLC!'");
                    Console.WriteLine($"  Received: '{responseStr}'");
                    if (responseStr == "Hello M-PLC!")
                    {
                        Console.WriteLine("  Loopback PASSED!");
                    }
                    else
                    {
                        Console.WriteLine("  Loopback FAILED!");
                    }

                    client.Disconnect();
                    Console.WriteLine("\nDisconnected from PLC");
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"Error: {ex.Message}");
                }
            }

            Console.WriteLine("\nDone!");
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }
    }
}