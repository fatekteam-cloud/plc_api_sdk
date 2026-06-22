#include <iostream>
#include <vector>
#include <iomanip>
#include "MPlcClient.hpp"

// ==================== HELPER FUNCTIONS/TEMPLATES ====================

// Helper: Read any 16-bit value (D, R, F, WX, WY, WM, WS, WT, WC, RT, RC)
template<typename T>
T read16(MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
    return static_cast<T>(client.readUInt16(type, address));
}

// Helper: Write any 16-bit value
template<typename T>
void write16(MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, T value) {
    client.writeUInt16(type, address, static_cast<uint16_t>(value));
}

// Helper: Read 32-bit unsigned integer (DD, DR, DF, DWX, DWY, DWM, etc.)
uint32_t readU32(MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
    return client.readUInt32(type, address);
}

// Helper: Write 32-bit unsigned integer
void writeU32(MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, uint32_t value) {
    client.writeUInt32(type, address, value);
}

// Helper: Read float from 32-bit register (DD, DR, DF, etc.)
float readFloat(MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address) {
    return client.readFloat(type, address);
}

// Helper: Write float to 32-bit register
void writeFloat(MPlc::Client& client, MPlc::ExtendedDeviceType type, uint16_t address, float value) {
    client.writeFloat(type, address, value);
}

// Helper: Read float from string address (e.g., "DR100")
float readFloatFromString(MPlc::Client& client, const std::string& address) {
    return client.readFloat(address);
}

// Helper: Write float to string address
void writeFloatToString(MPlc::Client& client, const std::string& address, float value) {
    client.writeFloat(address, value);
}

// Helper: Read 32-bit unsigned from string address
uint32_t readU32FromString(MPlc::Client& client, const std::string& address) {
    return client.readUInt32(address);
}

// Helper: Write 32-bit unsigned to string address
void writeU32ToString(MPlc::Client& client, const std::string& address, uint32_t value) {
    client.writeUInt32(address, value);
}

// Helper: Read 16-bit from string address
uint16_t read16FromString(MPlc::Client& client, const std::string& address) {
    return client.readUInt16(address);
}

// Helper: Write 16-bit to string address
void write16ToString(MPlc::Client& client, const std::string& address, uint16_t value) {
    client.writeUInt16(address, value);
}

// Helper: Print separator line
void printSeparator(const std::string& title) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "  " << title << std::endl;
    std::cout << "========================================" << std::endl;
}

// Helper: Print device value
void printValue(const std::string& name, uint16_t value) {
    std::cout << "  " << name << " = " << value << " (0x" << std::hex << value << std::dec << ")" << std::endl;
}

void printValue(const std::string& name, uint32_t value) {
    std::cout << "  " << name << " = " << value << " (0x" << std::hex << value << std::dec << ")" << std::endl;
}

void printValue(const std::string& name, float value) {
    std::cout << "  " << name << " = " << std::fixed << std::setprecision(6) << value << std::defaultfloat << std::endl;
}

void printValue(const std::string& name, bool value) {
    std::cout << "  " << name << " = " << (value ? "ON" : "OFF") << std::endl;
}

