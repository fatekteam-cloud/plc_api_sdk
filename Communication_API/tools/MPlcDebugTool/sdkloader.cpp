#include "sdkloader.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <windows.h>

// ---------------------------------------------------------------------------
// Function pointer storage
// ---------------------------------------------------------------------------

PlcClient* (*sdk_plc_client_create)() = nullptr;
void       (*sdk_plc_client_destroy)(PlcClient*) = nullptr;
int        (*sdk_plc_client_connect)(PlcClient*, const ConnectionParams*) = nullptr;
int        (*sdk_plc_client_connect_ex)(PlcClient*, const ExtendedConnectionParams*) = nullptr;
void       (*sdk_plc_client_disconnect)(PlcClient*) = nullptr;
int        (*sdk_plc_client_is_connected)(PlcClient*) = nullptr;

int        (*sdk_plc_client_read_register_ex)(PlcClient*, uint32_t, uint16_t, uint16_t*) = nullptr;
int        (*sdk_plc_client_write_register_ex)(PlcClient*, uint32_t, uint16_t, uint16_t) = nullptr;
int        (*sdk_plc_client_read_register_32)(PlcClient*, uint32_t, uint16_t, uint32_t*) = nullptr;
int        (*sdk_plc_client_write_register_32)(PlcClient*, uint32_t, uint16_t, uint32_t) = nullptr;
int        (*sdk_plc_client_read_registers_ex)(PlcClient*, uint32_t, uint16_t, uint16_t, uint16_t*) = nullptr;
int        (*sdk_plc_client_write_registers_ex)(PlcClient*, uint32_t, uint16_t, uint16_t, const uint16_t*) = nullptr;

int        (*sdk_plc_client_read_discrete_single)(PlcClient*, uint8_t, uint16_t, uint8_t*) = nullptr;
int        (*sdk_plc_client_write_discrete_single)(PlcClient*, uint8_t, uint16_t, uint8_t) = nullptr;
int        (*sdk_plc_client_read_discrete_batch)(PlcClient*, uint8_t, uint16_t, uint16_t, uint8_t*) = nullptr;
int        (*sdk_plc_client_write_discrete_batch)(PlcClient*, uint8_t, uint16_t, uint16_t, const uint8_t*) = nullptr;

int        (*sdk_plc_client_read_string)(PlcClient*, const char*, uint32_t*) = nullptr;
int        (*sdk_plc_client_write_string)(PlcClient*, const char*, uint32_t) = nullptr;
int        (*sdk_plc_client_read_typed)(PlcClient*, const char*, DataType, void*) = nullptr;
int        (*sdk_plc_client_write_typed)(PlcClient*, const char*, DataType, const void*) = nullptr;
int        (*sdk_plc_client_read_multiple_string)(PlcClient*, const char**, int, uint32_t*) = nullptr;
int        (*sdk_plc_client_write_multiple_string)(PlcClient*, const char**, const uint32_t*, int) = nullptr;

int        (*sdk_plc_client_get_system_status)(PlcClient*, PlcSystemStatus*) = nullptr;
int        (*sdk_plc_client_set_run_stop)(PlcClient*, uint8_t) = nullptr;
int        (*sdk_plc_client_control_discrete)(PlcClient*, uint8_t, uint16_t, uint8_t) = nullptr;
int        (*sdk_plc_client_read_enable_status)(PlcClient*, uint8_t, uint16_t, uint16_t, uint8_t*) = nullptr;

int        (*sdk_plc_client_random_read)(PlcClient*, const RandomReadItem*, uint16_t, RandomReadResult*) = nullptr;
int        (*sdk_plc_client_random_write)(PlcClient*, const RandomWriteItem*, uint16_t) = nullptr;

int        (*sdk_plc_client_loopback_test)(PlcClient*, const uint8_t*, size_t, uint8_t*, size_t*) = nullptr;

