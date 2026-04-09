using System;
using System.Runtime.InteropServices;
using System.Text;

namespace MPlc
{
    /// <summary>
    /// Device types for discrete operations
    /// </summary>
    public enum DeviceType : byte
    {
        X = 0x58,
        Y = 0x59,
        M = 0x4D,
        S = 0x53,
        T = 0x54,
        C = 0x43
    }

    /// <summary>
    /// Discrete control actions
    /// </summary>
    public enum DiscreteAction : byte
    {
        Disable = 0x01,
        Enable = 0x02,
        Set = 0x03,
        Reset = 0x04
    }

    /// <summary>
    /// PLC System Status
    /// </summary>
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

        public bool IsRunning => isRunning != 0;
        public bool BatteryLow => batteryLow != 0;
        public bool ChecksumError => checksumError != 0;
        public bool MemoryCardPresent => memoryCardPresent != 0;
        public bool WatchdogTimeout => watchdogTimeout != 0;
        public bool IdSet => idSet != 0;
        public bool EmergencyStop => emergencyStop != 0;

        public override string ToString()
        {
            return $"PLC Status:\n" +
                   $"  RUN:           {(IsRunning ? "RUNNING" : "STOPPED")}\n" +
                   $"  Battery Low:   {(BatteryLow ? "WARNING" : "OK")}\n" +
                   $"  Checksum Err:  {(ChecksumError ? "ERROR" : "OK")}\n" +
                   $"  SD Card:       {(MemoryCardPresent ? "Present" : "None")}\n" +
                   $"  WDT Timeout:   {(WatchdogTimeout ? "TIMEOUT" : "OK")}\n" +
                   $"  ID Set:        {(IdSet ? "Set" : "Not Set")}\n" +
                   $"  Emergency Stop:{(EmergencyStop ? "ACTIVE" : "Normal")}";
        }
    }

    /// <summary>
    /// Connection parameters
    /// </summary>
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    public struct ConnectionParams
    {
        public string ipAddress;
        public int port;
        public int timeoutMs;
        public int retryCount;
        public byte stationId;
    }

    /// <summary>
    /// Main PLC Client for C#
    /// </summary>
    public class PlcClient : IDisposable
    {
        private IntPtr _handle;
        private bool _disposed = false;

        // ==================== DLL Imports ====================

        private const string ClientDll = "client_lib.dll";

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr plc_client_create();

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_destroy(IntPtr client);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_connect(IntPtr client, ref ConnectionParams parameters);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_disconnect(IntPtr client);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_is_connected(IntPtr client);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_register(IntPtr client, ushort address, out ushort value);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_register(IntPtr client, ushort address, ushort value);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_registers(IntPtr client, ushort startAddress, ushort count, [Out] ushort[] values);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_registers(IntPtr client, ushort startAddress, ushort count, ushort[] values);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_read_discrete_single(IntPtr client, byte deviceType, ushort address, out byte value);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_write_discrete_single(IntPtr client, byte deviceType, ushort address, byte value);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_get_system_status(IntPtr client, out SystemStatus status);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_set_run_stop(IntPtr client, byte run);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_control_discrete(IntPtr client, byte deviceType, ushort address, byte action);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern int plc_client_loopback_test(IntPtr client, byte[] testData, int dataLen, byte[] response, ref int responseLen);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr plc_client_get_last_error_string(IntPtr client);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_set_timeout(IntPtr client, int timeoutMs);

        [DllImport(ClientDll, CallingConvention = CallingConvention.Cdecl)]
        private static extern void plc_client_set_retry_count(IntPtr client, int retryCount);

        // ==================== Constructor / Destructor ====================

        public PlcClient()
        {
            _handle = plc_client_create();
            if (_handle == IntPtr.Zero)
                throw new Exception("Failed to create PLC client");
        }

        ~PlcClient()
        {
            Dispose(false);
        }

        public void Dispose()
        {
            Dispose(true);
            GC.SuppressFinalize(this);
        }

        protected virtual void Dispose(bool disposing)
        {
            if (!_disposed)
            {
                if (_handle != IntPtr.Zero)
                {
                    plc_client_destroy(_handle);
                    _handle = IntPtr.Zero;
                }
                _disposed = true;
            }
        }

        // ==================== Connection ====================

        public void Connect(ConnectionParams parameters)
        {
            int result = plc_client_connect(_handle, ref parameters);
            if (result != 0)
                throw new Exception($"Connection failed: {GetLastError()}");
        }

        public void Disconnect()
        {
            plc_client_disconnect(_handle);
        }

        public bool IsConnected()
        {
            return plc_client_is_connected(_handle) != 0;
        }

        // ==================== Register Operations ====================

        public ushort ReadRegister(ushort address)
        {
            ushort value;
            int result = plc_client_read_register(_handle, address, out value);
            if (result != 0)
                throw new Exception($"Read register failed: {GetLastError()}");
            return value;
        }

        public void WriteRegister(ushort address, ushort value)
        {
            int result = plc_client_write_register(_handle, address, value);
            if (result != 0)
                throw new Exception($"Write register failed: {GetLastError()}");
        }

        public ushort[] ReadRegisters(ushort startAddress, ushort count)
        {
            ushort[] values = new ushort[count];
            int result = plc_client_read_registers(_handle, startAddress, count, values);
            if (result != 0)
                throw new Exception($"Read registers failed: {GetLastError()}");
            return values;
        }

        public void WriteRegisters(ushort startAddress, ushort[] values)
        {
            int result = plc_client_write_registers(_handle, startAddress, (ushort)values.Length, values);
            if (result != 0)
                throw new Exception($"Write registers failed: {GetLastError()}");
        }

        // ==================== Discrete Operations ====================

        public bool ReadDiscrete(DeviceType deviceType, ushort address)
        {
            byte value;
            int result = plc_client_read_discrete_single(_handle, (byte)deviceType, address, out value);
            if (result != 0)
                throw new Exception($"Read discrete failed: {GetLastError()}");
            return value != 0;
        }

        public void WriteDiscrete(DeviceType deviceType, ushort address, bool value)
        {
            int result = plc_client_write_discrete_single(_handle, (byte)deviceType, address, (byte)(value ? 1 : 0));
            if (result != 0)
                throw new Exception($"Write discrete failed: {GetLastError()}");
        }

        // ==================== PLC Control ====================

        public SystemStatus GetSystemStatus()
        {
            SystemStatus status;
            int result = plc_client_get_system_status(_handle, out status);
            if (result != 0)
                throw new Exception($"Get system status failed: {GetLastError()}");
            return status;
        }

        public void SetRunStop(bool run)
        {
            int result = plc_client_set_run_stop(_handle, (byte)(run ? 1 : 0));
            if (result != 0)
                throw new Exception($"Set RUN/STOP failed: {GetLastError()}");
        }

        public void ControlDiscrete(DeviceType deviceType, ushort address, DiscreteAction action)
        {
            int result = plc_client_control_discrete(_handle, (byte)deviceType, address, (byte)action);
            if (result != 0)
                throw new Exception($"Control discrete failed: {GetLastError()}");
        }

        // ==================== Diagnostics ====================

        public byte[] LoopbackTest(byte[] testData)
        {
            byte[] response = new byte[testData.Length];
            int responseLen = response.Length;
            int result = plc_client_loopback_test(_handle, testData, testData.Length, response, ref responseLen);
            if (result != 0)
                throw new Exception($"Loopback test failed: {GetLastError()}");
            
            Array.Resize(ref response, responseLen);
            return response;
        }

        public string GetLastError()
        {
            IntPtr errorPtr = plc_client_get_last_error_string(_handle);
            return Marshal.PtrToStringAnsi(errorPtr) ?? "Unknown error";
        }

        // ==================== Configuration ====================

        public void SetTimeout(int timeoutMs)
        {
            plc_client_set_timeout(_handle, timeoutMs);
        }

        public void SetRetryCount(int retryCount)
        {
            plc_client_set_retry_count(_handle, retryCount);
        }
    }
}