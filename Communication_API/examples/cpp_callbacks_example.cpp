#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include "MPlcClient.hpp"

int main() {
    std::cout << "=== M-PLC Callbacks Example ===" << std::endl;
    std::cout << "Demonstrating lambda callbacks and subscriptions" << std::endl;
    std::cout << std::endl;
    
    try {
        MPlc::Client client;
        
        // Set connection callback
        client.setConnectionCallback([](bool connected, const std::string& msg) {
            std::cout << "[Connection] " << msg << std::endl;
        });
        
        // Set error callback
        client.setErrorCallback([](int errorCode, const std::string& msg) {
            std::cout << "[Error] Code " << errorCode << ": " << msg << std::endl;
        });
        
        // Connection selection
        std::cout << "Connection Options:" << std::endl;
        std::cout << "  1. Ethernet" << std::endl;
        std::cout << "  2. Serial" << std::endl;
        std::cout << "  3. USB" << std::endl;
        std::cout << "Choose (1-3): ";
        
        int choice;
        std::cin >> choice;
        std::cin.ignore();
        
        if (choice == 1) {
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
            MPlc::ExtendedConnectionParams params;
            params.type = (choice == 2) ? MPlc::ConnectionType::SERIAL : MPlc::ConnectionType::USB;
            params.timeoutMs = 3000;
            params.retryCount = 3;
            params.stationId = 1;
            
            std::cout << "Enter COM port (e.g., COM3): ";
            std::cin >> params.serial.portName;
            
            std::cout << "Enter baud rate [9600]: ";
            std::string baudInput;
            std::getline(std::cin, baudInput);
            if (baudInput.empty()) {
                params.serial.baudRate = 9600;
            } else {
                params.serial.baudRate = std::stoi(baudInput);
            }
            
            params.serial.dataBits = 8;
            params.serial.stopBits = 1;
            params.serial.parity = 'N';
            
            const char* connType = (choice == 2) ? "Serial" : "USB";
            std::cout << "Connecting via " << connType << " to " << params.serial.portName 
                      << " at " << params.serial.baudRate << " baud..." << std::endl;
            client.connectEx(params);
        }
        else {
            std::cout << "Invalid choice!" << std::endl;
            return 1;
        }
        
        // Subscribe to D100 with lambda callback
        auto handle1 = client.subscribeRegister(100, [](const std::string& addr, uint32_t value) {
            std::cout << "[Callback] " << addr << " changed to: " << value << std::endl;
        }, 500);
        
        std::cout << "Subscribed to D100 (checking every 500ms)" << std::endl;
        
        // Subscribe to M0 with lambda callback
        auto handle2 = client.subscribeDiscrete(0x4D, 0, [](const std::string& addr, uint32_t value) {
            std::cout << "[Callback] " << addr << " changed to: " << (value ? "ON" : "OFF") << std::endl;
        }, 250);
        
        std::cout << "Subscribed to M0 (checking every 250ms)" << std::endl;
        
        // Subscribe to DD100 (32-bit) using typed read
        // Note: subscribeRegister only supports 16-bit, so we use manual polling for 32-bit
        std::cout << "Monitoring DD100 (32-bit) using typed read..." << std::endl;
        
        uint32_t lastDD100 = 0;
        bool firstRead = true;
        
        // Let subscriptions run for 10 seconds with additional 32-bit monitoring
        std::cout << std::endl << "Monitoring for 10 seconds..." << std::endl;
        for (int i = 0; i < 10; i++) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            
            // Read DD100 as 32-bit value
            try {
                uint32_t currentDD100 = client.readUInt32(MPlc::ExtendedDeviceType::DD, 100);
                if (!firstRead && currentDD100 != lastDD100) {
                    std::cout << "[Callback] DD100 changed to: " << currentDD100 << " (0x" 
                              << std::hex << currentDD100 << std::dec << ")" << std::endl;
                }
                lastDD100 = currentDD100;
                firstRead = false;
            } catch (const MPlc::PlcException& e) {
                // Silently ignore read errors during monitoring
            }
            
            std::cout << "." << std::flush;
        }
        std::cout << std::endl;
        
        // Unsubscribe
        client.unsubscribe(handle1);
        client.unsubscribe(handle2);
        std::cout << "Unsubscribed from all" << std::endl;
        
        client.disconnect();
        
    } catch (const MPlc::PlcException& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << std::endl << "Done!" << std::endl;
    return 0;
}