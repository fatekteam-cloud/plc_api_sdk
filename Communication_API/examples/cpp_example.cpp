#include <iostream>
#include <vector>
#include "MPlcClient.hpp"

int main() {
    std::cout << "=== M-PLC C++ Wrapper Example ===" << std::endl;
    std::cout << std::endl;
    
    try {
        MPlc::Client client;
        
        MPlc::ConnectionParams params;
        params.ipAddress = "192.168.2.4";
        params.port = 501;
        params.timeoutMs = 3000;
        
        std::cout << "Connecting to " << params.ipAddress << "..." << std::endl;
        client.connect(params);
        std::cout << "Connected!" << std::endl;
        
        // ========== Basic Register Operations ==========
        std::cout << "\n--- Basic Register Operations ---" << std::endl;
        uint16_t value = client.readRegister(100);
        std::cout << "D100 = " << value << std::endl;
        
        client.writeRegister(200, 12345);
        std::cout << "D200 = 12345 written" << std::endl;
        
        auto values = client.readRegisters(100, 5);
        std::cout << "D100-D104: ";
        for (auto v : values) std::cout << v << " ";
        std::cout << std::endl;
        
        // ========== Typed Operations (UperLogic Compatible) ==========
        std::cout << "\n--- Typed Operations ---" << std::endl;
        
        // Read 32-bit unsigned integer
        uint32_t dwordVal = client.readUInt32(MPlc::ExtendedDeviceType::DD, 100);
        std::cout << "DD100 = " << dwordVal << std::endl;
        
        // Read float
        float floatVal = client.readFloat(MPlc::ExtendedDeviceType::DD, 200);
        std::cout << "DD200 = " << floatVal << std::endl;
        
        // Read bit
        bool bitVal = client.readBit(MPlc::ExtendedDeviceType::M, 0);
        std::cout << "M0 = " << (bitVal ? "ON" : "OFF") << std::endl;
        
        // Write float
        client.writeFloat(MPlc::ExtendedDeviceType::DD, 300, 123.456f);
        std::cout << "DD300 = 123.456 written" << std::endl;
        
        // Write 32-bit unsigned
        client.writeUInt32(MPlc::ExtendedDeviceType::DD, 400, 0x12345678);
        std::cout << "DD400 = 0x12345678 written" << std::endl;
        
        // ========== String Address Typed Operations ==========
        std::cout << "\n--- String Address Typed Operations ---" << std::endl;
        
        auto plcVal = client.readTyped("D500");
        if (plcVal.isWord()) {
            std::cout << "D500 = " << plcVal.asWord() << std::endl;
        }
        
        client.writeTyped("DD600", MPlc::PlcValue(987.654f));
        std::cout << "DD600 = 987.654 written" << std::endl;
        
        // ========== PLC Status ==========
        auto status = client.getSystemStatus();
        std::cout << std::endl << status.toString() << std::endl;
        
        client.disconnect();
        
    } catch (const MPlc::PlcException& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << std::endl << "Done!" << std::endl;
    return 0;
}