// ==================== MAIN ====================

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
        
        std::cout << "Connected!" << std::endl;
        
        // ==================== SECTION 1: 16-bit Register Operations ====================
        printSeparator("16-bit Register Operations");
        
        // ✅ Read D100 using string address (CLEAR and EXPLICIT)
        uint16_t d100 = client.readUInt16("D100");
        printValue("D100", d100);
        
        // ✅ Write to D200 using string address
        client.writeUInt16("D200", 12345);
        std::cout << "  D200 = 12345 written" << std::endl;
        
        // ✅ Batch read D100-D104 using string address (loop)
        std::cout << "  D100-D104: ";
        for (int i = 0; i < 5; i++) {
            std::string addr = "D" + std::to_string(100 + i);
            uint16_t val = client.readUInt16(addr);
            std::cout << val << " ";
        }
        std::cout << std::endl;
        
        // Alternatively, use batch read with explicit device type
        std::vector<uint16_t> batchValues;
        client.readRegistersEx(static_cast<uint32_t>(MPlc::ExtendedDeviceType::D), 100, 5, batchValues);
        std::cout << "  Batch Read (D100-D104): ";
        for (auto v : batchValues) std::cout << v << " ";
        std::cout << std::endl;
        
        // ==================== SECTION 2: 16-bit Word Device Operations ====================
        printSeparator("16-bit Word Device Operations");
        
        // Read WS100 (Word Step) - using helper template
        uint16_t ws100 = read16<uint16_t>(client, MPlc::ExtendedDeviceType::WS, 100);
        printValue("WS100", ws100);
        
        // Write to WS200 - using helper
        write16(client, MPlc::ExtendedDeviceType::WS, 200, 5678);
        std::cout << "  WS200 = 5678 written" << std::endl;
        
        // Read RT50 (Retentive Timer)
        uint16_t rt50 = read16<uint16_t>(client, MPlc::ExtendedDeviceType::RT, 50);
        printValue("RT50", rt50);
        
        // Write to RC100 (Retentive Counter)
        write16(client, MPlc::ExtendedDeviceType::RC, 100, 1234);
        std::cout << "  RC100 = 1234 written" << std::endl;
        
        // ==================== SECTION 3: 32-bit Register Operations (Unsigned) ====================
        printSeparator("32-bit Register Operations (Unsigned)");
        
        // Read DD100 as 32-bit unsigned integer
        uint32_t dd100 = readU32(client, MPlc::ExtendedDeviceType::DD, 100);
        printValue("DD100", dd100);
        
        // Write to DD300
        writeU32(client, MPlc::ExtendedDeviceType::DD, 300, 0x12345678);
        std::cout << "  DD300 = 0x12345678 written" << std::endl;
        
        // Read DR200 (Double Register)
        uint32_t dr200 = readU32(client, MPlc::ExtendedDeviceType::DR, 200);
        printValue("DR200", dr200);
        
        // ==================== SECTION 4: Float Operations (IMPORTANT - MOST COMMON USE CASE) ====================
        printSeparator("Float Operations (IEEE 754)");
        
        // EXAMPLE 1: Read float from DD100
        float floatFromDD = readFloat(client, MPlc::ExtendedDeviceType::DD, 100);
        printValue("DD100 as float", floatFromDD);
        
        // EXAMPLE 2: Write float to DD200
        writeFloat(client, MPlc::ExtendedDeviceType::DD, 200, 123.456f);
        std::cout << "  DD200 = 123.456 written as float" << std::endl;
        
        // Read back to verify
        float verifyFloat = readFloat(client, MPlc::ExtendedDeviceType::DD, 200);
        printValue("DD200 read back", verifyFloat);
        
        // EXAMPLE 3: Read float from DR300 (Double Register interpreted as float)
        float floatFromDR = readFloat(client, MPlc::ExtendedDeviceType::DR, 300);
        printValue("DR300 as float", floatFromDR);
        
        // EXAMPLE 4: Write float to DR400
        writeFloat(client, MPlc::ExtendedDeviceType::DR, 400, 789.012f);
        std::cout << "  DR400 = 789.012 written as float" << std::endl;
        
        // EXAMPLE 5: Read float from DF500 (Double File interpreted as float)
        float floatFromDF = readFloat(client, MPlc::ExtendedDeviceType::DF, 500);
        printValue("DF500 as float", floatFromDF);
        
        // EXAMPLE 6: Write negative float
        writeFloat(client, MPlc::ExtendedDeviceType::DD, 500, -987.654f);
        std::cout << "  DD500 = -987.654 written as float" << std::endl;
        
        // ==================== SECTION 5: String Address Operations ====================
        printSeparator("String Address Operations");
        
        // Read D100 using string address
        uint16_t d100_str = read16FromString(client, "D100");
        printValue("D100 (string)", d100_str);
        
        // Write to D250 using string address
        write16ToString(client, "D250", 9999);
        std::cout << "  D250 = 9999 written (string address)" << std::endl;
        
        // Read WS100 using string address
        uint16_t ws100_str = read16FromString(client, "WS100");
        printValue("WS100 (string)", ws100_str);
        
        // Read RT50 using string address
        uint16_t rt50_str = read16FromString(client, "RT50");
        printValue("RT50 (string)", rt50_str);
        
        // Read DD100 using string address
        uint32_t dd100_str = readU32FromString(client, "DD100");
        printValue("DD100 (string)", dd100_str);
        
        // ==================== SECTION 6: DR as Float (MOST COMMON USE CASE) ====================
        printSeparator("DR Register as Float (Common Use Case)");
        
        // Read DR100 as float
        float dr100_float = readFloatFromString(client, "DR100");
        printValue("DR100 as float", dr100_float);
        
        // Write float to DR200
        writeFloatToString(client, "DR200", 3.14159f);
        std::cout << "  DR200 = 3.14159 written as float (string address)" << std::endl;
        
        // Verify by reading back
        float dr200_verify = readFloatFromString(client, "DR200");
        printValue("DR200 read back", dr200_verify);
        
        // Write float to DF300
        writeFloatToString(client, "DF300", 2.71828f);
        std::cout << "  DF300 = 2.71828 written as float" << std::endl;
        
        // ==================== SECTION 7: Batch Operations ====================
        printSeparator("Batch Operations");
        
        std::vector<std::string> addresses = {"D100", "D200", "WS100", "DD100", "DR200", "RT50"};
        auto multiValues = client.readMultiple(addresses);
        std::cout << "  Batch read results:" << std::endl;
        for (size_t i = 0; i < addresses.size(); i++) {
            std::cout << "    " << addresses[i] << " = " << multiValues[i] << std::endl;
        }
        
        // ==================== SECTION 8: Read/Write with Type Conversion ====================
        printSeparator("Type Conversion Examples");
        
        // Write integer value to DD, then read as float
        writeU32(client, MPlc::ExtendedDeviceType::DD, 600, 0x40490FDB);  // 3.14159 in hex
        float pi = readFloat(client, MPlc::ExtendedDeviceType::DD, 600);
        printValue("DD600 as float (converted from hex)", pi);
        
        // Write float, then read as unsigned integer to see raw hex
        writeFloat(client, MPlc::ExtendedDeviceType::DR, 700, 123.456f);
        uint32_t rawValue = readU32(client, MPlc::ExtendedDeviceType::DR, 700);
        std::cout << "  DR700 raw hex: 0x" << std::hex << rawValue << std::dec << std::endl;
        
        // ==================== SECTION 9: Extended 32-bit Device Operations ====================
        printSeparator("Extended 32-bit Device Operations");
        
        // Read DWX100 (Double Word Input)
        uint32_t dwx100 = readU32(client, MPlc::ExtendedDeviceType::DWX, 100);
        printValue("DWX100", dwx100);
        
        // Write to DWM200 (Double Word Internal)
        writeU32(client, MPlc::ExtendedDeviceType::DWM, 200, 0xABCD1234);
        std::cout << "  DWM200 = 0xABCD1234 written" << std::endl;
        
        // Read DRT100 as float (Double Retentive Timer as float)
        float drtFloat = readFloat(client, MPlc::ExtendedDeviceType::DRT, 100);
        printValue("DRT100 as float", drtFloat);
        
        // ==================== SECTION 10: PLC Status ====================
        printSeparator("PLC System Status");
        
        auto status = client.getSystemStatus();
        std::cout << status.toString() << std::endl;
        
        client.disconnect();
        std::cout << "\nDisconnected" << std::endl;
        
    } catch (const MPlc::PlcException& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "\nDone!" << std::endl;
    return 0;
}