#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/functional.h>
#include "MPlcClient.hpp"

namespace py = pybind11;

PYBIND11_MODULE(mplc, m) {
    m.doc() = "M-PLC Communication SDK - Python Bindings";
    m.attr("__version__") = "1.0.0";
    
    // Device type constants (as integers)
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
    
    // Discrete actions
    m.attr("ACTION_DISABLE") = 0x01;
    m.attr("ACTION_ENABLE") = 0x02;
    m.attr("ACTION_SET") = 0x03;
    m.attr("ACTION_RESET") = 0x04;
    
    // Exception
    py::register_exception<MPlc::PlcException>(m, "PlcException");
    
    // Connection Parameters
    py::class_<MPlc::ConnectionParams>(m, "ConnectionParams")
        .def(py::init<>())
        .def_readwrite("ip_address", &MPlc::ConnectionParams::ipAddress)
        .def_readwrite("port", &MPlc::ConnectionParams::port)
        .def_readwrite("timeout_ms", &MPlc::ConnectionParams::timeoutMs)
        .def_readwrite("retry_count", &MPlc::ConnectionParams::retryCount)
        .def_readwrite("station_id", &MPlc::ConnectionParams::stationId);
    
    // System Status
    py::class_<MPlc::SystemStatus>(m, "SystemStatus")
        .def_readonly("is_running", &MPlc::SystemStatus::isRunning)
        .def_readonly("battery_low", &MPlc::SystemStatus::batteryLow)
        .def_readonly("checksum_error", &MPlc::SystemStatus::checksumError)
        .def_readonly("memory_card_present", &MPlc::SystemStatus::memoryCardPresent)
        .def_readonly("watchdog_timeout", &MPlc::SystemStatus::watchdogTimeout)
        .def_readonly("id_set", &MPlc::SystemStatus::idSet)
        .def_readonly("emergency_stop", &MPlc::SystemStatus::emergencyStop)
        .def("__str__", &MPlc::SystemStatus::toString);
    
    // Main Client Class
    py::class_<MPlc::Client>(m, "Client")
        .def(py::init<>())
        
        // Connection
        .def("connect", &MPlc::Client::connect, py::arg("params"))
        .def("disconnect", &MPlc::Client::disconnect)
        .def("is_connected", &MPlc::Client::isConnected)
        
        // Register Operations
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
}