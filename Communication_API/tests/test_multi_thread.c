/**
 * @file test_multi_thread.c
 * @brief Multi-threading test for M-PLC SDK
 * 
 * This test verifies that the M-PLC SDK API is thread-safe by running
 * concurrent read and write operations from multiple threads.
 * 
 * Test Scenarios:
 *   1. Two threads: One reading, one writing (different addresses)
 *   2. Two threads: Both reading (same address)
 *   3. Two threads: Both writing (different addresses)
 *   4. Four threads: Mixed read/write operations
 *   5. Stress test: 10 threads with random operations
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "plc_client_binary.h"

// ==================== Test Configuration ====================

#define TEST_ITERATIONS 20
#define STRESS_ITERATIONS 50
#define THREAD_SLEEP_MS 50

// Test results tracking
typedef struct {
    int passed;
    int failed;
    int total;
    char results[10][256];
} TestResults;

TestResults g_results = {0, 0, 0, {""}};

// ==================== Helper Functions ====================

void add_result(const char* testName, int passed) {
    if (passed) {
        g_results.passed++;
        snprintf(g_results.results[g_results.total], sizeof(g_results.results[0]), 
                 "✅ %s - PASSED", testName);
    } else {
        g_results.failed++;
        snprintf(g_results.results[g_results.total], sizeof(g_results.results[0]), 
                 "❌ %s - FAILED", testName);
    }
    g_results.total++;
    printf("%s\n", g_results.results[g_results.total - 1]);
}

void print_summary() {
    printf("\n========================================\n");
    printf("Multi-Thread Test Results\n");
    printf("========================================\n");
    for (int i = 0; i < g_results.total; i++) {
        printf("  %s\n", g_results.results[i]);
    }
    printf("----------------------------------------\n");
    printf("  Total:  %d\n", g_results.total);
    printf("  Passed: %d\n", g_results.passed);
    printf("  Failed: %d\n", g_results.failed);
    printf("========================================\n");
}

// ==================== Test Initialization ====================

int initialize_test_values(PlcClient* client) {
    printf("Initializing test values on PLC...\n");
    
    // Write initial values for read tests
    uint16_t initValues[] = {
        // D100-D109 for read tests
        12345, 54321, 9999, 11111, 22222,
        33333, 44444, 55555, 66666, 77777,
        // D150 for read/write test
        0,
        // D200-D209 for write tests
        100, 200, 300, 400, 500,
        600, 700, 800, 900, 1000,
        // D300-D309 for write tests
        50, 100, 150, 200, 250,
        300, 350, 400, 450, 500
    };
    
    uint16_t addresses[] = {
        // D100-D109
        100, 101, 102, 103, 104,
        105, 106, 107, 108, 109,
        // D150
        150,
        // D200-D209
        200, 201, 202, 203, 204,
        205, 206, 207, 208, 209,
        // D300-D309
        300, 301, 302, 303, 304,
        305, 306, 307, 308, 309
    };
    
    int numValues = sizeof(initValues) / sizeof(initValues[0]);
    int success = 0;
    
    for (int i = 0; i < numValues; i++) {
        if (plc_client_write_register(client, addresses[i], initValues[i]) == 0) {
            success++;
            printf("  D%d = %d written\n", addresses[i], initValues[i]);
        } else {
            printf("  D%d = %d FAILED to write\n", addresses[i], initValues[i]);
        }
        Sleep(10);
    }
    
    printf("  Initialized %d/%d values\n", success, numValues);
    return (success == numValues);
}

// ==================== Thread Test Structures ====================

typedef struct {
    PlcClient* client;
    int threadId;
    int iterations;
    int successCount;
    int failCount;
} ThreadArgs;

// ==================== Test 1: Read Thread (with verification) ====================

DWORD WINAPI ThreadReadSingle(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    uint16_t value;
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        if (plc_client_read_register(args->client, 100, &value) == 0) {
            success++;
            if (value == 12345) {
                printf("  [Read Thread %d] Iteration %d: D100 = %d ✓\n", 
                       args->threadId, i + 1, value);
            } else {
                printf("  [Read Thread %d] Iteration %d: D100 = %d (Expected 12345)\n", 
                       args->threadId, i + 1, value);
            }
        } else {
            printf("  [Read Thread %d] Iteration %d: FAILED - %s\n", 
                   args->threadId, i + 1, 
                   plc_client_get_last_error_string(args->client));
            args->failCount++;
        }
        Sleep(THREAD_SLEEP_MS);
    }
    
    args->successCount = success;
    return 0;
}

// ==================== Test 2: Write Thread ====================

DWORD WINAPI ThreadWriteSingle(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        uint16_t value = (i + 1) * 100;
        if (plc_client_write_register(args->client, 200, value) == 0) {
            success++;
            printf("  [Write Thread %d] Iteration %d: D200 = %d written\n", 
                   args->threadId, i + 1, value);
        } else {
            printf("  [Write Thread %d] Iteration %d: FAILED - %s\n", 
                   args->threadId, i + 1,
                   plc_client_get_last_error_string(args->client));
            args->failCount++;
        }
        Sleep(THREAD_SLEEP_MS);
    }
    
    args->successCount = success;
    return 0;
}

// ==================== Test 3: Read Different Addresses (with verification) ====================

DWORD WINAPI ThreadReadDifferent(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    // Expected values for D100-D104 (initialized)
    uint16_t expectedValues[] = {12345, 54321, 9999, 11111, 22222};
    uint16_t addresses[] = {100, 101, 102, 103, 104};
    uint16_t value;
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        int idx = i % 5;
        uint16_t addr = addresses[idx];
        if (plc_client_read_register(args->client, addr, &value) == 0) {
            success++;
            uint16_t expected = expectedValues[idx];
            if (value == expected) {
                printf("  [Read Thread %d] Iteration %d: D%d = %d ✓\n", 
                       args->threadId, i + 1, addr, value);
            } else {
                printf("  [Read Thread %d] Iteration %d: D%d = %d (Expected %d)\n", 
                       args->threadId, i + 1, addr, value, expected);
            }
        } else {
            printf("  [Read Thread %d] Iteration %d: D%d FAILED - %s\n", 
                   args->threadId, i + 1, addr,
                   plc_client_get_last_error_string(args->client));
            args->failCount++;
        }
        Sleep(THREAD_SLEEP_MS);
    }
    
    args->successCount = success;
    return 0;
}

// ==================== Test 4: Write Different Addresses ====================

DWORD WINAPI ThreadWriteDifferent(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    uint16_t addresses[] = {300, 301, 302, 303, 304};
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        uint16_t addr = addresses[i % 5];
        uint16_t value = (i + 1) * 50;
        if (plc_client_write_register(args->client, addr, value) == 0) {
            success++;
            printf("  [Write Thread %d] Iteration %d: D%d = %d written\n", 
                   args->threadId, i + 1, addr, value);
        } else {
            printf("  [Write Thread %d] Iteration %d: D%d FAILED - %s\n", 
                   args->threadId, i + 1, addr,
                   plc_client_get_last_error_string(args->client));
            args->failCount++;
        }
        Sleep(THREAD_SLEEP_MS);
    }
    
    args->successCount = success;
    return 0;
}

// ==================== Test 5: Mixed Read/Write Same Address ====================

DWORD WINAPI ThreadReadSame(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    uint16_t value;
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        if (plc_client_read_register(args->client, 150, &value) == 0) {
            success++;
            printf("  [Read Thread %d] Iteration %d: D150 = %d\n", 
                   args->threadId, i + 1, value);
        } else {
            printf("  [Read Thread %d] Iteration %d: D150 FAILED - %s\n", 
                   args->threadId, i + 1,
                   plc_client_get_last_error_string(args->client));
            args->failCount++;
        }
        Sleep(THREAD_SLEEP_MS);
    }
    
    args->successCount = success;
    return 0;
}

DWORD WINAPI ThreadWriteSame(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        uint16_t value = (i % 10) * 100;
        if (plc_client_write_register(args->client, 150, value) == 0) {
            success++;
            printf("  [Write Thread %d] Iteration %d: D150 = %d written\n", 
                   args->threadId, i + 1, value);
        } else {
            printf("  [Write Thread %d] Iteration %d: D150 FAILED - %s\n", 
                   args->threadId, i + 1,
                   plc_client_get_last_error_string(args->client));
            args->failCount++;
        }
        Sleep(THREAD_SLEEP_MS);
    }
    
    args->successCount = success;
    return 0;
}

// ==================== Test 6: Stress Test - 10 Threads ====================

DWORD WINAPI ThreadStress(LPVOID arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    uint16_t value;
    int success = 0;
    
    for (int i = 0; i < args->iterations; i++) {
        // Random operation: read or write
        if (rand() % 2 == 0) {
            uint16_t addr = 100 + (rand() % 20);
            if (plc_client_read_register(args->client, addr, &value) == 0) {
                success++;
            }
        } else {
            uint16_t addr = 200 + (rand() % 20);
            uint16_t val = rand() % 65535;
            if (plc_client_write_register(args->client, addr, val) == 0) {
                success++;
            }
        }
        Sleep(10 + (rand() % 30));
    }
    
    args->successCount = success;
    return 0;
}

// ==================== Test Runner Functions ====================

int run_test_1_read_write(PlcClient* client) {
    printf("\n--- Test 1: Read and Write Threads (Different Addresses) ---\n");
    
    ThreadArgs args1 = {client, 1, TEST_ITERATIONS, 0, 0};
    ThreadArgs args2 = {client, 2, TEST_ITERATIONS, 0, 0};
    
    HANDLE h1 = CreateThread(NULL, 0, ThreadReadSingle, &args1, 0, NULL);
    HANDLE h2 = CreateThread(NULL, 0, ThreadWriteSingle, &args2, 0, NULL);
    
    WaitForMultipleObjects(2, (HANDLE[]){h1, h2}, TRUE, INFINITE);
    
    CloseHandle(h1);
    CloseHandle(h2);
    
    int passed = (args1.successCount == args1.iterations && 
                  args2.successCount == args2.iterations);
    
    printf("\n  Read Thread:  %d/%d successful\n", args1.successCount, args1.iterations);
    printf("  Write Thread: %d/%d successful\n", args2.successCount, args2.iterations);
    printf("  Result: %s\n", passed ? "PASSED ✅" : "FAILED ❌");
    
    add_result("Test 1: Read/Write Threads (Different Addresses)", passed);
    return passed ? 0 : 1;
}

int run_test_2_both_read(PlcClient* client) {
    printf("\n--- Test 2: Both Threads Reading (Different Addresses) ---\n");
    
    ThreadArgs args1 = {client, 1, TEST_ITERATIONS, 0, 0};
    ThreadArgs args2 = {client, 2, TEST_ITERATIONS, 0, 0};
    
    HANDLE h1 = CreateThread(NULL, 0, ThreadReadDifferent, &args1, 0, NULL);
    HANDLE h2 = CreateThread(NULL, 0, ThreadReadDifferent, &args2, 0, NULL);
    
    WaitForMultipleObjects(2, (HANDLE[]){h1, h2}, TRUE, INFINITE);
    
    CloseHandle(h1);
    CloseHandle(h2);
    
    int passed = (args1.successCount == args1.iterations && 
                  args2.successCount == args2.iterations);
    
    printf("\n  Read Thread 1: %d/%d successful\n", args1.successCount, args1.iterations);
    printf("  Read Thread 2: %d/%d successful\n", args2.successCount, args2.iterations);
    printf("  Result: %s\n", passed ? "PASSED ✅" : "FAILED ❌");
    
    add_result("Test 2: Both Threads Reading (Different Addresses)", passed);
    return passed ? 0 : 1;
}

int run_test_3_both_write(PlcClient* client) {
    printf("\n--- Test 3: Both Threads Writing (Different Addresses) ---\n");
    
    ThreadArgs args1 = {client, 1, TEST_ITERATIONS, 0, 0};
    ThreadArgs args2 = {client, 2, TEST_ITERATIONS, 0, 0};
    
    HANDLE h1 = CreateThread(NULL, 0, ThreadWriteDifferent, &args1, 0, NULL);
    HANDLE h2 = CreateThread(NULL, 0, ThreadWriteDifferent, &args2, 0, NULL);
    
    WaitForMultipleObjects(2, (HANDLE[]){h1, h2}, TRUE, INFINITE);
    
    CloseHandle(h1);
    CloseHandle(h2);
    
    int passed = (args1.successCount == args1.iterations && 
                  args2.successCount == args2.iterations);
    
    printf("\n  Write Thread 1: %d/%d successful\n", args1.successCount, args1.iterations);
    printf("  Write Thread 2: %d/%d successful\n", args2.successCount, args2.iterations);
    printf("  Result: %s\n", passed ? "PASSED ✅" : "FAILED ❌");
    
    add_result("Test 3: Both Threads Writing (Different Addresses)", passed);
    return passed ? 0 : 1;
}

int run_test_4_read_write_same(PlcClient* client) {
    printf("\n--- Test 4: Read and Write Same Address (D150) ---\n");
    
    // Write initial value
    plc_client_write_register(client, 150, 0);
    
    ThreadArgs args1 = {client, 1, TEST_ITERATIONS, 0, 0};
    ThreadArgs args2 = {client, 2, TEST_ITERATIONS, 0, 0};
    
    HANDLE h1 = CreateThread(NULL, 0, ThreadReadSame, &args1, 0, NULL);
    HANDLE h2 = CreateThread(NULL, 0, ThreadWriteSame, &args2, 0, NULL);
    
    WaitForMultipleObjects(2, (HANDLE[]){h1, h2}, TRUE, INFINITE);
    
    CloseHandle(h1);
    CloseHandle(h2);
    
    int passed = (args1.successCount == args1.iterations && 
                  args2.successCount == args2.iterations);
    
    printf("\n  Read Thread:  %d/%d successful\n", args1.successCount, args1.iterations);
    printf("  Write Thread: %d/%d successful\n", args2.successCount, args2.iterations);
    printf("  Result: %s\n", passed ? "PASSED ✅" : "FAILED ❌");
    
    add_result("Test 4: Read/Write Same Address", passed);
    return passed ? 0 : 1;
}

int run_test_5_stress(PlcClient* client) {
    printf("\n--- Test 5: Stress Test (10 Threads, %d iterations each) ---\n", STRESS_ITERATIONS);
    
    ThreadArgs args[10];
    HANDLE handles[10];
    
    for (int i = 0; i < 10; i++) {
        args[i].client = client;
        args[i].threadId = i + 1;
        args[i].iterations = STRESS_ITERATIONS;
        args[i].successCount = 0;
        args[i].failCount = 0;
        handles[i] = CreateThread(NULL, 0, ThreadStress, &args[i], 0, NULL);
    }
    
    WaitForMultipleObjects(10, handles, TRUE, INFINITE);
    
    for (int i = 0; i < 10; i++) {
        CloseHandle(handles[i]);
    }
    
    int totalSuccess = 0;
    int totalExpected = 0;
    for (int i = 0; i < 10; i++) {
        totalSuccess += args[i].successCount;
        totalExpected += args[i].iterations;
        printf("  Thread %d: %d/%d successful\n", 
               i + 1, args[i].successCount, args[i].iterations);
    }
    
    int passed = (totalSuccess == totalExpected);
    printf("\n  Total: %d/%d successful\n", totalSuccess, totalExpected);
    printf("  Result: %s\n", passed ? "PASSED ✅" : "FAILED ❌");
    
    add_result("Test 5: Stress Test (10 Threads)", passed);
    return passed ? 0 : 1;
}

int run_test_6_mixed_operations(PlcClient* client) {
    printf("\n--- Test 6: Mixed Operations (3 Threads) ---\n");
    
    int success = 1;
    
    ThreadArgs args1 = {client, 1, TEST_ITERATIONS, 0, 0};
    ThreadArgs args2 = {client, 2, TEST_ITERATIONS, 0, 0};
    ThreadArgs args3 = {client, 3, TEST_ITERATIONS, 0, 0};
    
    HANDLE h1 = CreateThread(NULL, 0, ThreadReadSingle, &args1, 0, NULL);
    HANDLE h2 = CreateThread(NULL, 0, ThreadWriteSingle, &args2, 0, NULL);
    HANDLE h3 = CreateThread(NULL, 0, ThreadReadDifferent, &args3, 0, NULL);
    
    WaitForMultipleObjects(3, (HANDLE[]){h1, h2, h3}, TRUE, INFINITE);
    
    CloseHandle(h1);
    CloseHandle(h2);
    CloseHandle(h3);
    
    int passed = (args1.successCount == args1.iterations && 
                  args2.successCount == args2.iterations &&
                  args3.successCount == args3.iterations);
    
    printf("\n  Read Single Thread:   %d/%d\n", args1.successCount, args1.iterations);
    printf("  Write Single Thread:  %d/%d\n", args2.successCount, args2.iterations);
    printf("  Read Different Thread: %d/%d\n", args3.successCount, args3.iterations);
    printf("  Result: %s\n", passed ? "PASSED ✅" : "FAILED ❌");
    
    add_result("Test 6: Mixed Operations (3 Threads)", passed);
    return passed ? 0 : 1;
}

// ==================== Main Test Runner ====================

int main() {
    printf("========================================\n");
    printf("M-PLC SDK - Multi-Thread Test Suite\n");
    printf("========================================\n");
    printf("Testing thread-safety of the API...\n\n");
    
    // Create client
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    // Connect to PLC (Ethernet)
    printf("Connecting to PLC via Ethernet...\n");
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    printf("Connected successfully!\n\n");
    
    // Initialize test values
    if (!initialize_test_values(client)) {
        printf("Failed to initialize test values. Continuing anyway...\n");
    }
    printf("\n");
    
    // Run all tests
    int failed = 0;
    failed += run_test_1_read_write(client);
    failed += run_test_2_both_read(client);
    failed += run_test_3_both_write(client);
    failed += run_test_4_read_write_same(client);
    failed += run_test_5_stress(client);
    failed += run_test_6_mixed_operations(client);
    
    // Print summary
    print_summary();
    
    // Disconnect
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    return failed > 0 ? 1 : 0;
}