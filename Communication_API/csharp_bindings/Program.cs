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

            // Create client (automatically disposed)
            using (var client = new PlcClient())
            {
                // Configure connection
                var parameters = new ConnectionParams
                {
                    ipAddress = "192.168.1.100",
                    port = 500,
                    timeoutMs = 3000,
                    retryCount = 3,
                    stationId = 1
                };

                Console.WriteLine($"Connecting to {parameters.ipAddress}:{parameters.port}...");

                try
                {
                    // Connect
                    client.Connect(parameters);
                    Console.WriteLine("✅ Connected to PLC!");
                    Console.WriteLine();

                    // Read register
                    Console.WriteLine("--- Register Operations ---");
                    ushort value = client.ReadRegister(100);
                    Console.WriteLine($"D100 = {value}");

                    // Write register
                    client.WriteRegister(200, 12345);
                    Console.WriteLine("D200 = 12345 written");

                    // Read multiple registers
                    ushort[] values = client.ReadRegisters(100, 5);
                    Console.Write("D100-D104: ");
                    foreach (var v in values)
                        Console.Write($"{v} ");
                    Console.WriteLine();
                    Console.WriteLine();

                    // Discrete operations
                    Console.WriteLine("--- Discrete Operations ---");
                    bool m0 = client.ReadDiscrete(DeviceType.M, 0);
                    Console.WriteLine($"M0 = {(m0 ? "ON" : "OFF")}");

                    client.WriteDiscrete(DeviceType.Y, 10, true);
                    Console.WriteLine("Y10 = ON");
                    Console.WriteLine();

                    // Get system status
                    Console.WriteLine("--- PLC Status ---");
                    var status = client.GetSystemStatus();
                    Console.WriteLine(status);
                    Console.WriteLine();

                    // Loopback test
                    Console.WriteLine("--- Diagnostics ---");
                    byte[] testData = Encoding.ASCII.GetBytes("Hello M-PLC!");
                    byte[] response = client.LoopbackTest(testData);
                    string responseStr = Encoding.ASCII.GetString(response);
                    Console.WriteLine($"Loopback test: Sent '{Encoding.ASCII.GetString(testData)}'");
                    Console.WriteLine($"              Received '{responseStr}'");
                    Console.WriteLine();

                    // Disconnect
                    client.Disconnect();
                    Console.WriteLine("Disconnected from PLC");
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"❌ Error: {ex.Message}");
                    Console.WriteLine("Note: This example requires an actual M-PLC connected at the specified IP address.");
                }
            }

            Console.WriteLine();
            Console.WriteLine("Done!");
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }
    }
}