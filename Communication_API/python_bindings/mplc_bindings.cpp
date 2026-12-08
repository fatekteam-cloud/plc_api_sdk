#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/functional.h>
#include <pybind11/stl_bind.h>
#include "MPlcClient.hpp"

namespace py = pybind11;

// ----------------------------------------------------------------------------
// Overload casts — one per member function that has multiple signatures.
// pybind11 cannot infer these from a single &Class::method expression.
// ----------------------------------------------------------------------------

static constexpr auto readUInt16_typed =
    static_cast<uint16_t (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t)>(
        &MPlc::Client::readUInt16);
static constexpr auto readUInt16_str =
    static_cast<uint16_t (MPlc::Client::*)(const std::string&)>(
        &MPlc::Client::readUInt16);

static constexpr auto writeUInt16_typed =
    static_cast<void (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t, uint16_t)>(
        &MPlc::Client::writeUInt16);
static constexpr auto writeUInt16_str =
    static_cast<void (MPlc::Client::*)(const std::string&, uint16_t)>(
        &MPlc::Client::writeUInt16);

static constexpr auto readUInt32_typed =
    static_cast<uint32_t (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t)>(
        &MPlc::Client::readUInt32);
static constexpr auto readUInt32_str =
    static_cast<uint32_t (MPlc::Client::*)(const std::string&)>(
        &MPlc::Client::readUInt32);

static constexpr auto writeUInt32_typed =
    static_cast<void (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t, uint32_t)>(
        &MPlc::Client::writeUInt32);
static constexpr auto writeUInt32_str =
    static_cast<void (MPlc::Client::*)(const std::string&, uint32_t)>(
        &MPlc::Client::writeUInt32);

static constexpr auto readFloat_typed =
    static_cast<float (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t)>(
        &MPlc::Client::readFloat);
static constexpr auto readFloat_str =
    static_cast<float (MPlc::Client::*)(const std::string&)>(
        &MPlc::Client::readFloat);

static constexpr auto writeFloat_typed =
    static_cast<void (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t, float)>(
        &MPlc::Client::writeFloat);
static constexpr auto writeFloat_str =
    static_cast<void (MPlc::Client::*)(const std::string&, float)>(
        &MPlc::Client::writeFloat);

static constexpr auto readBit_typed =
    static_cast<bool (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t)>(
        &MPlc::Client::readBit);
static constexpr auto readBit_str =
    static_cast<bool (MPlc::Client::*)(const std::string&)>(
        &MPlc::Client::readBit);

static constexpr auto writeBit_typed =
    static_cast<void (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t, bool)>(
        &MPlc::Client::writeBit);
static constexpr auto writeBit_str =
    static_cast<void (MPlc::Client::*)(const std::string&, bool)>(
        &MPlc::Client::writeBit);

static constexpr auto writeInt16_typed =
    static_cast<void (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t, int16_t)>(
        &MPlc::Client::writeInt16);
static constexpr auto writeInt32_typed =
    static_cast<void (MPlc::Client::*)(MPlc::ExtendedDeviceType, uint16_t, int32_t)>(
        &MPlc::Client::writeInt32);


