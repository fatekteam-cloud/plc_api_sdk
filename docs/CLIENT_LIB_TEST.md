# Client Library Test Documentation

## Purpose

Validate the C client library functionality including connection management, register operations, discrete operations, batch operations, random mixed access, and PLC control commands.

## Test Components

| Test | Functions Tested | Commands |
|------|------------------|----------|
| test_crc | CRC calculation | - |
| test_protocol | Frame builder/parser | - |
| test_discrete | Discrete read/write | CMD 44H, 45H |
| test_random | Random mixed access | CMD 48H, 49H |
| test_control | PLC control | CMD 40H, 41H, 42H |
| test_enable_loopback | Enable status, loopback | CMD 43H, 4EH |

## Test 1: CRC Calculation (`test_crc`)

```c
    uint8_t testData[] = {0x00, 0x02, 0x01, 0x40};
    uint16_t crc = fatek_calculate_crc(testData, sizeof(testData));
    // Expected: 0xA184
```

## Test 2: Protocol Frame (test_protocol)
```c
    // Build query for system status
    uint8_t* frame;
    int len = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);
    // Expected: 51 10 00 02 01 40 84 A1 55 AA
```

## Test 3: Discrete Operations (test_discrete)
```c
    // Read 8 points from X0
    uint8_t payload[4] = {0x08, 0x58, 0x00, 0x00};
    fatek_build_query(0x01, CMD_READ_DISCRETE, payload, 4, &frame);

    // Write pattern to Y0-Y7
    uint8_t writePayload[12] = {0x08, 0x59, 0x00, 0x00,
                                1,0,1,0,1,0,1,0};
    fatek_build_query(0x01, CMD_WRITE_DISCRETE, writePayload, 12, &frame);
```

## Test 4: Random Mixed Access (test_random)
```c
    // Random read items: D100, M50, DD200, Y10
    RandomReadItem items[4] = {
        {0x44, 100, 0},   // D100
        {0x4D, 50, 1},    // M50
        {0x4444, 200, 0}, // DD200
        {0x59, 10, 1}     // Y10
    };
    plc_client_random_read(client, items, 4, results);
```
## Test 5: PLC Control (test_control)
```c
    // Get system status
    PlcSystemStatus status;
    plc_client_get_system_status(client, &status);

    // Control RUN/STOP
    plc_client_set_run_stop(client, 1);  // RUN
    plc_client_set_run_stop(client, 0);  // STOP

    // Control single discrete
    plc_client_control_discrete(client, 0x59, 10, DISCRETE_SET);
```
## Test 6: Enable Status & Loopback (test_enable_loopback)
```c
    // Read enable status
    uint8_t enabled[8];
    plc_client_read_enable_status(client, 0x59, 0, 8, enabled);

    // Loopback test
    uint8_t sendData[] = "Hello PLC!";
    uint8_t recvData[256];
    size_t recvLen;
    plc_client_loopback_test(client, sendData, sizeof(sendData), recvData, &recvLen);
```

## Build & Run
```bash
    cd build
    cmake --build . --config Release
    ctest -C Release
```

## Expected Results
```text
    100% tests passed, 0 tests failed out of 6

    Test #1: test_crc ..................... Passed
    Test #2: test_protocol ................ Passed
    Test #3: test_discrete ................ Passed
    Test #4: test_random .................. Passed
    Test #5: test_control ................. Passed
    Test #6: test_enable_loopback ......... Passed
```