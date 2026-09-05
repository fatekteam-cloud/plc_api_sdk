# **8. Using DLLs Dynamically**
[![Version](https://img.shields.io/badge/version-1.0.11-blue)]()

## Understanding Dynamic Loading

When using the **SDK** dynamically, you have two options:

| Method | Description | Use Case |
|--------|-------------|----------|
| **Static Linking** | Link with `.lib` files at build time | Most common, simpler to use |
| **Dynamic Loading** | Load `.dll` at runtime with `LoadLibrary`/`GetProcAddress` | Plugins, runtime selection, reduced dependencies |

## Option 1: Static Linking (Recommended for most users)

#### Windows (Visual Studio)
```
1. Add Include Directory: 
Project → Properties → C/C++ → Additional Include Directories
C:\Program Files\MPlcSDK_V1.0.11\include
```

```
2. Add Library Directory: 
Project → Properties → Linker → Additional Library Directories
C:\Program Files\MPlcSDK_V1.0.11\library
```

```
3. Add Dependencies: 
Project → Properties → Linker → Input → Additional Dependencies

client_lib.lib
packet_maker.lib
```
---


```
4. Include Headers in Your Code:

#include <plc_client.h>
#include <fatek_protocol.h>
#include <address_parser.h>

```
---
```
5. Copy DLLs to Output: Ensure client_lib.dll and packet_maker.dll are in your executable directory or **PATH**.
```

#### Linux (**GCC**)

```bash
# Compile with static linking
gcc -o myapp myapp.c \
    -I/opt/mplc/include \
    -L/opt/mplc/library \
    -lclient_lib -lpacket_maker

# Or with rpath to find DLLs

gcc -o myapp myapp.c \
    -I/opt/mplc/include \
    -L/opt/mplc/library \
    -Wl,-rpath,/opt/mplc/bin \
    -lclient_lib -lpacket_maker

```
---

## Option 2: Dynamic Loading (For advanced users)
### Prerequisites
- Before using dynamic loading, you need the header file to define the function types:

```c 
#include <plc_client.h>  // For type definitions (PlcClient*, ConnectionParams, etc.) 
#include <fatek_protocol.h>  // For protocol constants 
```

> Note: You only need the header file, **NOT** the import library (.lib) for dynamic loading.

### Windows Example (LoadLibrary / GetProcAddress) 
```c 
    #include <windows.h> 
    #include <stdio.h> 
    #include <stdlib.h> 
    #include <string.h>

    // Include header for type definitions (no linking required) 
    #include <plc_client.h> 
    #include <fatek_protocol.h>

    // ============================================================ 
    // Function Pointer Types - **MUST** match the header signatures 
    // ============================================================

    // Client Lifecycle 
    typedef PlcClient* (*PLC_CLIENT_CREATE)(void); 
    typedef void (*PLC_CLIENT_DESTROY)(PlcClient*);

    // Connection Management 
    typedef int (*PLC_CLIENT_CONNECT)(PlcClient*, const ConnectionParams*); 
    typedef int (*PLC_CLIENT_CONNECT_EX)(PlcClient*, const ExtendedConnectionParams*); 
    typedef void (*PLC_CLIENT_DISCONNECT)(PlcClient*);  
    typedef int (*PLC_CLIENT_IS_CONNECTED)(PlcClient*);

    // 16-bit Register Operations 
    typedef int (*PLC_CLIENT_READ_REGISTER_EX)(PlcClient*, uint32_t, uint16_t, uint16_t*); 
    typedef int (*PLC_CLIENT_WRITE_REGISTER_EX)(PlcClient*, uint32_t, uint16_t, uint16_t); 
    typedef int (*PLC_CLIENT_READ_REGISTERS_EX)(PlcClient*, uint32_t, uint16_t, uint16_t, uint16_t*); 
    typedef int (*PLC_CLIENT_WRITE_REGISTERS_EX)(PlcClient*, uint32_t, uint16_t, uint16_t, const uint16_t*);

    // 32-bit Register Operations 
    typedef int (*PLC_CLIENT_READ_REGISTER_32)(PlcClient*, uint32_t, uint16_t, uint32_t*); 
    typedef int (*PLC_CLIENT_WRITE_REGISTER_32)(PlcClient*, uint32_t, uint16_t, uint32_t); 
    typedef int (*PLC_CLIENT_READ_REGISTERS_32)(PlcClient*, uint32_t, uint16_t, uint16_t, uint32_t*); 
    typedef int (*PLC_CLIENT_WRITE_REGISTERS_32)(PlcClient*, uint32_t, uint16_t, uint16_t, const uint32_t*);

    // Legacy (deprecated, but kept for compatibility) 
    typedef int (*PLC_CLIENT_READ_REGISTER)(PlcClient*, uint16_t, uint16_t*); 
    typedef int (*PLC_CLIENT_WRITE_REGISTER)(PlcClient*, uint16_t, uint16_t); 
    typedef int (*PLC_CLIENT_READ_REGISTERS)(PlcClient*, uint16_t, uint16_t, uint16_t*); 
    typedef int (*PLC_CLIENT_WRITE_REGISTERS)(PlcClient*, uint16_t, uint16_t, const uint16_t*);

    // Discrete Operations 
    typedef int (*PLC_CLIENT_READ_DISCRETE_SINGLE)(PlcClient*, uint8_t, uint16_t, uint8_t*); 
    typedef int (*PLC_CLIENT_WRITE_DISCRETE_SINGLE)(PlcClient*, uint8_t, uint16_t, uint8_t); 
    typedef int (*PLC_CLIENT_READ_DISCRETE_BATCH)(PlcClient*, uint8_t, uint16_t, uint16_t, uint8_t*); 
    typedef int (*PLC_CLIENT_WRITE_DISCRETE_BATCH)(PlcClient*, uint8_t, uint16_t, uint16_t, const uint8_t*);

    // String Address Operations 
    typedef int (*PLC_CLIENT_READ_STRING)(PlcClient*, const char*, uint32_t*); 
    typedef int (*PLC_CLIENT_WRITE_STRING)(PlcClient*, const char*, uint32_t); 
    typedef int (*PLC_CLIENT_READ_MULTIPLE_STRING)(PlcClient*, const char**, int, uint32_t*); 
    typedef int (*PLC_CLIENT_WRITE_MULTIPLE_STRING)(PlcClient*, const char**, const uint32_t*, int);

    // **PLC** Control 
    typedef int (*PLC_CLIENT_GET_SYSTEM_STATUS)(PlcClient*, PlcSystemStatus*); 
    typedef int (*PLC_CLIENT_SET_RUN_STOP)(PlcClient*, uint8_t); 
    typedef int (*PLC_CLIENT_CONTROL_DISCRETE)(PlcClient*, uint8_t, uint16_t, uint8_t);

    // Typed Read/Write 
    typedef int (*PLC_CLIENT_READ_TYPED)(PlcClient*, const char*, DataType, void*); 
    typedef int (*PLC_CLIENT_WRITE_TYPED)(PlcClient*, const char*, DataType, const void*);

    // Error Handling 
    typedef int (*PLC_CLIENT_GET_LAST_ERROR)(PlcClient*); 
    typedef const char* (*PLC_CLIENT_GET_LAST_ERROR_STRING)(PlcClient*);

    // Configuration 
    typedef void (*PLC_CLIENT_SET_TIMEOUT)(PlcClient*, int); 
    typedef void (*PLC_CLIENT_SET_RETRY_COUNT)(PlcClient*, int);

    // Enable Status 
    typedef int (*PLC_CLIENT_READ_ENABLE_STATUS)(PlcClient*, uint8_t, uint16_t, uint16_t, uint8_t*);

    // Diagnostics 
    typedef int (*PLC_CLIENT_LOOPBACK_TEST)(PlcClient*, const uint8_t*, size_t, uint8_t*, size_t*);

    // ============================================================ 
    // **DLL** Function Table Structure 
    // ============================================================

    typedef struct {
        **HMODULE** hModule;
        
        // Client Lifecycle
        PLC_CLIENT_CREATE plc_client_create;
        PLC_CLIENT_DESTROY plc_client_destroy;
        
        // Connection
        PLC_CLIENT_CONNECT plc_client_connect;
        PLC_CLIENT_CONNECT_EX plc_client_connect_ex;
        PLC_CLIENT_DISCONNECT plc_client_disconnect;
        PLC_CLIENT_IS_CONNECTED plc_client_is_connected;
        
        // 16-bit Register
        PLC_CLIENT_READ_REGISTER_EX plc_client_read_register_ex;
        PLC_CLIENT_WRITE_REGISTER_EX plc_client_write_register_ex;
        PLC_CLIENT_READ_REGISTERS_EX plc_client_read_registers_ex;
        PLC_CLIENT_WRITE_REGISTERS_EX plc_client_write_registers_ex;
        
        // 32-bit Register
        PLC_CLIENT_READ_REGISTER_32 plc_client_read_register_32;
        PLC_CLIENT_WRITE_REGISTER_32 plc_client_write_register_32;
        PLC_CLIENT_READ_REGISTERS_32 plc_client_read_registers_32;
        PLC_CLIENT_WRITE_REGISTERS_32 plc_client_write_registers_32;
        
        // String Address
        PLC_CLIENT_READ_STRING plc_client_read_string;
        PLC_CLIENT_WRITE_STRING plc_client_write_string;
        PLC_CLIENT_READ_MULTIPLE_STRING plc_client_read_multiple_string;
        PLC_CLIENT_WRITE_MULTIPLE_STRING plc_client_write_multiple_string;
        
        // Discrete
        PLC_CLIENT_READ_DISCRETE_SINGLE plc_client_read_discrete_single;
        PLC_CLIENT_WRITE_DISCRETE_SINGLE plc_client_write_discrete_single;
        PLC_CLIENT_READ_DISCRETE_BATCH plc_client_read_discrete_batch;
        PLC_CLIENT_WRITE_DISCRETE_BATCH plc_client_write_discrete_batch;
        
        // Control
        PLC_CLIENT_GET_SYSTEM_STATUS plc_client_get_system_status;
        PLC_CLIENT_SET_RUN_STOP plc_client_set_run_stop;
        PLC_CLIENT_CONTROL_DISCRETE plc_client_control_discrete;
        
        // Typed
        PLC_CLIENT_READ_TYPED plc_client_read_typed;
        PLC_CLIENT_WRITE_TYPED plc_client_write_typed;
        
        // Error
        PLC_CLIENT_GET_LAST_ERROR plc_client_get_last_error;
        PLC_CLIENT_GET_LAST_ERROR_STRING plc_client_get_last_error_string;
        
        // Configuration
        PLC_CLIENT_SET_TIMEOUT plc_client_set_timeout;
        PLC_CLIENT_SET_RETRY_COUNT plc_client_set_retry_count;
        
        // Enable Status
        PLC_CLIENT_READ_ENABLE_STATUS plc_client_read_enable_status;
        
        // Diagnostics
        PLC_CLIENT_LOOPBACK_TEST plc_client_loopback_test;
    } ClientLibFunctions;

    // ============================================================ 
    // Helper: Load Client Library 
    // ============================================================

    int load_client_library(ClientLibFunctions* funcs, const char* dllPath) {
        if (!funcs) return -1;
        memset(funcs, 0, sizeof(ClientLibFunctions));
        
        // Load **DLL**
        funcs->hModule = LoadLibraryA(dllPath ? dllPath : *client_lib.dll*);
        if (!funcs->hModule) {
        printf(*Failed to load client_lib.dll (Error: %lu)\n*, GetLastError());
        return -1;
        }
        
        // Helper macro to load function
        #define LOAD_FUNC(name) \
        funcs->name = (PLC_CLIENT_##name)GetProcAddress(funcs->hModule, #name); \
        if (!funcs->name) { \
        printf(*Failed to load function: %s\n*, #name); \
        FreeLibrary(funcs->hModule); \
        return -1; \
        }
        
        // Client Lifecycle
        LOAD_FUNC(plc_client_create);
        LOAD_FUNC(plc_client_destroy);
        
        // Connection
        LOAD_FUNC(plc_client_connect);
        LOAD_FUNC(plc_client_connect_ex);
        LOAD_FUNC(plc_client_disconnect);
        LOAD_FUNC(plc_client_is_connected);
        
        // 16-bit Register
        LOAD_FUNC(plc_client_read_register_ex);
        LOAD_FUNC(plc_client_write_register_ex);
        LOAD_FUNC(plc_client_read_registers_ex);
        LOAD_FUNC(plc_client_write_registers_ex);
        
        // 32-bit Register
        LOAD_FUNC(plc_client_read_register_32);
        LOAD_FUNC(plc_client_write_register_32);
        LOAD_FUNC(plc_client_read_registers_32);
        LOAD_FUNC(plc_client_write_registers_32);
        
        // String Address
        LOAD_FUNC(plc_client_read_string);
        LOAD_FUNC(plc_client_write_string);
        LOAD_FUNC(plc_client_read_multiple_string);
        LOAD_FUNC(plc_client_write_multiple_string);
        
        // Discrete
        LOAD_FUNC(plc_client_read_discrete_single);
        LOAD_FUNC(plc_client_write_discrete_single);
        LOAD_FUNC(plc_client_read_discrete_batch);
        LOAD_FUNC(plc_client_write_discrete_batch);
        
        // Control
        LOAD_FUNC(plc_client_get_system_status);
        LOAD_FUNC(plc_client_set_run_stop);
        LOAD_FUNC(plc_client_control_discrete);
        
        // Typed
        LOAD_FUNC(plc_client_read_typed);
        LOAD_FUNC(plc_client_write_typed);
        
        // Error
        LOAD_FUNC(plc_client_get_last_error);
        LOAD_FUNC(plc_client_get_last_error_string);
        
        // Configuration
        LOAD_FUNC(plc_client_set_timeout);
        LOAD_FUNC(plc_client_set_retry_count);
        
        // Enable Status
        LOAD_FUNC(plc_client_read_enable_status);
        
        // Diagnostics
        LOAD_FUNC(plc_client_loopback_test);
        
        #undef LOAD_FUNC
        
        return 0;
    }

    // ============================================================ 
    // Helper: Unload Client Library 
    // ============================================================

    void unload_client_library(ClientLibFunctions* funcs) {
        if (funcs && funcs->hModule) {
        FreeLibrary(funcs->hModule);
        funcs->hModule = **NULL**;
        memset(funcs, 0, sizeof(ClientLibFunctions));
        }
    }

    // ============================================================ 
    // Example: Using the Dynamically Loaded Library 
    // ============================================================

    int main() {
        ClientLibFunctions client;
        
        // 1. Load the **DLL**
        if (load_client_library(&client, **NULL**) != 0) {
        printf(*Failed to load client library\n*);
        return 1;
        }
        
        printf(*✅ Client library loaded successfully\n*);
        
        // 2. Create client
        PlcClient* plc = client.plc_client_create();
        if (!plc) {
        printf(*Failed to create client\n*);
        unload_client_library(&client);
        return 1;
        }
        
        printf(*✅ Client created\n*);
        
        // 3. Connect to **PLC**
        ConnectionParams params;
        params.ipAddress = ***192**.**168**.2.4*;
        params.port = **501**;
        params.timeoutMs = **3000**;
        params.retryCount = 3;
        params.stationId = 1;
        
        if (client.plc_client_connect(plc, &params) != 0) {
        printf(*Connection failed: %s\n*, client.plc_client_get_last_error_string(plc));
        client.plc_client_destroy(plc);
        unload_client_library(&client);
        return 1;
        }
        
        printf(*✅ Connected to **PLC**\n*);
        
        // 4. Read **D100**
        uint16_t value;
        if (client.plc_client_read_register_ex(plc, 0x44, **100**, &value) == 0) {
        printf(*✅ **D100** = %d (0x%**04X**)\n*, value, value);
        } else {
        printf(*❌ Failed to read **D100**\n*);
        }
        
        // 5. Write **D250**
        if (client.plc_client_write_register_ex(plc, 0x44, **250**, **8888**) == 0) {
        printf(*✅ **D250** = **8888** written\n*);
        } else {
        printf(*❌ Failed to write **D250**\n*);
        }
        
        // 6. Read using string address
        uint32_t stringValue;
        if (client.plc_client_read_string(plc, *D100*, &stringValue) == 0) {
        printf(*✅ **D100** (via string) = %u\n*, stringValue);
        }
        
        // 7. Cleanup
        client.plc_client_disconnect(plc);
        client.plc_client_destroy(plc);
        unload_client_library(&client);
        
        printf(*✅ Cleanup complete\n*);
        return 0;
    }
```

### Linux Example 
```c
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Include header for type definitions 
#include <plc_client.h> 
#include <fatek_protocol.h>

// Function pointer types (same as Windows example)
typedef PlcClient* (*PLC_CLIENT_CREATE)(void); 
typedef void (*PLC_CLIENT_DESTROY)(PlcClient*); 
typedef int (*PLC_CLIENT_CONNECT)(PlcClient*, const ConnectionParams*); 
// ... (define all other function pointer types)

typedef struct {
    void* handle;
    PLC_CLIENT_CREATE plc_client_create;
    PLC_CLIENT_DESTROY plc_client_destroy;
    PLC_CLIENT_CONNECT plc_client_connect;
    // ... (all other function pointers)
} ClientLibFunctions;

int load_client_library(ClientLibFunctions* funcs, const char* soPath) {
    if (!funcs) return -1;
    memset(funcs, 0, sizeof(ClientLibFunctions));
    
    // Load shared library
    funcs->handle = dlopen(soPath ? soPath : *libclient_lib.so*, RTLD_LAZY);
    if (!funcs->handle) {
    printf(*Failed to load client library: %s\n*, dlerror());
    return -1;
    }
    
    // Clear any existing error
    dlerror();
    
    // Helper macro to load function
    #define LOAD_FUNC(name) \
    funcs->name = (PLC_CLIENT_##name)dlsym(funcs->handle, #name); \
    if (dlerror() != **NULL**) { \
    printf(*Failed to load function: %s\n*, #name); \
    dlclose(funcs->handle); \
    return -1; \
    }
    
    // Load all functions (same as Windows)
    LOAD_FUNC(plc_client_create);
    LOAD_FUNC(plc_client_destroy);
    LOAD_FUNC(plc_client_connect);
    // ... (all other functions)
    
    #undef LOAD_FUNC
    return 0;
}

void unload_client_library(ClientLibFunctions* funcs) {
    if (funcs && funcs->handle) {
    dlclose(funcs->handle);
    funcs->handle = **NULL**;
    memset(funcs, 0, sizeof(ClientLibFunctions));
    }
}

int main() {
    ClientLibFunctions client;
    
    if (load_client_library(&client, **NULL**) != 0) {
    printf(*Failed to load client library\n*);
    return 1;
    }
    
    printf(*✅ Client library loaded successfully\n*);
    
    PlcClient* plc = client.plc_client_create();
    // ... (rest of code same as Windows)
    
    unload_client_library(&client);
    return 0;
}
```
---

## Compiling Dynamic Loading Examples
### Windows

```bash
# Compile with header only (no .lib linking required)
cl /I*C:\Program Files\MPlcSDK_V1.0.11\include* dynamic_load_example.c

# Or with GCC (MinGW)
gcc -o dynamic_load_example.exe dynamic_load_example.c -I*C:\Program Files\MPlcSDK_V1.0.11\include*
```

### Linux
```bash
# Compile with header only (no .so linking required)
gcc -o dynamic_load_example dynamic_load_example.c -I/opt/mplc/include -ldl
```

### Compilation Summary
|Method	|Compile Command	|Required Files|
|-------|-------------------|-------------|
|`Static Linking`	|`gcc -o app app.c -Iinclude -Llibrary -lclient_lib -lpacket_maker`	|Headers + .lib/.a files
|`Dynamic Loading`	|`gcc -o app app.c -Iinclude` (Windows: no extra libs, Linux: -ldl)	|Headers only (no .lib/.a)

---

## Summary of What the Customer Needs

| For Static Linking | For Dynamic Loading |
|-------------------|---------------------|
| ✅ Header files (`plc_client.h`, `fatek_protocol.h`, `address_parser.h`) | ✅ Header files (`plc_client.h`, `fatek_protocol.h`, `address_parser.h`) |
| ✅ Import libraries (`client_lib.lib`, `packet_maker.lib`) | ❌ No import libraries needed |
| ✅ DLLs at runtime (`client_lib.dll`, `packet_maker.dll`) | ✅ DLLs at runtime (`client_lib.dll`, `packet_maker.dll`) |
| ✅ Link with `.lib` files | ✅ Load with `LoadLibrary`/`dlopen` |


> **The key insight:** For dynamic loading, the customer only needs the **header files** (for type definitions) and the **DLLs** (for runtime loading). No import libraries are required!