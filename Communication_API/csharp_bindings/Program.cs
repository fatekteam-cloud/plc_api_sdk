using System;
using System.Text;

namespace MPlc
{
    internal static class Program
    {
        private static void PrintSeparator(string title)
        {
            Console.WriteLine();
            Console.WriteLine("========================================");
            Console.WriteLine($"  {title}");
            Console.WriteLine("========================================");
        }

        private static void Main(string[] args)
        {
            Console.WriteLine("========================================");
            Console.WriteLine("  M-PLC C# SDK Example");
            Console.WriteLine("========================================");
            Console.WriteLine();

            try
            {
                using (var client = new PlcClient())
                {
                    if (args.Length == 0)
                    {
                        InteractiveConnect(client);
                    }
                    else
                    {
                        ParseAndConnect(client, args);
                    }

                    Console.WriteLine();
                    Console.WriteLine($"Protocol: {client.ProtocolName()}");
                    Console.WriteLine("Connected.");
                    Console.WriteLine();

                    RunTests(client);

                    client.Disconnect();
                    Console.WriteLine();
                    Console.WriteLine("Disconnected.");
                }
            }
            catch (PlcException ex)
            {
                Console.Error.WriteLine($"PLC error: {ex.Message}");
                Environment.Exit(1);
            }
            catch (Exception ex)
            {
                Console.Error.WriteLine($"Unexpected error: {ex.Message}");
                Environment.Exit(1);
            }
        }

        // =====================================================================
        // Interactive connect — 3-option menu matching the C interactive test
        // =====================================================================

        private static void InteractiveConnect(PlcClient client)
        {
            Console.WriteLine("Connection Options:");
            Console.WriteLine("  1. Ethernet (TCP/IP)");
            Console.WriteLine("  2. Serial   (physical COM port)");
            Console.WriteLine("  3. USB      (USB-to-Serial adapter)");
            Console.Write("Choose (1-3): ");
            string choice = (Console.ReadLine() ?? "").Trim();

            switch (choice)
            {
                case "1":
                    ConnectEthernetInteractive(client);
                    break;
                case "2":
                case "3":
                    // USB-to-Serial adapters are electrically identical to
                    // physical COM ports. Both options route to the same
                    // ConnectSerial method — only the user's mental model differs.
                    string label = (choice == "2") ? "Serial" : "USB";
                    ConnectSerialInteractive(client, label);
                    break;
                default:
                    throw new PlcException("Invalid choice");
            }
        }

        private static void ConnectEthernetInteractive(PlcClient client)
        {
            Console.Write("PLC IP address [192.168.1.100]: ");
            string ip = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(ip)) ip = "192.168.1.100";

            Console.Write("Port [500]: ");
            string portStr = Console.ReadLine();
            int port = string.IsNullOrWhiteSpace(portStr) ? 500 : int.Parse(portStr);

            Console.Write("Station ID [1]: ");
            string stnStr = Console.ReadLine();
            byte station = string.IsNullOrWhiteSpace(stnStr) ? (byte)1 : byte.Parse(stnStr);

#if FATEK_HAS_BOTH_PROTOCOLS
            Console.Write("Protocol [B=binary M Series / A=ascii FBs Series, default B]: ");
            string protoStr = Console.ReadLine();
            ProtocolType protocol = string.IsNullOrWhiteSpace(protoStr) ||
                                    protoStr.Trim().ToUpperInvariant() == "B"
                                    ? ProtocolType.BINARY
                                    : ProtocolType.ASCII;

            client.ConnectEthernet(ip, port, station, 3000, protocol);
#else
            client.ConnectEthernet(ip, port, station, 3000);
#endif
        }

        private static void ConnectSerialInteractive(PlcClient client, string label)
        {
            Console.WriteLine();
            Console.WriteLine($"--- {label} Connection ---");

            Console.Write("COM port [COM7]: ");
            string com = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(com)) com = "COM7";

            Console.Write("Baud rate (9600/19200/38400/57600/115200) [9600]: ");
            string bStr = Console.ReadLine();
            int baud = string.IsNullOrWhiteSpace(bStr) ? 9600 : int.Parse(bStr);

            Console.Write("Data bits (7 or 8) [7]: ");
            string dbStr = Console.ReadLine();
            int dataBits = string.IsNullOrWhiteSpace(dbStr) ? 7 : int.Parse(dbStr);

            Console.Write("Stop bits (1 or 2) [1]: ");
            string sbStr = Console.ReadLine();
            int stopBits = string.IsNullOrWhiteSpace(sbStr) ? 1 : int.Parse(sbStr);

