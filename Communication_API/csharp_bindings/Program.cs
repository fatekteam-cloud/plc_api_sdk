using System;
using System.Text;

namespace MPlc
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("========================================");
            Console.WriteLine("  M-PLC C# SDK Example");
            Console.WriteLine("========================================");
            Console.WriteLine();

            using (var client = new PlcClient())
            {
                var parameters = new ConnectionParams
                {
                    ipAddress = "192.168.2.4",
                    port = 501,
                    timeoutMs = 3000,
                    retryCount = 3,
                    stationId = 1
                };

                Console.WriteLine($"Connecting to {parameters.ipAddress}:{parameters.port}...");

                try
                {
                    client.Connect(parameters);
                    Console.WriteLine("✅ Connected to PLC!");
                    Console.WriteLine();

                    // ========== Basic Register Operations ==========
                    Console.WriteLine("--- Basic Register Operations ---");
                    ushort value = client.ReadRegister(100);
                    Console.WriteLine($"D100 = {value}");

                    client.WriteRegister(200, 12345);
                    Console.WriteLine("D200 = 12345 written");

                    ushort[] values = client.ReadRegisters(100, 5);
                    Console.Write("D100-D104: ");
                    foreach (var v in values) Console.Write($"{v} ");
                    Console.WriteLine();
                    Console.WriteLine();

                    // ========== Typed Operations ==========
                    Console.WriteLine("--- Typed Operations ---");
                    
                    // Read 32-bit unsigned
                    uint dd100 = client.ReadUInt32("DD100");
                    Console.WriteLine($"DD100 = {dd100}");
                    
                    // Read float
                    float dd200 = client.ReadFloat("DD200");
                    Console.WriteLine($"DD200 = {dd200:F3}");
                    
                    // Read bit
                    bool m0 = client.ReadBit("M0");
                    Console.WriteLine($"M0 = {(m0 ? "ON" : "OFF")}");
                    
                    // Write float
                    client.WriteFloat("DD300", 123.456f);
                    Console.WriteLine("DD300 = 123.456 written");
                    
                    // Write 32-bit unsigned
                    client.WriteUInt32("DD400", 0x12345678);
                    Console.WriteLine("DD400 = 0x12345678 written");
                    Console.WriteLine();

                    // ========== Discrete Operations ==========
                    Console.WriteLine("--- Discrete Operations ---");
                    bool y10 = client.ReadDiscrete(DeviceType.Y, 10);
                    Console.WriteLine($"Y10 = {(y10 ? "ON" : "OFF")}");

                    client.WriteDiscrete(DeviceType.Y, 10, true);
                    Console.WriteLine("Y10 = ON");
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
                    Console.WriteLine("Disconnected from PLC");
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"❌ Error: {ex.Message}");
                    Console.WriteLine("Note: This example requires an actual M-PLC connected.");
                }
            }

            Console.WriteLine();
            Console.WriteLine("Done!");
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }
    }
}