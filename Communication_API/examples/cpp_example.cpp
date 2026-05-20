#include <iostream>
#include <vector>
#include "MPlcClient.hpp"

int main() {
    std::cout << "=== M-PLC C++ Wrapper Example ===" << std::endl;
    std::cout << std::endl;
    
    try {
        MPlc::Client client;
        
        // ========== Connection Options ==========
        std::cout << "Connection Options:" << std::endl;
        std::cout << "  1. Ethernet" << std::endl;
        std::cout << "  2. Serial" << std::endl;
        std::cout << "  3. USB" << std::endl;
        std::cout << "Choose (1-3): ";
        
        int choice;
        std::cin >> choice;
        
        if (choice == 1) {
            // Ethernet Connection
            MPlc::ConnectionParams params;
            params.ipAddress = "192.168.2.4";
            params.port = 501;
            params.timeoutMs = 3000;
            params.retryCount = 3;
            params.stationId = 1;
            
            std::cout << "Connecting via Ethernet to " << params.ipAddress << "..." << std::endl;
            client.connect(params);
        } 
        else if (choice == 2 || choice == 3) {
            // Serial or USB Connection
            MPlc::ExtendedConnectionParams params;
            params.type = (choice == 2) ? MPlc::ConnectionType::SERIAL : MPlc::ConnectionType::USB;
            params.timeoutMs = 3000;
            params.retryCount = 3;
            params.stationId = 1;
            
            std::cout << "Enter COM port (e.g., COM3): ";
            std::cin >> params.serial.portName;
            
            std::cout << "Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ";
            int baud;
            std::cin >> baud;
            params.serial.baudRate = (baud == 0) ? 9600 : baud;
            
            params.serial.dataBits = 8;
            params.serial.stopBits = 1;
            params.serial.parity = 'N';
            
            std::cout << "Connecting via " << (choice == 2 ? "Serial" : "USB") 
                      << " to " << params.serial.portName << "..." << std::endl;
            client.connectEx(params);
        }
        
        std::cout << "✅ Connected!" << std::endl;
        
        // ========== Basic Register Operations (16-bit) ==========
        std::cout << "\n--- Basic Register Operations (16-bit) ---" << std::endl;
        
        // Read D100
        uint16_t value = client.readRegister(100);
        std::cout << "D100 = " << value << std::endl;
        
        // Write D200
        client.writeRegister(200, 12345);
        std::cout << "D200 = 12345 written" << std::endl;
        
        // Batch read D100-D104
        auto values = client.readRegisters(100, 5);
        std::cout << "D100-D104: ";
        for (auto v : values) std::cout << v << " ";
        std::cout << std::endl;
        
        // ========== Word Device Operations (16-bit Word) ==========
        std::cout << "\n--- Word Device Operations (WS/WT/WC) ---" << std::endl;
        
        // Read WS100 (Word Step)
        uint16_t wsValue = client.readWordDevice(MPlc::ExtendedDeviceType::WS, 100);
        std::cout << "WS100 = " << wsValue << std::endl;
        
        // Write WS200
        client.writeWordDevice(MPlc::ExtendedDeviceType::WS, 200, 5678);
        std::cout << "WS200 = 5678 written" << std::endl;
        
        // Read WT50 (Word Timer)
        uint16_t wtValue = client.readWordDevice(MPlc::ExtendedDeviceType::WT, 50);
        std::cout << "WT50 = " << wtValue << std::endl;
        
        // ========== Typed Operations (UperLogic Compatible) ==========
        std::cout << "\n--- Typed Operations (32-bit) ---" << std::endl;
        
        // Read 32-bit unsigned integer from DD100
        uint32_t dwordVal = client.readUInt32(MPlc::ExtendedDeviceType::DD, 100);
        std::cout << "DD100 = " << dwordVal << " (0x" << std::hex << dwordVal << std::dec << ")" << std::endl;
        
        // Read float from DD200
        float floatVal = client.readFloat(MPlc::ExtendedDeviceType::DD, 200);
        std::cout << "DD200 = " << floatVal << std::endl;
        
        // Read bit from M0
        bool bitVal = client.readBit(MPlc::ExtendedDeviceType::M, 0);
        std::cout << "M0 = " << (bitVal ? "ON" : "OFF") << std::endl;
        
        // Write float to DD300
        client.writeFloat(MPlc::ExtendedDeviceType::DD, 300, 123.456f);
        std::cout << "DD300 = 123.456 written" << std::endl;
        
        // Write 32-bit unsigned to DD400
        client.writeUInt32(MPlc::ExtendedDeviceType::DD, 400, 0x12345678);
        std::cout << "DD400 = 0x12345678 written" << std::endl;
        
        // ========== Extended 32-bit Device Operations ==========
        std::cout << "\n--- Extended 32-bit Device Operations (DWX/DWY/DWM/DWS/DWT/DWC/DRT/DRC) ---" << std::endl;
        
        // Read DWX100 (Double Word Input)
        uint32_t dwxValue = client.readUInt32(MPlc::ExtendedDeviceType::DWX, 100);
        std::cout << "DWX100 = " << dwxValue << std::endl;
        
        // Write DWM200 (Double Word Internal)
        client.writeUInt32(MPlc::ExtendedDeviceType::DWM, 200, 0xABCD1234);
        std::cout << "DWM200 = 0xABCD1234 written" << std::endl;
        
        // Read DRT100 (Double Retentive Timer)
        uint32_t drtValue = client.readUInt32(MPlc::ExtendedDeviceType::DRT, 100);
        std::cout << "DRT100 = " << drtValue << std::endl;
        
        // Write float to DWS300
        client.writeFloat(MPlc::ExtendedDeviceType::DWS, 300, 789.012f);
        std::cout << "DWS300 = 789.012 written" << std::endl;
        
        // ========== String Address Typed Operations ==========
        std::cout << "\n--- String Address Typed Operations ---" << std::endl;
        
        auto plcVal = client.readTyped("D500");
        if (plcVal.isWord()) {
            std::cout << "D500 = " << plcVal.asWord() << std::endl;
        }
        
        client.writeTyped("DD600", MPlc::PlcValue(987.654f));
        std::cout << "DD600 = 987.654 written" << std::endl;
        
        client.writeTyped("WS300", MPlc::PlcValue(static_cast<uint16_t>(4321)));
        std::cout << "WS300 = 4321 written" << std::endl;
        
        client.writeTyped("DWX400", MPlc::PlcValue(0xDEADBEEF));
        std::cout << "DWX400 = 0xDEADBEEF written" << std::endl;
        
        // ========== Batch Operations ==========
        std::cout << "\n--- Batch Operations ---" << std::endl;
        
        std::vector<std::string> addrs = {"D100", "D200", "WS100", "DD300"};
        auto multiValues = client.readMultiple(addrs);
        for (size_t i = 0; i < addrs.size(); i++) {
            std::cout << addrs[i] << " = " << multiValues[i] << std::endl;
        }
        
        // ========== PLC Status ==========
        auto status = client.getSystemStatus();
        std::cout << std::endl << status.toString() << std::endl;
        
        client.disconnect();
        std::cout << "\nDisconnected" << std::endl;
        
    } catch (const MPlc::PlcException& e) {
        std::cerr << "❌ Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "\n✅ Done!" << std::endl;
    return 0;
}