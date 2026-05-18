#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/functional.h>
#include <pybind11/stl_bind.h>
#include "MPlcClient.hpp"

namespace py = pybind11;

PYBIND11_MODULE(mplc, m) {
    m.doc() = "M-PLC Communication SDK - Python Bindings";
    m.attr("__version__") = "1.0.0";
    
    // ==================== Constants ====================
    
    // Device type constants
    m.attr("DEVICE_X") = 0x58;
    m.attr("DEVICE_Y") = 0x59;
    m.attr("DEVICE_M") = 0x4D;
    m.attr("DEVICE_S") = 0x53;
    m.attr("DEVICE_T") = 0x54;
    m.attr("DEVICE_C") = 0x43;
    
    // Register type constants
    m.attr("REGISTER_D") = 0x44;
    m.attr("REGISTER_R") = 0x52;
    m.attr("REGISTER_F") = 0x46;
    
    // Extended device types (32-bit)
    m.attr("DEVICE_DD") = 0x4444;
    m.attr("DEVICE_DR") = 0x4452;
    m.attr("DEVICE_DF") = 0x4446;
    m.attr("DEVICE_WX") = 0x5758;
    m.attr("DEVICE_WY") = 0x5759;
    m.attr("DEVICE_WM") = 0x574D;
    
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
        .value("X", MPlc::ExtendedDeviceType::X)
        .value("Y", MPlc::ExtendedDeviceType::Y)
        .value("M", MPlc::ExtendedDeviceType::M)
        .value("S", MPlc::ExtendedDeviceType::S)
        .value("T", MPlc::ExtendedDeviceType::T)
        .value("C", MPlc::ExtendedDeviceType::C)
        .value("D", MPlc::ExtendedDeviceType::D)
        .value("R", MPlc::ExtendedDeviceType::R)
        .value("F", MPlc::ExtendedDeviceType::F)
        .value("WX", MPlc::ExtendedDeviceType::WX)
        .value("WY", MPlc::ExtendedDeviceType::WY)
        .value("WM", MPlc::ExtendedDeviceType::WM)
        .value("DD", MPlc::ExtendedDeviceType::DD)
        .value("DR", MPlc::ExtendedDeviceType::DR)
        .value("DF", MPlc::ExtendedDeviceType::DF)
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
    
    // ==================== Exception ====================
    py::register_exception<MPlc::PlcException>(m, "PlcException");
    
    // ==================== Connection Parameters ====================
    py::class_<MPlc::ConnectionParams>(m, "ConnectionParams")
        .def(py::init<>())
        .def_readwrite("ip_address", &MPlc::ConnectionParams::ipAddress)
        .def_readwrite("port", &MPlc::ConnectionParams::port)
        .def_readwrite("timeout_ms", &MPlc::ConnectionParams::timeoutMs)
        .def_readwrite("retry_count", &MPlc::ConnectionParams::retryCount)
        .def_readwrite("station_id", &MPlc::ConnectionParams::stationId);
    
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
    
    // ==================== Main Client Class ====================
    py::class_<MPlc::Client>(m, "Client")
        .def(py::init<>())
        
        // Connection
        .def("connect", &MPlc::Client::connect, py::arg("params"))
        .def("disconnect", &MPlc::Client::disconnect)
        .def("is_connected", &MPlc::Client::isConnected)
        
        // Register Operations (basic)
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
        
        // String address operations
        .def("read_string", &MPlc::Client::read, py::arg("address"))
        .def("write_string", &MPlc::Client::write, py::arg("address"), py::arg("value"))
        
        // Typed Read/Write (by device type and address) - Using uint16_t address type
        .def("read_uint16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readUInt16(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_int16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readInt16(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_uint32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readUInt32(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_int32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readInt32(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_float", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readFloat(type, address);
        }, py::arg("type"), py::arg("address"))
        .def("read_bit", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
            return client.readBit(type, address);
        }, py::arg("type"), py::arg("address"))
        
        .def("write_uint16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, uint16_t value) {
            client.writeUInt16(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_int16", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, int16_t value) {
            client.writeInt16(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_uint32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, uint32_t value) {
            client.writeUInt32(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_int32", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, int32_t value) {
            client.writeInt32(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_float", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, float value) {
            client.writeFloat(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        .def("write_bit", [](MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, bool value) {
            client.writeBit(type, address, value);
        }, py::arg("type"), py::arg("address"), py::arg("value"))
        
        // Typed string address (auto-detect)
        .def("read_typed", &MPlc::Client::readTyped, py::arg("address"))
        .def("write_typed", &MPlc::Client::writeTyped, py::arg("address"), py::arg("value"))
        
        // Convenience methods
        .def("read", &MPlc::Client::read, py::arg("address"))
        .def("write", &MPlc::Client::write, py::arg("address"), py::arg("value"))
        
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
        .def("unsubscribe_all", &MPlc::Client::unsubscribeAll);
    
    // ==================== PlcValue class ====================
    py::class_<MPlc::PlcValue>(m, "PlcValue")
        .def(py::init<>())
        .def(py::init<bool>())
        .def(py::init<uint16_t>())
        .def(py::init<int16_t>())
        .def(py::init<uint32_t>())
        .def(py::init<int32_t>())
        .def(py::init<float>())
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
        .def("__float__", &MPlc::PlcValue::asFloat);
}