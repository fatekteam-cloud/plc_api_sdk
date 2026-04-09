#include <iostream>
#include <thread>
#include <chrono>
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
        
        // Connect
        MPlc::ConnectionParams params;
        params.ipAddress = "192.168.1.100";
        params.port = 500;
        params.timeoutMs = 3000;
        
        std::cout << "Connecting..." << std::endl;
        client.connect(params);
        
        // Subscribe to D100 with lambda callback
        auto handle1 = client.subscribeRegister(100, [](const std::string& addr, uint32_t value) {
            std::cout << "[Callback] " << addr << " changed to: " << value << std::endl;
        }, 500);  // Check every 500ms
        
        std::cout << "Subscribed to D100 (checking every 500ms)" << std::endl;
        
        // Subscribe to M0 with lambda callback
        auto handle2 = client.subscribeDiscrete(0x4D, 0, [](const std::string& addr, uint32_t value) {
            std::cout << "[Callback] " << addr << " changed to: " << (value ? "ON" : "OFF") << std::endl;
        }, 250);  // Check every 250ms
        
        std::cout << "Subscribed to M0 (checking every 250ms)" << std::endl;
        
        // Let subscriptions run for 10 seconds
        std::cout << std::endl << "Monitoring for 10 seconds..." << std::endl;
        for (int i = 0; i < 10; i++) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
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