            Console.Write("Parity (N/E/O) [E]: ");
            string parStr = Console.ReadLine();
            char parity = string.IsNullOrWhiteSpace(parStr) ? 'E' : parStr.Trim()[0];

#if FATEK_HAS_BOTH_PROTOCOLS
            Console.Write("Protocol [A=ascii FBs Series / B=binary M Series, default A]: ");
            string protoStr = Console.ReadLine();
            ProtocolType protocol = string.IsNullOrWhiteSpace(protoStr) ||
                                    protoStr.Trim().ToUpperInvariant() == "A"
                                    ? ProtocolType.ASCII
                                    : ProtocolType.BINARY;

            client.ConnectSerial(com, baud, dataBits, stopBits, parity, 1, 3000, protocol);
#else
            client.ConnectSerial(com, baud, dataBits, stopBits, parity, 1, 3000);
#endif
        }

        // =====================================================================
        // Command-line connect
        // =====================================================================

        private static void ParseAndConnect(PlcClient client, string[] args)
        {
            string mode = args[0].ToLowerInvariant();

            if (mode == "eth" && args.Length >= 2)
            {
                string ip = args[1];
                int port = args.Length >= 3 ? int.Parse(args[2]) : 500;
                byte stn = args.Length >= 4 ? byte.Parse(args[3]) : (byte)1;

#if FATEK_HAS_BOTH_PROTOCOLS
                ProtocolType p = (args.Length >= 5 && args[4].ToLowerInvariant() == "ascii")
                                 ? ProtocolType.ASCII
                                 : ProtocolType.BINARY;
                client.ConnectEthernet(ip, port, stn, 3000, p);
#else
                client.ConnectEthernet(ip, port, stn, 3000);
#endif
            }
            else if ((mode == "serial" || mode == "usb") && args.Length >= 2)
            {
                // "serial" and "usb" both route to the same API.
                string com = args[1];
                int baud      = args.Length >= 3 ? int.Parse(args[2]) : 9600;
                int dataBits  = args.Length >= 4 ? int.Parse(args[3]) : 7;
                int stopBits  = args.Length >= 5 ? int.Parse(args[4]) : 1;
                char parity   = args.Length >= 6 ? args[5][0]      : 'E';
                byte stn      = args.Length >= 7 ? byte.Parse(args[6]) : (byte)1;

#if FATEK_HAS_BOTH_PROTOCOLS
                ProtocolType p = (args.Length >= 8 && args[7].ToLowerInvariant() == "binary")
                                 ? ProtocolType.BINARY
                                 : ProtocolType.ASCII;
                client.ConnectSerial(com, baud, dataBits, stopBits, parity, stn, 3000, p);
#else
                client.ConnectSerial(com, baud, dataBits, stopBits, parity, stn, 3000);
#endif
            }
            else
            {
                PrintUsage();
                throw new PlcException("Invalid arguments");
            }
        }

        private static void PrintUsage()
        {
            Console.Error.WriteLine("Usage:");
            Console.Error.WriteLine("  MPlcSDK.exe                                              (interactive)");
#if FATEK_HAS_BOTH_PROTOCOLS
            Console.Error.WriteLine("  MPlcSDK.exe eth <ip> [port] [station] [binary|ascii]");
            Console.Error.WriteLine("  MPlcSDK.exe serial <COMx> [baud] [db] [sb] [parity] [station] [binary|ascii]");
            Console.Error.WriteLine("  MPlcSDK.exe usb    <COMx> [baud] [db] [sb] [parity] [station] [binary|ascii]");
#else
            Console.Error.WriteLine("  MPlcSDK.exe eth <ip> [port] [station]");
            Console.Error.WriteLine("  MPlcSDK.exe serial <COMx> [baud] [db] [sb] [parity] [station]");
            Console.Error.WriteLine("  MPlcSDK.exe usb    <COMx> [baud] [db] [sb] [parity] [station]");
#endif
        }

        // =====================================================================
        // Test battery
        // =====================================================================

        private static void RunTests(PlcClient client)
        {
            TestLoopback(client);
            TestRegisters16(client);
            TestRegisters32(client);
            TestFloats(client);
            TestDiscrete(client);
            TestStringAddresses(client);
            TestBatch(client);
            TestSystemStatus(client);
        }

        private static void TestLoopback(PlcClient client)
        {
            PrintSeparator("Loopback Test");

            byte[] sent = Encoding.ASCII.GetBytes("Hello M-PLC!");
            byte[] received = client.LoopbackTest(sent);
            string text = Encoding.ASCII.GetString(received);

            Console.WriteLine($"  Sent:     'Hello M-PLC!'");
            Console.WriteLine($"  Received: '{text}'");
            Console.WriteLine($"  Result:   {(text == "Hello M-PLC!" ? "PASS" : "MISMATCH")}");
        }

        private static void TestRegisters16(PlcClient client)
        {
            PrintSeparator("16-bit Registers");

            ushort d100 = client.ReadUInt16(ExtendedDeviceType.D, 100);
            Console.WriteLine($"  D100 = {d100}");

            client.WriteUInt16(ExtendedDeviceType.D, 200, 12345);
            Console.WriteLine($"  D200 <- 12345");

            ushort d200 = client.ReadUInt16(ExtendedDeviceType.D, 200);
            Console.WriteLine($"  D200 = {d200} ({(d200 == 12345 ? "OK" : "MISMATCH")})");

            ushort[] batch = client.ReadRegistersEx(ExtendedDeviceType.D, 100, 5);
            Console.Write("  D100..D104:");
            foreach (var v in batch) Console.Write($" {v}");
            Console.WriteLine();
        }

        private static void TestRegisters32(PlcClient client)
        {
            PrintSeparator("32-bit Registers");

            client.WriteUInt32(ExtendedDeviceType.DD, 100, 0x12345678u);
            Console.WriteLine("  DD100 <- 0x12345678");

            uint dd100 = client.ReadUInt32(ExtendedDeviceType.DD, 100);
            Console.WriteLine($"  DD100 = 0x{dd100:X8} ({(dd100 == 0x12345678u ? "OK" : "MISMATCH")})");
        }

        private static void TestFloats(PlcClient client)
        {
            PrintSeparator("Floats (IEEE 754)");

            client.WriteFloat(ExtendedDeviceType.DD, 200, 123.456f);
            Console.WriteLine("  DD200 <- 123.456");

            float readBack = client.ReadFloat(ExtendedDeviceType.DD, 200);
            Console.WriteLine($"  DD200 = {readBack:F6} ({(Math.Abs(readBack - 123.456f) < 0.001f ? "OK" : "MISMATCH")})");

            client.WriteFloat("DR300", 3.14159f);
            Console.WriteLine("  DR300 <- 3.14159");

            float pi = client.ReadFloat("DR300");
            Console.WriteLine($"  DR300 = {pi:F6} ({(Math.Abs(pi - 3.14159f) < 0.0001f ? "OK" : "MISMATCH")})");
        }

        private static void TestDiscrete(PlcClient client)
        {
            PrintSeparator("Discrete Bits");

            bool y0 = client.ReadDiscrete(DeviceType.Y, 0);
            Console.WriteLine($"  Y0 = {(y0 ? "ON" : "OFF")}");

            client.WriteDiscrete(DeviceType.Y, 0, true);
            Console.WriteLine("  Y0 <- ON");

            bool y0Read = client.ReadDiscrete(DeviceType.Y, 0);
            Console.WriteLine($"  Y0 = {(y0Read ? "ON" : "OFF")} ({(y0Read ? "OK" : "MISMATCH")})");

            byte[] pattern = { 0, 1, 0, 1, 0, 1, 0, 1 };
            client.WriteDiscreteBatch(DeviceType.Y, 0, pattern);
            Console.WriteLine("  Y0..Y7 <- 01010101");

            byte[] readBack = client.ReadDiscreteBatch(DeviceType.Y, 0, 8);
            Console.Write("  Y0..Y7 = ");
            foreach (var b in readBack) Console.Write(b);
            Console.WriteLine();
        }

        private static void TestStringAddresses(PlcClient client)
        {
            PrintSeparator("String Addresses");

            client.WriteUInt16("D500", 999);
            Console.WriteLine("  D500 <- 999");
            Console.WriteLine($"  D500 = {client.ReadUInt16("D500")}");

            client.WriteUInt32("DD500", 0xDEADBEEFu);
            Console.WriteLine("  DD500 <- 0xDEADBEEF");
            Console.WriteLine($"  DD500 = 0x{client.ReadUInt32("DD500"):X8}");
        }

        private static void TestBatch(PlcClient client)
        {
            PrintSeparator("Batch Read");

            string[] addresses = { "D100", "D200", "DD100", "D500" };
            foreach (var a in addresses)
            {
                uint v = client.Read(a);
                Console.WriteLine($"    {a} = {v} (0x{v:X})");
            }
        }

        private static void TestSystemStatus(PlcClient client)
        {
            PrintSeparator("System Status");
            var status = client.GetSystemStatus();
            Console.WriteLine(status);
        }
    }
}