PYBIND11_MODULE(mplc, m) {
    m.doc() = "M-PLC Communication SDK - Python Bindings";
    // Version comes from sdk_version.ini via CMake (see CMakeLists.txt); the
    // fallback keeps a hand-rolled compile working.
#ifndef MPLC_VERSION_STRING
#define MPLC_VERSION_STRING "0.0.0"
#endif
    m.attr("__version__") = MPLC_VERSION_STRING;

    /* ========================================================================
     * Protocol identification (compile-time constant)
     * ======================================================================== */
    m.attr("PROTOCOL_NAME") = MPLC_PROTOCOL_NAME;

    /* ========================================================================
     * Constants
     * ======================================================================== */

    // Bit devices
    m.attr("DEVICE_X") = 0x58;
    m.attr("DEVICE_Y") = 0x59;
    m.attr("DEVICE_M") = 0x4D;
    m.attr("DEVICE_S") = 0x53;
    m.attr("DEVICE_T") = 0x54;
    m.attr("DEVICE_C") = 0x43;

    // 16-bit register types
    m.attr("REGISTER_D") = 0x44;
    m.attr("REGISTER_R") = 0x52;
    m.attr("REGISTER_F") = 0x46;

    // 16-bit word devices
    m.attr("DEVICE_WX") = 0x5758;
    m.attr("DEVICE_WY") = 0x5759;
    m.attr("DEVICE_WM") = 0x574D;
    m.attr("DEVICE_WS") = 0x5753;
    m.attr("DEVICE_WT") = 0x5754;
    m.attr("DEVICE_WC") = 0x5743;
    m.attr("DEVICE_RT") = 0x5254;
    m.attr("DEVICE_RC") = 0x5243;

    // 32-bit registers
    m.attr("DEVICE_DD") = 0x4444;
    m.attr("DEVICE_DR") = 0x4452;
    m.attr("DEVICE_DF") = 0x4446;

    // Extended 32-bit
    m.attr("DEVICE_DWX") = 0x445758;
    m.attr("DEVICE_DWY") = 0x445759;
    m.attr("DEVICE_DWM") = 0x44574D;
    m.attr("DEVICE_DWS") = 0x445753;
    m.attr("DEVICE_DWT") = 0x445754;
    m.attr("DEVICE_DWC") = 0x445743;
    m.attr("DEVICE_DRT") = 0x445254;
    m.attr("DEVICE_DRC") = 0x445243;

    // Discrete actions
    m.attr("ACTION_DISABLE") = 0x01;
    m.attr("ACTION_ENABLE")  = 0x02;
    m.attr("ACTION_SET")     = 0x03;
    m.attr("ACTION_RESET")   = 0x04;

    // Data types
    m.attr("TYPE_BIT")   = 0;
    m.attr("TYPE_BYTE")  = 1;
    m.attr("TYPE_WORD")  = 2;
    m.attr("TYPE_INT")   = 3;
    m.attr("TYPE_DWORD") = 4;
    m.attr("TYPE_DINT")  = 5;
    m.attr("TYPE_FLOAT") = 6;
    m.attr("TYPE_AUTO")  = 255;

    /* ========================================================================
     * Enums
     * ======================================================================== */

    // ProtocolType is only present in COMBINED builds.

    py::enum_<MPlc::DeviceType>(m, "DeviceType")
        .value("X", MPlc::DeviceType::X)
        .value("Y", MPlc::DeviceType::Y)
        .value("M", MPlc::DeviceType::M)
        .value("S", MPlc::DeviceType::S)
        .value("T", MPlc::DeviceType::T)
        .value("C", MPlc::DeviceType::C)
        .export_values();

    py::enum_<MPlc::ExtendedDeviceType>(m, "ExtendedDeviceType")
        .value("X",   MPlc::ExtendedDeviceType::X)
        .value("Y",   MPlc::ExtendedDeviceType::Y)
        .value("M",   MPlc::ExtendedDeviceType::M)
        .value("S",   MPlc::ExtendedDeviceType::S)
        .value("T",   MPlc::ExtendedDeviceType::T)
        .value("C",   MPlc::ExtendedDeviceType::C)
        .value("D",   MPlc::ExtendedDeviceType::D)
        .value("R",   MPlc::ExtendedDeviceType::R)
        .value("F",   MPlc::ExtendedDeviceType::F)
        .value("WX",  MPlc::ExtendedDeviceType::WX)
        .value("WY",  MPlc::ExtendedDeviceType::WY)
        .value("WM",  MPlc::ExtendedDeviceType::WM)
        .value("WS",  MPlc::ExtendedDeviceType::WS)
        .value("WT",  MPlc::ExtendedDeviceType::WT)
        .value("WC",  MPlc::ExtendedDeviceType::WC)
        .value("RT",  MPlc::ExtendedDeviceType::RT)
        .value("RC",  MPlc::ExtendedDeviceType::RC)
        .value("DD",  MPlc::ExtendedDeviceType::DD)
        .value("DR",  MPlc::ExtendedDeviceType::DR)
        .value("DF",  MPlc::ExtendedDeviceType::DF)
        .value("DWX", MPlc::ExtendedDeviceType::DWX)
        .value("DWY", MPlc::ExtendedDeviceType::DWY)
        .value("DWM", MPlc::ExtendedDeviceType::DWM)
        .value("DWS", MPlc::ExtendedDeviceType::DWS)
        .value("DWT", MPlc::ExtendedDeviceType::DWT)
        .value("DWC", MPlc::ExtendedDeviceType::DWC)
        .value("DRT", MPlc::ExtendedDeviceType::DRT)
        .value("DRC", MPlc::ExtendedDeviceType::DRC)
        .export_values();

    py::enum_<MPlc::DataType>(m, "DataType")
        .value("BIT",   MPlc::DataType::BIT)
        .value("BYTE",  MPlc::DataType::BYTE)
        .value("WORD",  MPlc::DataType::WORD)
        .value("INT",   MPlc::DataType::INT)
        .value("DWORD", MPlc::DataType::DWORD)
        .value("DINT",  MPlc::DataType::DINT)
        .value("FLOAT", MPlc::DataType::FLOAT)
        .export_values();

    py::enum_<MPlc::DiscreteAction>(m, "DiscreteAction")
        .value("DISABLE", MPlc::DiscreteAction::Disable)
        .value("ENABLE",  MPlc::DiscreteAction::Enable)
        .value("SET",     MPlc::DiscreteAction::Set)
        .value("RESET",   MPlc::DiscreteAction::Reset)
        .export_values();

    py::enum_<MPlc::ConnectionType>(m, "ConnectionType")
        .value("ETHERNET", MPlc::ConnectionType::ETHERNET)
        .value("SERIAL",   MPlc::ConnectionType::SERIAL)
        .value("USB",      MPlc::ConnectionType::USB)
        .export_values();

    /* ========================================================================
     * Structs
     * ======================================================================== */

    py::class_<MPlc::ConnectionParams>(m, "ConnectionParams")
        .def(py::init<>())
        .def_readwrite("ip_address",  &MPlc::ConnectionParams::ipAddress)
        .def_readwrite("port",        &MPlc::ConnectionParams::port)
        .def_readwrite("timeout_ms",  &MPlc::ConnectionParams::timeoutMs)
        .def_readwrite("retry_count", &MPlc::ConnectionParams::retryCount)
        .def_readwrite("station_id",  &MPlc::ConnectionParams::stationId)
        ;

    py::class_<MPlc::SerialParams>(m, "SerialParams")
        .def(py::init<>())
        .def_readwrite("port_name", &MPlc::SerialParams::portName)
        .def_readwrite("baud_rate", &MPlc::SerialParams::baudRate)
        .def_readwrite("data_bits", &MPlc::SerialParams::dataBits)
        .def_readwrite("stop_bits", &MPlc::SerialParams::stopBits)
        .def_readwrite("parity",    &MPlc::SerialParams::parity);

    py::class_<MPlc::ExtendedConnectionParams>(m, "ExtendedConnectionParams")
        .def(py::init<>())
        .def_readwrite("type",        &MPlc::ExtendedConnectionParams::type)
        .def_readwrite("timeout_ms",  &MPlc::ExtendedConnectionParams::timeoutMs)
        .def_readwrite("retry_count", &MPlc::ExtendedConnectionParams::retryCount)
        .def_readwrite("station_id",  &MPlc::ExtendedConnectionParams::stationId)
        .def_readwrite("ip_address",  &MPlc::ExtendedConnectionParams::ipAddress)
        .def_readwrite("port",        &MPlc::ExtendedConnectionParams::port)
        .def_readwrite("serial",      &MPlc::ExtendedConnectionParams::serial)
        ;

    py::class_<MPlc::SystemStatus>(m, "SystemStatus")
        .def_readonly("is_running",          &MPlc::SystemStatus::isRunning)
        .def_readonly("battery_low",         &MPlc::SystemStatus::batteryLow)
        .def_readonly("checksum_error",      &MPlc::SystemStatus::checksumError)
        .def_readonly("memory_card_present", &MPlc::SystemStatus::memoryCardPresent)
        .def_readonly("watchdog_timeout",    &MPlc::SystemStatus::watchdogTimeout)
        .def_readonly("id_set",              &MPlc::SystemStatus::idSet)
        .def_readonly("emergency_stop",      &MPlc::SystemStatus::emergencyStop)
        .def("__str__",                      &MPlc::SystemStatus::toString);

#if defined(FATEK_BUILD_ASCII)
    /* Command "53" detailed status - ASCII (FBs series) only. */
    py::class_<MPlc::DetailSystemStatus>(m, "DetailSystemStatus")
        .def_readonly("is_running",          &MPlc::DetailSystemStatus::isRunning)
        .def_readonly("battery_low",         &MPlc::DetailSystemStatus::batteryLow)
        .def_readonly("checksum_error",      &MPlc::DetailSystemStatus::checksumError)
        .def_readonly("memory_card_present", &MPlc::DetailSystemStatus::memoryCardPresent)
        .def_readonly("watchdog_timeout",    &MPlc::DetailSystemStatus::watchdogTimeout)
        .def_readonly("id_set",              &MPlc::DetailSystemStatus::idSet)
        .def_readonly("emergency_stop",      &MPlc::DetailSystemStatus::emergencyStop)
        .def_readonly("plc_type",            &MPlc::DetailSystemStatus::plcType)
        .def_readonly("io_point_code",       &MPlc::DetailSystemStatus::ioPointCode)
        .def_readonly("os_version",          &MPlc::DetailSystemStatus::osVersion)
        .def_readonly("ladder_size",         &MPlc::DetailSystemStatus::ladderSize)
        .def_readonly("discrete_input",      &MPlc::DetailSystemStatus::discreteInput)
        .def_readonly("discrete_output",     &MPlc::DetailSystemStatus::discreteOutput)
        .def_readonly("register_input",      &MPlc::DetailSystemStatus::registerInput)
        .def_readonly("register_output",     &MPlc::DetailSystemStatus::registerOutput)
        .def_readonly("m_relay",             &MPlc::DetailSystemStatus::mRelay)
        .def_readonly("s_relay",             &MPlc::DetailSystemStatus::sRelay)
        .def_readonly("l_relay",             &MPlc::DetailSystemStatus::lRelay)
        .def_readonly("r_register",          &MPlc::DetailSystemStatus::rRegister)
        .def_readonly("d_register",          &MPlc::DetailSystemStatus::dRegister)
        .def_readonly("timer",               &MPlc::DetailSystemStatus::timer)
        .def_readonly("counter",             &MPlc::DetailSystemStatus::counter)
        .def_readonly("raw",                 &MPlc::DetailSystemStatus::raw)
        .def("__str__",                      &MPlc::DetailSystemStatus::toString);
#endif

    py::register_exception<MPlc::PlcException>(m, "PlcException");

    /* ========================================================================
     * Helper functions
     * ======================================================================== */

    m.def("is_32bit_device", [](MPlc::ExtendedDeviceType t) { return MPlc::is32BitDevice(t); });
    m.def("is_bit_device",   [](MPlc::ExtendedDeviceType t) { return MPlc::isBitDevice(t); });
    m.def("device_type_to_string", [](MPlc::ExtendedDeviceType t) { return MPlc::deviceTypeToString(t); });

    /* ========================================================================
     * Main Client class
     * ======================================================================== */

    py::class_<MPlc::Client>(m, "Client")
        .def(py::init<>())

        // ── Connection ────────────────────────────────────────────
        .def("connect",      &MPlc::Client::connect,   py::arg("params"))
        .def("connect_ex",   &MPlc::Client::connectEx, py::arg("params"))

        // Single-protocol build: no protocol parameter.
        .def("connect_serial", &MPlc::Client::connectSerial,
             py::arg("port_name"),
             py::arg("baud_rate")  = 9600,
             py::arg("data_bits")  = 7,
             py::arg("stop_bits")  = 1,
             py::arg("parity")     = 'E',
             py::arg("station_id") = 1,
             py::arg("timeout_ms") = 3000)

        .def("connect_ethernet", &MPlc::Client::connectEthernet,
             py::arg("ip_address"),
             py::arg("port")       = 500,
             py::arg("station_id") = 1,
             py::arg("timeout_ms") = 3000)

        .def("disconnect",   &MPlc::Client::disconnect)
        .def("is_connected", &MPlc::Client::isConnected)

        // ── Protocol selection (COMBINED only) ───────────────────
        .def("protocol_name", &MPlc::Client::protocolName)

        // ── Word device ops ───────────────────────────────────────
        .def("read_word_device",  &MPlc::Client::readWordDevice,
             py::arg("type"), py::arg("address"))
        .def("write_word_device", &MPlc::Client::writeWordDevice,
             py::arg("type"), py::arg("address"), py::arg("value"))

        // ── Discrete ops ─────────────────────────────────────────
        .def("read_discrete",  &MPlc::Client::readDiscrete,
             py::arg("device_type"), py::arg("address"))
        .def("write_discrete", &MPlc::Client::writeDiscrete,
             py::arg("device_type"), py::arg("address"), py::arg("value"))

        // ── PLC control ───────────────────────────────────────────
        .def("get_system_status",  &MPlc::Client::getSystemStatus)
#if defined(FATEK_BUILD_ASCII)
        .def("get_detail_system_status", &MPlc::Client::getDetailSystemStatus)
#endif
        .def("set_run_stop",       &MPlc::Client::setRunStop,       py::arg("run"))
        .def("control_discrete",   &MPlc::Client::controlDiscrete,
             py::arg("device_type"), py::arg("address"), py::arg("action"))
        .def("read_enable_status", &MPlc::Client::readEnableStatus,
             py::arg("device_type"), py::arg("start_address"), py::arg("count"))

        // ── Diagnostics / config ─────────────────────────────────
        .def("loopback_test", [](MPlc::Client& c, py::bytes data) {
            std::string s = data;
            std::vector<uint8_t> in(s.begin(), s.end());
            std::vector<uint8_t> out = c.loopbackTest(in);
            return py::bytes(reinterpret_cast<const char*>(out.data()),
                             out.size());
        }, py::arg("data"))
        .def("get_last_error",  &MPlc::Client::getLastError)
        .def("set_timeout",     &MPlc::Client::setTimeout,   py::arg("timeout_ms"))
        .def("set_retry_count", &MPlc::Client::setRetryCount, py::arg("retry_count"))

        // ── High-level string-address ops ────────────────────────
        .def("read",           &MPlc::Client::read,           py::arg("address"))
        .def("write",          &MPlc::Client::write,          py::arg("address"), py::arg("value"))
        .def("read_multiple",  &MPlc::Client::readMultiple,   py::arg("addresses"))
        .def("write_multiple", &MPlc::Client::writeMultiple,  py::arg("addresses"), py::arg("values"))

        // ── Overloaded typed + string methods ────────────────────
        .def("read_uint16",  readUInt16_typed, py::arg("type"), py::arg("address"))
        .def("read_uint16",  readUInt16_str,   py::arg("address"))

        .def("write_uint16", writeUInt16_typed, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_uint16", writeUInt16_str,   py::arg("address"), py::arg("value"))

        .def("read_int16", [](MPlc::Client& c, MPlc::ExtendedDeviceType t, uint16_t a) {
            py::gil_scoped_release rel;
            return c.readInt16(t, a);
        }, py::arg("type"), py::arg("address"))

        .def("write_int16", writeInt16_typed,
             py::arg("type"), py::arg("address"), py::arg("value"))

        .def("read_uint32",  readUInt32_typed, py::arg("type"), py::arg("address"))
        .def("read_uint32",  readUInt32_str,   py::arg("address"))

        .def("write_uint32", writeUInt32_typed, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_uint32", writeUInt32_str,   py::arg("address"), py::arg("value"))

        .def("read_int32", [](MPlc::Client& c, MPlc::ExtendedDeviceType t, uint16_t a) {
            py::gil_scoped_release rel;
            return c.readInt32(t, a);
        }, py::arg("type"), py::arg("address"))

        .def("write_int32", writeInt32_typed,
             py::arg("type"), py::arg("address"), py::arg("value"))

        .def("read_float",  readFloat_typed, py::arg("type"), py::arg("address"))
        .def("read_float",  readFloat_str,   py::arg("address"))

        .def("write_float", writeFloat_typed, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_float", writeFloat_str,   py::arg("address"), py::arg("value"))

        .def("read_bit",  readBit_typed, py::arg("type"), py::arg("address"))
        .def("read_bit",  readBit_str,   py::arg("address"))

        .def("write_bit", writeBit_typed, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_bit", writeBit_str,   py::arg("address"), py::arg("value"))

        // ── Typed by string address ──────────────────────────────
        .def("read_typed",  &MPlc::Client::readTyped,  py::arg("address"))
        .def("write_typed", &MPlc::Client::writeTyped, py::arg("address"), py::arg("value"))

        // ── Batch typed ops ──────────────────────────────────────
        .def("read_registers_ex", [](MPlc::Client& c, MPlc::ExtendedDeviceType t,
                                      uint16_t start, uint16_t count) {
            std::vector<uint16_t> v(count);
            c.readRegistersEx(static_cast<uint32_t>(t), start, count, v);
            return v;
        }, py::arg("type"), py::arg("start_address"), py::arg("count"))

        .def("write_registers_ex", [](MPlc::Client& c, MPlc::ExtendedDeviceType t,
                                       uint16_t start, const std::vector<uint16_t>& v) {
            c.writeRegistersEx(static_cast<uint32_t>(t), start,
                               static_cast<uint16_t>(v.size()), v.data());
        }, py::arg("type"), py::arg("start_address"), py::arg("values"))

        .def("read_registers_32", [](MPlc::Client& c, MPlc::ExtendedDeviceType t,
                                      uint16_t start, uint16_t count) {
            std::vector<uint32_t> v(count);
            c.readRegisters32(static_cast<uint32_t>(t), start, count, v);
            return v;
        }, py::arg("type"), py::arg("start_address"), py::arg("count"))

        .def("write_registers_32", [](MPlc::Client& c, MPlc::ExtendedDeviceType t,
                                       uint16_t start, const std::vector<uint32_t>& v) {
            c.writeRegisters32(static_cast<uint32_t>(t), start,
                               static_cast<uint16_t>(v.size()), v.data());
        }, py::arg("type"), py::arg("start_address"), py::arg("values"))

        // ── Subscriptions ─────────────────────────────────────────
        .def("subscribe_register", [](MPlc::Client& c, uint16_t addr,
                                       py::function cb, int ms) {
            return c.subscribeRegister(addr,
                [cb](const std::string& a, uint32_t v) {
                    py::gil_scoped_acquire acq;
                    cb(a, v);
                }, ms);
        }, py::arg("address"), py::arg("callback"), py::arg("interval_ms") = 1000)

        .def("subscribe_discrete", [](MPlc::Client& c, uint8_t dt, uint16_t addr,
                                        py::function cb, int ms) {
            return c.subscribeDiscrete(dt, addr,
                [cb](const std::string& a, uint32_t v) {
                    py::gil_scoped_acquire acq;
                    cb(a, v);
                }, ms);
        }, py::arg("device_type"), py::arg("address"),
           py::arg("callback"), py::arg("interval_ms") = 1000)

        .def("unsubscribe",     &MPlc::Client::unsubscribe,    py::arg("handle"))
        .def("unsubscribe_all", &MPlc::Client::unsubscribeAll)

        .def("set_connection_callback", &MPlc::Client::setConnectionCallback, py::arg("callback"))
        .def("set_error_callback",      &MPlc::Client::setErrorCallback,      py::arg("callback"));

    /* ========================================================================
     * PlcValue
     * ======================================================================== */

    py::enum_<MPlc::PlcValue::Type>(m, "PlcValueType")
        .value("BIT",   MPlc::PlcValue::Type::BIT)
        .value("WORD",  MPlc::PlcValue::Type::WORD)
        .value("INT",   MPlc::PlcValue::Type::INT)
        .value("DWORD", MPlc::PlcValue::Type::DWORD)
        .value("DINT",  MPlc::PlcValue::Type::DINT)
        .value("FLOAT", MPlc::PlcValue::Type::FLOAT)
        .export_values();

    py::class_<MPlc::PlcValue>(m, "PlcValue")
        .def(py::init<>())
        .def(py::init<bool>())
        .def(py::init<uint16_t>())
        .def(py::init<int16_t>())
        .def(py::init<uint32_t>())
        .def(py::init<int32_t>())
        .def(py::init<float>())
        .def_property_readonly("type", [](const MPlc::PlcValue& v) { return v.type; })
        .def("is_bit",   &MPlc::PlcValue::isBit)
        .def("is_word",  &MPlc::PlcValue::isWord)
        .def("is_int",   &MPlc::PlcValue::isInt)
        .def("is_dword", &MPlc::PlcValue::isDWord)
        .def("is_dint",  &MPlc::PlcValue::isDInt)
        .def("is_float", &MPlc::PlcValue::isFloat)
        .def("as_bit",   &MPlc::PlcValue::asBit)
        .def("as_word",  &MPlc::PlcValue::asWord)
        .def("as_int",   &MPlc::PlcValue::asInt)
        .def("as_dword", &MPlc::PlcValue::asDWord)
        .def("as_dint",  &MPlc::PlcValue::asDInt)
        .def("as_float", &MPlc::PlcValue::asFloat)
        .def("__bool__",  &MPlc::PlcValue::asBit)
        .def("__int__",   &MPlc::PlcValue::asInt)
        .def("__float__", &MPlc::PlcValue::asFloat)
        .def("__repr__", [](const MPlc::PlcValue& v) {
            if (v.isBit())   return py::str("PlcValue(bit={})").format(v.asBit());
            if (v.isWord())  return py::str("PlcValue(word={})").format(v.asWord());
            if (v.isInt())   return py::str("PlcValue(int={})").format(v.asInt());
            if (v.isDWord()) return py::str("PlcValue(dword={})").format(v.asDWord());
            if (v.isDInt())  return py::str("PlcValue(dint={})").format(v.asDInt());
            if (v.isFloat()) return py::str("PlcValue(float={})").format(v.asFloat());
            return py::str("PlcValue()");
        });
}