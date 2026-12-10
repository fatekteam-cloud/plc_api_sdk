using System;
using System.Runtime.InteropServices;

namespace MPlc
{

#if !FATEK_BUILD_BINARY && !FATEK_BUILD_ASCII
#error "FATEK protocol build mode not set. Define FATEK_BUILD_BINARY or FATEK_BUILD_ASCII."
#endif
    /// <summary>
    /// Compile-time protocol name string for the current build.
    /// </summary>
    public static class MPlcBuildInfo
    {
#if FATEK_BUILD_ASCII
        public const string ProtocolName = "ASCII (FBs Series)";
        public const int    BuildId      = 1;
#else
        public const string ProtocolName = "Binary (M Series)";
        public const int    BuildId      = 0;
#endif
    }

    // ============================================================================
    // Enums
    // ============================================================================


    /// <summary>Discrete device types (byte-wide).</summary>
    public enum DeviceType : byte
    {
        X = 0x58,
        Y = 0x59,
        M = 0x4D,
        S = 0x53,
        T = 0x54,
        C = 0x43
    }

    /// <summary>Extended device types (uint32-wide).</summary>
    public enum ExtendedDeviceType : uint
    {
        // Bit devices
        X  = 0x58,
        Y  = 0x59,
        M  = 0x4D,
        S  = 0x53,
        T  = 0x54,
        C  = 0x43,

        // 16-bit registers
        D  = 0x44,
        R  = 0x52,
        F  = 0x46,
        WX = 0x5758,
        WY = 0x5759,
        WM = 0x574D,
        WS = 0x5753,
        WT = 0x5754,
        WC = 0x5743,
        RT = 0x5254,
        RC = 0x5243,

        // 32-bit registers
        DD  = 0x4444,
        DR  = 0x4452,
        DF  = 0x4446,
        DWX = 0x445758,
        DWY = 0x445759,
        DWM = 0x44574D,
        DWS = 0x445753,
        DWT = 0x445754,
        DWC = 0x445743,
        DRT = 0x445254,
        DRC = 0x445243
    }

    /// <summary>Data types for typed read/write.</summary>
    public enum DataType : int
    {
        BIT   = 0,
        BYTE  = 1,
        WORD  = 2,
        INT   = 3,
        DWORD = 4,
        DINT  = 5,
        FLOAT = 6,
        AUTO  = 255
    }

    /// <summary>Discrete control actions for ControlDiscrete().</summary>
    public enum DiscreteAction : byte
    {
        Disable = 0x01,
        Enable  = 0x02,
        Set     = 0x03,
        Reset   = 0x04
    }

    // ============================================================================
    // System status — matches C struct PlcSystemStatus (8 bytes, sequential)
    // ============================================================================

    [StructLayout(LayoutKind.Sequential)]
    public struct SystemStatus
    {
        public byte isRunning;
        public byte batteryLow;
        public byte checksumError;
        public byte memoryCardPresent;
        public byte watchdogTimeout;
        public byte idSet;
        public byte emergencyStop;
        public byte reserved;

        public bool IsRunning         => isRunning         != 0;
        public bool BatteryLow        => batteryLow        != 0;
        public bool ChecksumError     => checksumError     != 0;
        public bool MemoryCardPresent => memoryCardPresent != 0;
        public bool WatchdogTimeout   => watchdogTimeout   != 0;
        public bool IdSet             => idSet             != 0;
        public bool EmergencyStop     => emergencyStop     != 0;

        public override string ToString()
        {
            return $"PLC Status:\n" +
                   $"  RUN:            {(IsRunning         ? "RUNNING" : "STOPPED")}\n" +
                   $"  Battery Low:    {(BatteryLow        ? "WARNING" : "OK")}\n" +
                   $"  Checksum Err:   {(ChecksumError     ? "ERROR"   : "OK")}\n" +
                   $"  SD Card:        {(MemoryCardPresent ? "Present" : "None")}\n" +
                   $"  WDT Timeout:    {(WatchdogTimeout   ? "TIMEOUT" : "OK")}\n" +
                   $"  ID Set:         {(IdSet             ? "Set"     : "Not Set")}\n" +
                   $"  Emergency Stop: {(EmergencyStop     ? "ACTIVE"  : "Normal")}";
        }
    }

#if FATEK_BUILD_ASCII
    // ============================================================================
    // Detailed system status — matches C struct PlcDetailSystemStatus.
    //
    // Command "53" reads a 64-byte status block (model, firmware, memory
    // layout). It is an FBs-series (ASCII) command only, so this struct and
    // GetDetailSystemStatus() exist only in ASCII builds.
    //
    // Layout: raw[64] first, then the decoded fields, matching the C struct
    // field order exactly.
    // ============================================================================