int         (*sdk_plc_client_get_last_error)(PlcClient*) = nullptr;
const char* (*sdk_plc_client_get_last_error_string)(PlcClient*) = nullptr;
void        (*sdk_plc_client_set_timeout)(PlcClient*, int) = nullptr;
void        (*sdk_plc_client_set_retry_count)(PlcClient*, int) = nullptr;

// ---------------------------------------------------------------------------
// Internal state
// ---------------------------------------------------------------------------

static HMODULE g_clientLib = nullptr;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static QString exeDirectory()
{
    return QCoreApplication::applicationDirPath();
}

static FARPROC mustResolve(HMODULE h, const char* name, QString* err)
{
    FARPROC p = GetProcAddress(h, name);
    if (!p && err) {
        *err = QString("Missing export in client_lib.dll: %1").arg(name);
    }
    return p;
}

// ---------------------------------------------------------------------------
// Loader
// ---------------------------------------------------------------------------

bool sdkLoad(QString* errorMsg)
{
    if (g_clientLib != nullptr) return true;

    const QString dllPath = QDir(exeDirectory()).filePath("client_lib.dll");

    if (!QFileInfo::exists(dllPath)) {
        if (errorMsg)
            *errorMsg = QString("client_lib.dll not found at: %1").arg(dllPath);
        return false;
    }

    g_clientLib = LoadLibraryW(reinterpret_cast<const wchar_t*>(dllPath.utf16()));
    if (!g_clientLib) {
        if (errorMsg)
            *errorMsg = QString("Failed to load client_lib.dll (error %1)")
                            .arg(GetLastError());
        return false;
    }

    // ---- Resolve every export we use ----

#define R(name) \
    sdk_##name = reinterpret_cast<decltype(sdk_##name)>( \
        mustResolve(g_clientLib, #name, errorMsg)); \
        if (!sdk_##name) return false;

    R(plc_client_create);
    R(plc_client_destroy);
    R(plc_client_connect);
    R(plc_client_connect_ex);
    R(plc_client_disconnect);
    R(plc_client_is_connected);

    R(plc_client_read_register_ex);
    R(plc_client_write_register_ex);
    R(plc_client_read_register_32);
    R(plc_client_write_register_32);
    R(plc_client_read_registers_ex);
    R(plc_client_write_registers_ex);

    R(plc_client_read_discrete_single);
    R(plc_client_write_discrete_single);
    R(plc_client_read_discrete_batch);
    R(plc_client_write_discrete_batch);

    R(plc_client_read_string);
    R(plc_client_write_string);
    R(plc_client_read_typed);
    R(plc_client_write_typed);
    R(plc_client_read_multiple_string);
    R(plc_client_write_multiple_string);

    R(plc_client_get_system_status);
    R(plc_client_set_run_stop);
    R(plc_client_control_discrete);
    R(plc_client_read_enable_status);

    R(plc_client_random_read);
    R(plc_client_random_write);

    R(plc_client_loopback_test);

    R(plc_client_get_last_error);
    R(plc_client_get_last_error_string);
    R(plc_client_set_timeout);
    R(plc_client_set_retry_count);

#undef R

    return true;
}

void sdkUnload()
{
    if (g_clientLib) {
        FreeLibrary(g_clientLib);
        g_clientLib = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Protocol detection
// ---------------------------------------------------------------------------

DetectedProtocol sdkDetectProtocol()
{
    const QString dir = exeDirectory();

    const bool hasBinary =
        QFileInfo::exists(QDir(dir).filePath("packet_maker.dll"));
    const bool hasAscii  =
        QFileInfo::exists(QDir(dir).filePath("ascii_protocol.dll"));

    if (hasBinary && hasAscii) return DetectedProtocol::Both;
    if (hasBinary)             return DetectedProtocol::Binary;
    if (hasAscii)              return DetectedProtocol::ASCII;
    return DetectedProtocol::None;
}
