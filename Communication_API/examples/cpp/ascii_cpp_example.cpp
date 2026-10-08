#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <string>

#include "MPlcClient.hpp"

static void usage(const char* prog) {
    std::cout << "Usage:\n";
    std::cout << "  " << prog << " eth <ip> <port> <station>\n";
    std::cout << "  " << prog << " serial <COMx> <baud> <databits> <stopbits> <parity> <station>\n";
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(argv[0]); return 1; }

    using namespace MPlc;

    bool        useSerial = false;
    std::string ip        = "192.168.1.100";
    int         port      = 500;
    std::string comPort   = "COM1";
    int         baud      = 9600;
    int         dataBits  = 7;
    int         stopBits  = 1;
    char        parity    = 'E';
    int         station   = 1;

    if (std::strcmp(argv[1], "eth") == 0) {
        useSerial = false;
        if (argc > 2) ip      = argv[2];
        if (argc > 3) port    = std::atoi(argv[3]);
        if (argc > 4) station = std::atoi(argv[4]);
    } else if (std::strcmp(argv[1], "serial") == 0) {
        useSerial = true;
        if (argc > 2) comPort  = argv[2];
        if (argc > 3) baud     = std::atoi(argv[3]);
        if (argc > 4) dataBits = std::atoi(argv[4]);
        if (argc > 5) stopBits = std::atoi(argv[5]);
        if (argc > 6 && argv[6][0]) parity = argv[6][0];
        if (argc > 7) station  = std::atoi(argv[7]);
    } else { usage(argv[0]); return 1; }

    std::cout << "==========================================================\n";
    std::cout << "  FATEK ASCII Protocol - C++ Wrapper Example\n";
    std::cout << "==========================================================\n";
    if (useSerial) {
        std::cout << "  Transport: Serial\n";
        std::cout << "  Port:      " << comPort
                  << " (" << baud << " " << dataBits << parity << stopBits << ")\n";
    } else {
        std::cout << "  Transport: Ethernet\n";
        std::cout << "  Target:    " << ip << ":" << port << "\n";
    }
    std::cout << "  Station:   " << station << "\n";
    std::cout << "----------------------------------------------------------\n";

    try {
        Client client;

        #if defined(FATEK_HAS_BOTH_PROTOCOLS)
        client.setProtocol(ProtocolType::ASCII);
        #endif
        std::cout << "  Protocol: " << client.protocolName() << "\n";

        ExtendedConnectionParams params;
        params.timeoutMs  = 2000;
        params.retryCount = 3;
        params.stationId  = static_cast<uint8_t>(station);
        
        #if defined(FATEK_HAS_BOTH_PROTOCOLS)
        params.protocol   = ProtocolType::ASCII;
        #endif

        if (useSerial) {
            params.type = ConnectionType::SERIAL;
            params.serial.portName = comPort;
            params.serial.baudRate = baud;
            params.serial.dataBits = dataBits;
            params.serial.stopBits = stopBits;
            params.serial.parity   = parity;
        } else {
            params.type      = ConnectionType::ETHERNET;
            params.ipAddress = ip;
            params.port      = port;
        }

        client.connectEx(params);
        std::cout << "  Connected.\n";
        std::cout << "----------------------------------------------------------\n";

        // Read D0 (16-bit)
        uint16_t d0 = client.readUInt16(ExtendedDeviceType::D, 0);
        std::cout << "  D0 (16-bit)   = " << d0
                  << " (0x" << std::hex << std::uppercase << d0 << std::dec << ")\n";

        // Read DD0 (32-bit)
        uint32_t dd0 = client.readUInt32(ExtendedDeviceType::DD, 0);
        std::cout << "  DD0 (32-bit)  = " << dd0
                  << " (0x" << std::hex << std::uppercase << dd0 << std::dec << ")\n";

        // Read Y0 (discrete)
        bool y0 = client.readBit(ExtendedDeviceType::Y, 0);
        std::cout << "  Y0 (discrete) = " << (y0 ? "1 (ON)" : "0 (OFF)") << "\n";

        // Write D10, read back
        const uint16_t writeValue = 0xABCD;
        client.writeUInt16(ExtendedDeviceType::D, 10, writeValue);
        uint16_t readback = client.readUInt16(ExtendedDeviceType::D, 10);
        std::cout << "  D10 write/read-back: wrote 0x"
                  << std::hex << std::uppercase << writeValue
                  << ", read 0x" << readback << std::dec
                  << (readback == writeValue ? "  [OK]" : "  [MISMATCH]") << "\n";

        // String-address read
        uint32_t viaString = client.read("D20");
        std::cout << "  D20 (via string) = " << viaString << "\n";

        client.disconnect();
        std::cout << "==========================================================\n";
        return 0;
    }
    catch (const PlcException& ex) {
        std::cerr << "  ERROR: " << ex.what()
                  << " (code " << ex.errorCode() << ")\n";
        return 1;
    }
}