    [StructLayout(LayoutKind.Sequential)]
    public struct DetailSystemStatus
    {
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 64)]
        public byte[] raw;

        public byte isRunning;
        public byte batteryLow;
        public byte checksumError;
        public byte memoryCardPresent;
        public byte watchdogTimeout;
        public byte idSet;
        public byte emergencyStop;

        public byte plcType;
        public byte ioPointCode;
        public byte osVersion;

        public ushort ladderSize;
        public ushort discreteInput;
        public ushort discreteOutput;
        public ushort registerInput;
        public ushort registerOutput;
        public ushort mRelay;
        public ushort sRelay;
        public ushort lRelay;
        public ushort rRegister;
        public ushort dRegister;
        public ushort timer;
        public ushort counter;

        public bool IsRunning         => isRunning         != 0;
        public bool BatteryLow        => batteryLow        != 0;
        public bool ChecksumError     => checksumError     != 0;
        public bool MemoryCardPresent => memoryCardPresent != 0;
        public bool WatchdogTimeout   => watchdogTimeout   != 0;
        public bool IdSet             => idSet             != 0;
        public bool EmergencyStop     => emergencyStop     != 0;

        /// <summary>CPU type: "MA", "MC" or "reserved".</summary>
        public string CpuType => plcType == 0x00 ? "MA"
                               : plcType == 0x01 ? "MC"
                               : "reserved";

        /// <summary>I/O point count: "10", "14", "20" or "reserved".</summary>
        public string IoPoints => ioPointCode == 0x00 ? "10"
                                : ioPointCode == 0x01 ? "14"
                                : ioPointCode == 0x02 ? "20"
                                : "reserved";

        /// <summary>OS version as "V4.0x" style text.</summary>
        public string OsVersionText => $"V{osVersion >> 4}.{osVersion & 0x0F}x";

        public override string ToString()
        {
            return $"PLC Detailed Status:\n" +
                   $"  RUN:            {(IsRunning         ? "RUNNING" : "STOPPED")}\n" +
                   $"  Battery Low:    {(BatteryLow        ? "WARNING" : "OK")}\n" +
                   $"  Checksum Err:   {(ChecksumError     ? "ERROR"   : "OK")}\n" +
                   $"  SD Card:        {(MemoryCardPresent ? "Present" : "None")}\n" +
                   $"  WDT Timeout:    {(WatchdogTimeout   ? "TIMEOUT" : "OK")}\n" +
                   $"  ID Set:         {(IdSet             ? "Set"     : "Not Set")}\n" +
                   $"  Emergency Stop: {(EmergencyStop     ? "ACTIVE"  : "Normal")}\n" +
                   $"  CPU type:       {CpuType}\n" +
                   $"  I/O points:     {IoPoints}\n" +
                   $"  OS version:     {OsVersionText}\n" +
                   $"  Ladder size:    {ladderSize} words\n" +
                   $"  Discrete in:    {discreteInput}\n" +
                   $"  Discrete out:   {discreteOutput}\n" +
                   $"  Register in:    {registerInput}\n" +
                   $"  Register out:   {registerOutput}\n" +
                   $"  M relay:        {mRelay}\n" +
                   $"  S relay:        {sRelay}\n" +
                   $"  L relay:        {lRelay}\n" +
                   $"  R register:     {rRegister}\n" +
                   $"  D register:     {dRegister}\n" +
                   $"  Timer:          {timer}\n" +
                   $"  Counter:        {counter}";
        }
    }
