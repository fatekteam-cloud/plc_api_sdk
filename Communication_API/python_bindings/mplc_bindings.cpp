#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/functional.h>
#include <pybind11/stl_bind.h>
#include "MPlcClient.hpp"

namespace py = pybind11;

PYBIND11_MODULE(mplc, m) {
    m.doc() = "M-PLC Communication SDK - Python Bindings";
    m.attr("__version__") = "1.1.0";
    
    // ==================== Constants ====================
    
    // Bit device type constants
    m.attr("DEVICE_X") = 0x58;
    m.attr("DEVICE_Y") = 0x59;
    m.attr("DEVICE_M") = 0x4D;
    m.attr("DEVICE_S") = 0x53;
    m.attr("DEVICE_T") = 0x54;
    m.attr("DEVICE_C") = 0x43;
    
    // 16-bit register type constants
    m.attr("REGISTER_D") = 0x44;
    m.attr("REGISTER_R") = 0x52;
    m.attr("REGISTER_F") = 0x46;
    
    // 16-bit Word device constants (UperLogic compatible)
    m.attr("DEVICE_WX") = 0x5758;
    m.attr("DEVICE_WY") = 0x5759;
    m.attr("DEVICE_WM") = 0x574D;
    m.attr("DEVICE_WS") = 0x5753;   // Word Step - ADDED
    m.attr("DEVICE_WT") = 0x5754;   // Word Timer - ADDED
    m.attr("DEVICE_WC") = 0x5743;   // Word Counter - ADDED
    
    // 32-bit register constants
    m.attr("DEVICE_DD") = 0x4444;
    m.attr("DEVICE_DR") = 0x4452;
    m.attr("DEVICE_DF") = 0x4446;
    
    // Extended 32-bit device constants (UperLogic compatible)
    m.attr("DEVICE_DWX") = 0x445758;  // Double Word Input - ADDED
    m.attr("DEVICE_DWY") = 0x445759;  // Double Word Output - ADDED
    m.attr("DEVICE_DWM") = 0x44574D;  // Double Word Internal - ADDED
    m.attr("DEVICE_DWS") = 0x445753;  // Double Word Step - ADDED
    m.attr("DEVICE_DWT") = 0x445754;  // Double Word Timer - ADDED
    m.attr("DEVICE_DWC") = 0x445743;  // Double Word Counter - ADDED
    m.attr("DEVICE_DRT") = 0x445254;  // Double Retentive Timer - ADDED
    m.attr("DEVICE_DRC") = 0x445243;  // Double Retentive Counter - ADDED
    
    // Discrete actions
    m.attr("ACTION_DISABLE") = 0x01;
    m.attr("ACTION_ENABLE") = 0x02;
    m.attr("ACTION_SET") = 0x03;
    m.attr("ACTION_RESET") = 0x04;
    
    // Data types
    m.attr("TYPE_BIT") = 0;
    m.attr("TYPE_BYTE") = 1;
    m.attr("TYPE_WORD") = 2;
    m.attr("TYPE_INT") = 3;
    m.attr("TYPE_DWORD") = 4;
    m.attr("TYPE_DINT") = 5;
    m.attr("TYPE_FLOAT") = 6;
    m.attr("TYPE_AUTO") = 255;
    
    // ==================== Enums ====================
    
    py::enum_<MPlc::DeviceType>(m, "DeviceType")
        .value("X", MPlc::DeviceType::X)
        .value("Y", MPlc::DeviceType::Y)
        .value("M", MPlc::DeviceType::M)
        .value("S", MPlc::DeviceType::S)
        .value("T", MPlc::DeviceType::T)
        .value("C", MPlc::DeviceType::C)
        .export_values();
    
    py::enum_<MPlc::ExtendedDeviceType>(m, "ExtendedDeviceType")
        // Bit devices
        .value("X", MPlc::ExtendedDeviceType::X)
        .value("Y", MPlc::ExtendedDeviceType::Y)
        .value("M", MPlc::ExtendedDeviceType::M)
        .value("S", MPlc::ExtendedDeviceType::S)
        .value("T", MPlc::ExtendedDeviceType::T)
        .value("C", MPlc::ExtendedDeviceType::C)
        // 16-bit registers
        .value("D", MPlc::ExtendedDeviceType::D)
        .value("R", MPlc::ExtendedDeviceType::R)
        .value("F", MPlc::ExtendedDeviceType::F)
        // 16-bit Word devices
        .value("WX", MPlc::ExtendedDeviceType::WX)
        .value("WY", MPlc::ExtendedDeviceType::WY)
        .value("WM", MPlc::ExtendedDeviceType::WM)
        .value("WS", MPlc::ExtendedDeviceType::WS)   // ADDED
        .value("WT", MPlc::ExtendedDeviceType::WT)   // ADDED
        .value("WC", MPlc::ExtendedDeviceType::WC)   // ADDED
        // 32-bit registers
        .value("DD", MPlc::ExtendedDeviceType::DD)
        .value("DR", MPlc::ExtendedDeviceType::DR)
        .value("DF", MPlc::ExtendedDeviceType::DF)
        // Extended 32-bit devices
        .value("DWX", MPlc::ExtendedDeviceType::DWX) // ADDED
        .value("DWY", MPlc::ExtendedDeviceType::DWY) // ADDED
        .value("DWM", MPlc::ExtendedDeviceType::DWM) // ADDED
        .value("DWS", MPlc::ExtendedDeviceType::DWS) // ADDED
        .value("DWT", MPlc::ExtendedDeviceType::DWT) // ADDED
        .value("DWC", MPlc::ExtendedDeviceType::DWC) // ADDED
        .value("DRT", MPlc::ExtendedDeviceType::DRT) // ADDED
        .value("DRC", MPlc::ExtendedDeviceType::DRC) // ADDED
        .export_values();
    
    py::enum_<MPlc::DataType>(m, "DataType")
        .value("BIT", MPlc::DataType::BIT)
        .value("BYTE", MPlc::DataType::BYTE)
        .value("WORD", MPlc::DataType::WORD)
        .value("INT", MPlc::DataType::INT)
        .value("DWORD", MPlc::DataType::DWORD)
        .value("DINT", MPlc::DataType::DINT)
        .value("FLOAT", MPlc::DataType::FLOAT)
        .export_values();
    
    py::enum_<MPlc::DiscreteAction>(m, "DiscreteAction")
        .value("DISABLE", MPlc::DiscreteAction::Disable)
        .value("ENABLE", MPlc::DiscreteAction::Enable)
        .value("SET", MPlc::DiscreteAction::Set)
        .value("RESET", MPlc::DiscreteAction::Reset)
        .export_values();
    
    // ==================== Connection Parameters ====================
    
    py::class_<MPlc::ConnectionParams>(m, "ConnectionParams")
        .def(py::init<>())
        .def_readwrite("ip_address", &MPlc::ConnectionParams::ipAddress)
        .def_readwrite("port", &MPlc::ConnectionParams::port)
        .def_readwrite("timeout_ms", &MPlc::ConnectionParams::timeoutMs)
        .def_readwrite("retry_count", &MPlc::ConnectionParams::retryCount)
        .def_readwrite("station_id", &MPlc::ConnectionParams::stationId);

    // ==================== Serial Parameters ====================
    py::class_<MPlc::SerialParams>(m, "SerialParams")
        .def(py::init<>())
        .def_readwrite("port_name", &MPlc::SerialParams::portName)
        .def_readwrite("baud_rate", &MPlc::SerialParams::baudRate)
        .def_readwrite("data_bits", &MPlc::SerialParams::dataBits)
        .def_readwrite("stop_bits", &MPlc::SerialParams::stopBits)
        .def_readwrite("parity", &MPlc::SerialParams::parity);

    // ==================== Extended Connection Parameters ====================
    py::enum_<MPlc::ConnectionType>(m, "ConnectionType")
        .value("ETHERNET", MPlc::ConnectionType::ETHERNET)
        .value("SERIAL", MPlc::ConnectionType::SERIAL)
        .value("USB", MPlc::ConnectionType::USB)
        .export_values();

    py::class_<MPlc::ExtendedConnectionParams>(m, "ExtendedConnectionParams")
        .def(py::init<>())
        .def_readwrite("type", &MPlc::ExtendedConnectionParams::type)
        .def_readwrite("timeout_ms", &MPlc::ExtendedConnectionParams::timeoutMs)
        .def_readwrite("retry_count", &MPlc::ExtendedConnectionParams::retryCount)
        .def_readwrite("station_id", &MPlc::ExtendedConnectionParams::stationId)
        .def_readwrite("ip_address", &MPlc::ExtendedConnectionParams::ipAddress)
        .def_readwrite("port", &MPlc::ExtendedConnectionParams::port)
        .def_readwrite("serial", &MPlc::ExtendedConnectionParams::serial);

    // ==================== System Status ====================
    
    py::class_<MPlc::SystemStatus>(m, "SystemStatus")
        .def_readonly("is_running", &MPlc::SystemStatus::isRunning)
        .def_readonly("battery_low", &MPlc::SystemStatus::batteryLow)
        .def_readonly("checksum_error", &MPlc::SystemStatus::checksumError)
        .def_readonly("memory_card_present", &MPlc::SystemStatus::memoryCardPresent)
        .def_readonly("watchdog_timeout", &MPlc::SystemStatus::watchdogTimeout)
        .def_readonly("id_set", &MPlc::SystemStatus::idSet)
        .def_readonly("emergency_stop", &MPlc::SystemStatus::emergencyStop)
        .def("__str__", &MPlc::SystemStatus::toString);
    
    // ==================== Exception ====================
    
    py::register_exception<MPlc::PlcException>(m, "PlcException");
    
    // ==================== Main Client Class ====================
    
    py::class_<MPlc::Client>(m, "Client")
        .def(py::init<>())
        
        // Connection
        .def("connect", &MPlc::Client::connect, py::arg("params"))
        .def("disconnect", &MPlc::Client::disconnect)
        .def("is_connected", &MPlc::Client::isConnected)
        .def("connect_ex", &MPlc::Client::connectEx, py::arg("params"))
        
        // Register Operations (basic 16-bit D register)
        .def("read_register", &MPlc::Client::readRegister, py::arg("address"))
        .def("write_register", &MPlc::Client::writeRegister, py::arg("address"), py::arg("value"))
        .def("read_registers", &MPlc::Client::readRegisters, py::arg("start_address"), py::arg("count"))
        .def("write_registers", &MPlc::Client::writeRegisters, py::arg("start_address"), py::arg("values"))
        
        // Discrete Operations
        .def("read_discrete", &MPlc::Client::readDiscrete, py::arg("device_type"), py::arg("address"))
        .def("write_discrete", &MPlc::Client::writeDiscrete, py::arg("device_type"), py::arg("address"), py::arg("value"))
        
        // PLC Control
        .def("get_system_status", &MPlc::Client::getSystemStatus)
        .def("set_run_stop", &MPlc::Client::setRunStop, py::arg("run"))
        .def("control_discrete", &MPlc::Client::controlDiscrete, 
             py::arg("device_type"), py::arg("address"), py::arg("action"))
        .def("read_enable_status", &MPlc::Client::readEnableStatus,
             py::arg("device_type"), py::arg("start_address"), py::arg("count"))
        
        // Diagnostics
        .def("loopback_test", &MPlc::Client::loopbackTest, py::arg("data"))
        .def("get_last_error", &MPlc::Client::getLastError)
        
        // Configuration
        .def("set_timeout", &MPlc::Client::setTimeout, py::arg("timeout_ms"))
        .def("set_retry_count", &MPlc::Client::setRetryCount, py::arg("retry_count"))
        
        // String address operations (auto-detect type)
        .def("read", &MPlc::Client::read, py::arg("address"))
        .def("write", &MPlc::Client::write, py::arg("address"), py::arg("value"))
        .def("read_multiple", &MPlc::Client::readMultiple, py::arg("addresses"))
        .def("write_multiple", &MPlc::Client::writeMultiple, py::arg("addresses"), py::arg("values"))
        
        // ==================== Typed Read/Write by ExtendedDeviceType ====================
        
        // 16-bit operations
        .def("read_uint16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readUInt16(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_int16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readInt16(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("write_uint16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, uint16_t value) {
            client.writeUInt16(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_int16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, int16_t value) {
            client.writeInt16(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        
        // 32-bit operations
        .def("read_uint32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readUInt32(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_int32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readInt32(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_float", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readFloat(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("write_uint32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, uint32_t value) {
            client.writeUInt32(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_int32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, int32_t value) {
            client.writeInt32(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_float", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, float value) {
            client.writeFloat(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        
        // Bit operations
        .def("read_bit", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readBit(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("write_bit", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, bool value) {
            client.writeBit(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        
        // Typed string address (auto-detect type from string)
        .def("read_typed", &MPlc::Client::readTyped, py::arg("address"))
        .def("write_typed", &MPlc::Client::writeTyped, py::arg("address"), py::arg("value"))
        
        // Subscription with callbacks
        .def("subscribe_register", [](MPlc::Client& client, uint16_t address, py::function callback, int interval_ms) {
            return client.subscribeRegister(address, 
                [callback](const std::string& addr, uint32_t value) {
                    py::gil_scoped_acquire acquire;
                    callback(addr, value);
                }, interval_ms);
        }, py::arg("address"), py::arg("callback"), py::arg("interval_ms") = 1000)
        
        .def("subscribe_discrete", [](MPlc::Client& client, uint8_t device_type, uint16_t address, py::function callback, int interval_ms) {
            return client.subscribeDiscrete(device_type, address,
                [callback](const std::string& addr, uint32_t value) {
                    py::gil_scoped_acquire acquire;
                    callback(addr, value);
                }, interval_ms);
        }, py::arg("device_type"), py::arg("address"), py::arg("callback"), py::arg("interval_ms") = 1000)
        
        .def("unsubscribe", &MPlc::Client::unsubscribe, py::arg("handle"))
        .def("unsubscribe_all", &MPlc::Client::unsubscribeAll)
        
        // Callback setters
        .def("set_connection_callback", &MPlc::Client::setConnectionCallback, py::arg("callback"))
        .def("set_error_callback", &MPlc::Client::setErrorCallback, py::arg("callback"));
    
    // ==================== PlcValue class ====================
    py::enum_<MPlc::PlcValue::Type>(m, "PlcValueType")
        .value("BIT", MPlc::PlcValue::Type::BIT)
        .value("WORD", MPlc::PlcValue::Type::WORD)
        .value("INT", MPlc::PlcValue::Type::INT)
        .value("DWORD", MPlc::PlcValue::Type::DWORD)
        .value("DINT", MPlc::PlcValue::Type::DINT)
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
        .def("is_bit", &MPlc::PlcValue::isBit)
        .def("is_word", &MPlc::PlcValue::isWord)
        .def("is_int", &MPlc::PlcValue::isInt)
        .def("is_dword", &MPlc::PlcValue::isDWord)
        .def("is_dint", &MPlc::PlcValue::isDInt)
        .def("is_float", &MPlc::PlcValue::isFloat)
        .def("as_bit", &MPlc::PlcValue::asBit)
        .def("as_word", &MPlc::PlcValue::asWord)
        .def("as_int", &MPlc::PlcValue::asInt)
        .def("as_dword", &MPlc::PlcValue::asDWord)
        .def("as_dint", &MPlc::PlcValue::asDInt)
        .def("as_float", &MPlc::PlcValue::asFloat)
        .def("__bool__", &MPlc::PlcValue::asBit)
        .def("__int__", &MPlc::PlcValue::asInt)
        .def("__float__", &MPlc::PlcValue::asFloat)
        .def("__repr__", [](const MPlc::PlcValue& v) {
            if (v.isBit()) return py::str("PlcValue(bit={})").format(v.asBit());
            if (v.isWord()) return py::str("PlcValue(word={})").format(v.asWord());
            if (v.isInt()) return py::str("PlcValue(int={})").format(v.asInt());
            if (v.isDWord()) return py::str("PlcValue(dword={})").format(v.asDWord());
            if (v.isDInt()) return py::str("PlcValue(dint={})").format(v.asDInt());
            if (v.isFloat()) return py::str("PlcValue(float={})").format(v.asFloat());
            return py::str("PlcValue()");
        });
}