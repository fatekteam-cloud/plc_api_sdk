#include <iostream>
#include <vector>
#include "MPlcClient.hpp"

int main() {
    std::cout << "=== M-PLC C++ Wrapper Example ===" << std::endl;
    std::cout << std::endl;
    
    try {
        // Create client (RAII - automatically cleans up)
        MPlc::Client client;
        
        // Configure connection
        MPlc::ConnectionParams params;
        params.ipAddress = "192.168.1.100";
        params.port = 500;
        params.timeoutMs = 3000;
        params.retryCount = 3;
        params.stationId = 1;
        
        std::cout << "Connecting to " << params.ipAddress << "..." << std::endl;
        client.connect(params);
        std::cout << "Connected!" << std::endl;
        
        // Read register D100
        uint16_t value = client.readRegister(100);
        std::cout << "D100 = " << value << std::endl;
        
        // Write register D200
        client.writeRegister(200, 12345);
        std::cout << "D200 = 12345 written" << std::endl;
        
        // Read multiple registers
        auto values = client.readRegisters(100, 5);
        std::cout << "D100-D104: ";
        for (auto v : values) {
            std::cout << v << " ";
        }
        std::cout << std::endl;
        
        // Get PLC status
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