#endif

    // ============================================================================
    // Random access structs — match C structs byte-for-byte.
    // ============================================================================

    [StructLayout(LayoutKind.Sequential)]
    public struct RandomReadItem
    {
        public uint   deviceType;
        public ushort address;
        public byte   isBit;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct RandomWriteItem
    {
        public uint   deviceType;
        public ushort address;
        public byte   isBit;
        public uint   value;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct RandomReadResult
    {
        public byte success;
        public byte errorCode;
        public uint value;
    }

    // ============================================================================
    // Address helper
    // ============================================================================

    public static class AddressHelper
    {
        public static string BuildAddress(ExtendedDeviceType type, ushort address)
        {
            string prefix = type switch
            {
                ExtendedDeviceType.X   => "X",
                ExtendedDeviceType.Y   => "Y",
                ExtendedDeviceType.M   => "M",
                ExtendedDeviceType.S   => "S",
                ExtendedDeviceType.T   => "T",
                ExtendedDeviceType.C   => "C",
                ExtendedDeviceType.D   => "D",
                ExtendedDeviceType.R   => "R",
                ExtendedDeviceType.F   => "F",
                ExtendedDeviceType.WX  => "WX",
                ExtendedDeviceType.WY  => "WY",
                ExtendedDeviceType.WM  => "WM",
                ExtendedDeviceType.WS  => "WS",
                ExtendedDeviceType.WT  => "WT",
                ExtendedDeviceType.WC  => "WC",
                ExtendedDeviceType.RT  => "RT",
                ExtendedDeviceType.RC  => "RC",
                ExtendedDeviceType.DD  => "DD",
                ExtendedDeviceType.DR  => "DR",
                ExtendedDeviceType.DF  => "DF",
                ExtendedDeviceType.DWX => "DWX",
                ExtendedDeviceType.DWY => "DWY",
                ExtendedDeviceType.DWM => "DWM",
                ExtendedDeviceType.DWS => "DWS",
                ExtendedDeviceType.DWT => "DWT",
                ExtendedDeviceType.DWC => "DWC",
                ExtendedDeviceType.DRT => "DRT",
                ExtendedDeviceType.DRC => "DRC",
                _ => "D"
            };
            return $"{prefix}{address}";
        }

        public static bool Is32BitDevice(ExtendedDeviceType type)
        {
            uint v = (uint)type;
            return v == 0x4444 || v == 0x4452 || v == 0x4446 ||
                   v == 0x445758 || v == 0x445759 || v == 0x44574D ||
                   v == 0x445753 || v == 0x445754 || v == 0x445743 ||
                   v == 0x445254 || v == 0x445243;
        }

        public static bool IsBitDevice(ExtendedDeviceType type)
        {
            uint v = (uint)type;
            return v == 0x58 || v == 0x59 || v == 0x4D ||
                   v == 0x53 || v == 0x54 || v == 0x43;
        }

        public static bool IsWordDevice(ExtendedDeviceType type)
        {
            uint v = (uint)type;
            return v == 0x5758 || v == 0x5759 || v == 0x574D ||
                   v == 0x5753 || v == 0x5754 || v == 0x5743 ||
                   v == 0x5254 || v == 0x5243;
        }
    }

    // ============================================================================
    // Main PLC Client
    // ============================================================================

    /// <summary>
    /// M-PLC SDK client. Wraps the native client_lib.dll.
    /// Thread-safe: every public method dispatches into the native library,
    /// which uses a per-client mutex.
    /// </summary>
    public class PlcClient : IDisposable
    {
        private const string NativeDll = "client_lib.dll";

        /// <summary>Native limit for a single random-access batch (see plc_client_random_read).</summary>
        public const int MaxRandomAccessItems = 64;

        private IntPtr _handle;
        private bool   _disposed;

        // ---------------------------------------------------------------------
        // Native imports — client lifecycle & protocol selection
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr plc_client_create();

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_destroy(IntPtr client);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_disconnect(IntPtr client);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_is_connected(IntPtr client);

        // ---------------------------------------------------------------------
        // Native imports — primitive-only connect
        //
        // The protocol is fixed at build time, so these take no ProtocolType.
        // ---------------------------------------------------------------------


        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl,
                   CharSet = CharSet.Ansi)]
        private static extern int plc_client_connect_serial(
            IntPtr client,
            string portName,
            int baudRate,
            int dataBits,
            int stopBits,
            char parity,
            byte stationId,
            int timeoutMs);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl,
                   CharSet = CharSet.Ansi)]
        private static extern int plc_client_connect_ethernet(
            IntPtr client,
            string ipAddress,
            int port,
            byte stationId,
            int timeoutMs);


        // ---------------------------------------------------------------------
        // Native imports — 16-bit registers
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_register_ex(
            IntPtr client, uint deviceType, ushort address, out ushort value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_register_ex(
            IntPtr client, uint deviceType, ushort address, ushort value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_registers_ex(
            IntPtr client, uint deviceType, ushort startAddress, ushort count,
            [Out] ushort[] values);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_registers_ex(
            IntPtr client, uint deviceType, ushort startAddress, ushort count,
            ushort[] values);

        // ---------------------------------------------------------------------
        // Native imports — 32-bit registers
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_register_32(
            IntPtr client, uint deviceType, ushort address, out uint value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_register_32(
            IntPtr client, uint deviceType, ushort address, uint value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_registers_32(
            IntPtr client, uint deviceType, ushort startAddress, ushort count,
            [Out] uint[] values);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_registers_32(
            IntPtr client, uint deviceType, ushort startAddress, ushort count,
            uint[] values);

        // ---------------------------------------------------------------------
        // Native imports — discrete
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_discrete_single(
            IntPtr client, byte deviceType, ushort address, out byte value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_discrete_single(
            IntPtr client, byte deviceType, ushort address, byte value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_discrete_batch(
            IntPtr client, byte deviceType, ushort startAddress, ushort count,
            [Out] byte[] values);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_discrete_batch(
            IntPtr client, byte deviceType, ushort startAddress, ushort count,
            byte[] values);

        // ---------------------------------------------------------------------
        // Native imports — PLC control
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_get_system_status(
            IntPtr client, out SystemStatus status);

#if FATEK_BUILD_ASCII
        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_get_detail_system_status(
            IntPtr client, out DetailSystemStatus status);
#endif

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_set_run_stop(IntPtr client, byte run);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_control_discrete(
            IntPtr client, byte deviceType, ushort address, byte action);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_enable_status(
            IntPtr client, byte deviceType, ushort startAddress, ushort count,
            [Out] byte[] enabled);

        // ---------------------------------------------------------------------
        // Native imports — diagnostics
        // ---------------------------------------------------------------------

        // Same In/Out caveat as plc_client_random_read: response is filled by the
        // native layer and must be marked [Out] or it comes back all zeros.
        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_loopback_test(
            IntPtr client, byte[] testData, UIntPtr dataLen,
            [Out] byte[] response, ref UIntPtr responseLen);

        // ---------------------------------------------------------------------
        // Native imports — string address & typed
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl,
                   CharSet = CharSet.Ansi)]
        private static extern int plc_client_read_string(
            IntPtr client, string address, out uint value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl,
                   CharSet = CharSet.Ansi)]
        private static extern int plc_client_write_string(
            IntPtr client, string address, uint value);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl,
                   CharSet = CharSet.Ansi)]
        private static extern int plc_client_read_typed(
            IntPtr client, string address, DataType type, IntPtr outValue);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl,
                   CharSet = CharSet.Ansi)]
        private static extern int plc_client_write_typed(
            IntPtr client, string address, DataType type, IntPtr inValue);

        // ---------------------------------------------------------------------
        // Native imports — random access
        // ---------------------------------------------------------------------

        // [Out] on results is mandatory: without it the CLR marshals the array
        // as In-only (the default for array parameters since .NET 7), hands a
        // copy to the native side and never copies the filled buffer back, so
        // the call succeeds but every RandomReadResult stays zeroed.
        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_random_read(
            IntPtr client, RandomReadItem[] items, ushort count,
            [Out] RandomReadResult[] results);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_random_write(
            IntPtr client, RandomWriteItem[] items, ushort count);

        // ---------------------------------------------------------------------
        // Native imports — config & error reporting
        // ---------------------------------------------------------------------

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr plc_client_get_last_error_string(IntPtr client);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_get_last_error(IntPtr client);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_set_timeout(IntPtr client, int timeoutMs);

        [DllImport(NativeDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_set_retry_count(IntPtr client, int retryCount);

        // ============================================================================
        // Constructor / destructor
        // ============================================================================

        public PlcClient()
        {
            _handle = plc_client_create();
            if (_handle == IntPtr.Zero)
                throw new PlcException("Failed to create PLC client");
        }

        ~PlcClient() => Dispose(false);

        public void Dispose()
        {
            Dispose(true);
            GC.SuppressFinalize(this);
        }

        protected virtual void Dispose(bool disposing)
        {
            if (_disposed) return;
            if (_handle != IntPtr.Zero)
            {
                plc_client_destroy(_handle);
                _handle = IntPtr.Zero;
            }
            _disposed = true;
        }

        private void EnsureAlive()
        {
            if (_disposed || _handle == IntPtr.Zero)
                throw new ObjectDisposedException(nameof(PlcClient));
        }

        // ============================================================================
        // Protocol name / selection
        // ============================================================================

        /// <summary>
        /// Returns the protocol name for the current build. The protocol is
        /// fixed at build time, so this is a compile-time constant.
        /// </summary>
        public string ProtocolName()
        {
            return MPlcBuildInfo.ProtocolName;
        }


        // ============================================================================
        // Connection
        // ============================================================================


        /// <summary>
        /// Connect over Ethernet. Protocol is fixed at compile time
        /// (see MPlcBuildInfo.ProtocolName).
        /// </summary>
        public void ConnectEthernet(string ipAddress,
                                    int port = 500,
                                    byte stationId = 1,
                                    int timeoutMs = 3000)
        {
            EnsureAlive();
            int rc = plc_client_connect_ethernet(
                        _handle, ipAddress, port, stationId, timeoutMs);
            if (rc != 0)
                throw new PlcException($"Ethernet connection failed: {GetLastError()}");
        }

        /// <summary>
        /// Connect over a serial COM port. Handles both physical RS-232 ports
        /// and USB-to-RS232 adapters.
        ///
        /// Defaults are tuned for FBs-series PLCs:
        ///   9600 baud, 7 data bits, 1 stop bit, Even parity, station 1.
        /// </summary>
        public void ConnectSerial(string portName,
                                  int baudRate = 9600,
                                  int dataBits = 7,
                                  int stopBits = 1,
                                  char parity  = 'E',
                                  byte stationId = 1,
                                  int timeoutMs = 3000)
        {
            EnsureAlive();
            int rc = plc_client_connect_serial(
                        _handle, portName, baudRate, dataBits, stopBits,
                        parity, stationId, timeoutMs);
            if (rc != 0)
                throw new PlcException($"Serial connection failed: {GetLastError()}");
        }


        public void Disconnect()
        {
            EnsureAlive();
            plc_client_disconnect(_handle);
        }

        public bool IsConnected()
        {
            EnsureAlive();
            return plc_client_is_connected(_handle) != 0;
        }

        // ============================================================================
        // 16-bit register ops
        // ============================================================================

        public ushort ReadUInt16(ExtendedDeviceType type, ushort address)
        {
            EnsureAlive();
            int rc = plc_client_read_register_ex(_handle, (uint)type, address, out ushort v);
            if (rc != 0)
                throw new PlcException(
                    $"ReadUInt16 {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
            return v;
        }

        public void WriteUInt16(ExtendedDeviceType type, ushort address, ushort value)
        {
            EnsureAlive();
            int rc = plc_client_write_register_ex(_handle, (uint)type, address, value);
            if (rc != 0)
                throw new PlcException(
                    $"WriteUInt16 {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
        }

        public short ReadInt16(ExtendedDeviceType type, ushort address)
            => (short)ReadUInt16(type, address);

        public void WriteInt16(ExtendedDeviceType type, ushort address, short value)
            => WriteUInt16(type, address, (ushort)value);

        public ushort[] ReadRegistersEx(ExtendedDeviceType type,
                                        ushort startAddress, ushort count)
        {
            EnsureAlive();
            ushort[] values = new ushort[count];
            int rc = plc_client_read_registers_ex(_handle, (uint)type,
                                                   startAddress, count, values);
            if (rc != 0)
                throw new PlcException(
                    $"ReadRegistersEx {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
            return values;
        }

        public void WriteRegistersEx(ExtendedDeviceType type,
                                     ushort startAddress, ushort[] values)
        {
            EnsureAlive();
            int rc = plc_client_write_registers_ex(_handle, (uint)type,
                                                    startAddress,
                                                    (ushort)values.Length, values);
            if (rc != 0)
                throw new PlcException(
                    $"WriteRegistersEx {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
        }

        // ============================================================================
        // 32-bit register ops
        // ============================================================================

        public uint ReadUInt32(ExtendedDeviceType type, ushort address)
        {
            EnsureAlive();
            int rc = plc_client_read_register_32(_handle, (uint)type, address, out uint v);
            if (rc != 0)
                throw new PlcException(
                    $"ReadUInt32 {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
            return v;
        }

        public void WriteUInt32(ExtendedDeviceType type, ushort address, uint value)
        {
            EnsureAlive();
            int rc = plc_client_write_register_32(_handle, (uint)type, address, value);
            if (rc != 0)
                throw new PlcException(
                    $"WriteUInt32 {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
        }

        public int ReadInt32(ExtendedDeviceType type, ushort address)
            => (int)ReadUInt32(type, address);

        public void WriteInt32(ExtendedDeviceType type, ushort address, int value)
            => WriteUInt32(type, address, (uint)value);

        public uint[] ReadRegisters32(ExtendedDeviceType type,
                                      ushort startAddress, ushort count)
        {
            EnsureAlive();
            uint[] values = new uint[count];
            int rc = plc_client_read_registers_32(_handle, (uint)type,
                                                   startAddress, count, values);
            if (rc != 0)
                throw new PlcException(
                    $"ReadRegisters32 {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
            return values;
        }

        public void WriteRegisters32(ExtendedDeviceType type,
                                     ushort startAddress, uint[] values)
        {
            EnsureAlive();
            int rc = plc_client_write_registers_32(_handle, (uint)type,
                                                    startAddress,
                                                    (ushort)values.Length, values);
            if (rc != 0)
                throw new PlcException(
                    $"WriteRegisters32 {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
        }

        // ============================================================================
        // Float (IEEE 754, 32-bit) convenience
        // ============================================================================

        public float ReadFloat(ExtendedDeviceType type, ushort address)
        {
            uint bits = ReadUInt32(type, address);
            return BitConverter.Int32BitsToSingle(unchecked((int)bits));
        }

        public void WriteFloat(ExtendedDeviceType type, ushort address, float value)
        {
            uint bits = unchecked((uint)BitConverter.SingleToInt32Bits(value));
            WriteUInt32(type, address, bits);
        }

        // ============================================================================
        // Discrete
        // ============================================================================

        public bool ReadBit(ExtendedDeviceType type, ushort address)
            => ReadDiscrete((DeviceType)(byte)type, address);

        public void WriteBit(ExtendedDeviceType type, ushort address, bool value)
            => WriteDiscrete((DeviceType)(byte)type, address, value);

        public bool ReadDiscrete(DeviceType type, ushort address)
        {
            EnsureAlive();
            int rc = plc_client_read_discrete_single(_handle, (byte)type, address, out byte v);
            if (rc != 0)
                throw new PlcException($"ReadDiscrete {type}{address} failed: {GetLastError()}");
            return v != 0;
        }

        public void WriteDiscrete(DeviceType type, ushort address, bool value)
        {
            EnsureAlive();
            int rc = plc_client_write_discrete_single(_handle, (byte)type, address,
                                                      (byte)(value ? 1 : 0));
            if (rc != 0)
                throw new PlcException($"WriteDiscrete {type}{address} failed: {GetLastError()}");
        }

        public byte[] ReadDiscreteBatch(DeviceType type,
                                        ushort startAddress, ushort count)
        {
            EnsureAlive();
            byte[] values = new byte[count];
            int rc = plc_client_read_discrete_batch(_handle, (byte)type,
                                                     startAddress, count, values);
            if (rc != 0)
                throw new PlcException($"ReadDiscreteBatch {type}{startAddress} failed: {GetLastError()}");
            return values;
        }

        public void WriteDiscreteBatch(DeviceType type,
                                       ushort startAddress, byte[] values)
        {
            EnsureAlive();
            int rc = plc_client_write_discrete_batch(_handle, (byte)type,
                                                      startAddress,
                                                      (ushort)values.Length, values);
            if (rc != 0)
                throw new PlcException($"WriteDiscreteBatch {type}{startAddress} failed: {GetLastError()}");
        }

        public bool[] ReadEnableStatus(DeviceType type,
                                       ushort startAddress, ushort count)
        {
            EnsureAlive();
            byte[] raw = new byte[count];
            int rc = plc_client_read_enable_status(_handle, (byte)type,
                                                    startAddress, count, raw);
            if (rc != 0)
                throw new PlcException($"ReadEnableStatus {type}{startAddress} failed: {GetLastError()}");
            bool[] result = new bool[count];
            for (int i = 0; i < count; i++) result[i] = raw[i] != 0;
            return result;
        }

        // ============================================================================
        // String-address convenience
        // ============================================================================

        public uint Read(string address)
        {
            EnsureAlive();
            int rc = plc_client_read_string(_handle, address, out uint v);
            if (rc != 0)
                throw new PlcException($"Read {address} failed: {GetLastError()}");
            return v;
        }

        public void Write(string address, uint value)
        {
            EnsureAlive();
            int rc = plc_client_write_string(_handle, address, value);
            if (rc != 0)
                throw new PlcException($"Write {address} failed: {GetLastError()}");
        }

        public ushort ReadUInt16(string address) => (ushort)Read(address);
        public void   WriteUInt16(string address, ushort value) => Write(address, value);

        public uint   ReadUInt32(string address) => Read(address);
        public void   WriteUInt32(string address, uint value) => Write(address, value);

        public float ReadFloat(string address)
        {
            EnsureAlive();
            IntPtr ptr = Marshal.AllocHGlobal(sizeof(float));
            try
            {
                int rc = plc_client_read_typed(_handle, address, DataType.FLOAT, ptr);
                if (rc != 0)
                    throw new PlcException($"ReadFloat {address} failed: {GetLastError()}");
                return Marshal.PtrToStructure<float>(ptr);
            }
            finally { Marshal.FreeHGlobal(ptr); }
        }

        public void WriteFloat(string address, float value)
        {
            EnsureAlive();
            IntPtr ptr = Marshal.AllocHGlobal(sizeof(float));
            try
            {
                Marshal.StructureToPtr(value, ptr, false);
                int rc = plc_client_write_typed(_handle, address, DataType.FLOAT, ptr);
                if (rc != 0)
                    throw new PlcException($"WriteFloat {address} failed: {GetLastError()}");
            }
            finally { Marshal.FreeHGlobal(ptr); }
        }

        public bool ReadBit(string address)
        {
            EnsureAlive();
            IntPtr ptr = Marshal.AllocHGlobal(1);
            try
            {
                int rc = plc_client_read_typed(_handle, address, DataType.BIT, ptr);
                if (rc != 0)
                    throw new PlcException($"ReadBit {address} failed: {GetLastError()}");
                return Marshal.ReadByte(ptr) != 0;
            }
            finally { Marshal.FreeHGlobal(ptr); }
        }

        public void WriteBit(string address, bool value)
        {
            EnsureAlive();
            IntPtr ptr = Marshal.AllocHGlobal(1);
            try
            {
                Marshal.WriteByte(ptr, (byte)(value ? 1 : 0));
                int rc = plc_client_write_typed(_handle, address, DataType.BIT, ptr);
                if (rc != 0)
                    throw new PlcException($"WriteBit {address} failed: {GetLastError()}");
            }
            finally { Marshal.FreeHGlobal(ptr); }
        }

        // ============================================================================
        // PLC control
        // ============================================================================

        public SystemStatus GetSystemStatus()
        {
            EnsureAlive();
            int rc = plc_client_get_system_status(_handle, out SystemStatus s);
            if (rc != 0)
                throw new PlcException($"GetSystemStatus failed: {GetLastError()}");
            return s;
        }

#if FATEK_BUILD_ASCII
        /// <summary>
        /// Read the detailed system status block (command "53"): model, OS
        /// version, memory layout. ASCII (FBs series) builds only.
        /// </summary>
        public DetailSystemStatus GetDetailSystemStatus()
        {
            EnsureAlive();
            int rc = plc_client_get_detail_system_status(_handle, out DetailSystemStatus s);
            if (rc != 0)
                throw new PlcException($"GetDetailSystemStatus failed: {GetLastError()}");
            return s;
        }
#endif

        public void SetRunStop(bool run)
        {
            EnsureAlive();
            int rc = plc_client_set_run_stop(_handle, (byte)(run ? 1 : 0));
            if (rc != 0)
                throw new PlcException($"SetRunStop failed: {GetLastError()}");
        }

        public void ControlDiscrete(DeviceType type, ushort address, DiscreteAction action)
        {
            EnsureAlive();
            int rc = plc_client_control_discrete(_handle, (byte)type, address, (byte)action);
            if (rc != 0)
                throw new PlcException($"ControlDiscrete {type}{address} failed: {GetLastError()}");
        }

        // ============================================================================
        // Random access
        // ============================================================================

        public RandomReadResult[] RandomRead(RandomReadItem[] items)
        {
            EnsureAlive();
            if (items == null || items.Length == 0)
                throw new ArgumentException("items must be non-empty", nameof(items));
            if (items.Length > MaxRandomAccessItems)
                throw new ArgumentException(
                    $"items must contain at most {MaxRandomAccessItems} entries", nameof(items));

            var results = new RandomReadResult[items.Length];
            int rc = plc_client_random_read(_handle, items, (ushort)items.Length, results);
            if (rc != 0)
                throw new PlcException($"RandomRead failed: {GetLastError()}");
            return results;
        }

        public void RandomWrite(RandomWriteItem[] items)
        {
            EnsureAlive();
            if (items == null || items.Length == 0)
                throw new ArgumentException("items must be non-empty", nameof(items));
            if (items.Length > MaxRandomAccessItems)
                throw new ArgumentException(
                    $"items must contain at most {MaxRandomAccessItems} entries", nameof(items));

            int rc = plc_client_random_write(_handle, items, (ushort)items.Length);
            if (rc != 0)
                throw new PlcException($"RandomWrite failed: {GetLastError()}");
        }

        // ============================================================================
        // Loopback
        // ============================================================================

        public byte[] LoopbackTest(byte[] testData)
        {
            EnsureAlive();
            if (testData == null || testData.Length == 0)
                throw new ArgumentException("testData must be non-empty", nameof(testData));

            byte[] response = new byte[testData.Length + 16];
            UIntPtr responseLen = new UIntPtr((uint)response.Length);

            int rc = plc_client_loopback_test(
                        _handle,
                        testData,
                        new UIntPtr((uint)testData.Length),
                        response,
                        ref responseLen);

            if (rc != 0)
                throw new PlcException($"LoopbackTest failed: {GetLastError()}");

            int len = (int)responseLen.ToUInt64();
            if (len > response.Length) len = response.Length;
            Array.Resize(ref response, len);
            return response;
        }

        // ============================================================================
        // Configuration
        // ============================================================================

        public void SetTimeout(int timeoutMs)
        {
            EnsureAlive();
            plc_client_set_timeout(_handle, timeoutMs);
        }

        public void SetRetryCount(int retryCount)
        {
            EnsureAlive();
            plc_client_set_retry_count(_handle, retryCount);
        }

        // ============================================================================
        // Error reporting
        // ============================================================================

        public int GetLastErrorCode()
        {
            EnsureAlive();
            return plc_client_get_last_error(_handle);
        }

        public string GetLastError()
        {
            EnsureAlive();
            IntPtr ptr = plc_client_get_last_error_string(_handle);
            return Marshal.PtrToStringAnsi(ptr) ?? "Unknown error";
        }
    }

    // ============================================================================
    // Exception
    // ============================================================================

    public class PlcException : Exception
    {
        public PlcException(string message) : base(message) { }
    }
}