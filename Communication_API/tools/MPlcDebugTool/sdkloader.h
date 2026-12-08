#ifndef SDKLOADER_H
#define SDKLOADER_H

#include <QString>
/* Compiled once as Binary; the protocol DLL is chosen at run time. */
#include "plc_client_binary.h"

// ---------------------------------------------------------------------------
// Function pointer table — populated by sdkLoad()
// ---------------------------------------------------------------------------

extern PlcClient* (*sdk_plc_client_create)();
extern void       (*sdk_plc_client_destroy)(PlcClient*);
extern int        (*sdk_plc_client_connect)(PlcClient*, const ConnectionParams*);
extern int        (*sdk_plc_client_connect_ex)(PlcClient*, const ExtendedConnectionParams*);
extern void       (*sdk_plc_client_disconnect)(PlcClient*);
extern int        (*sdk_plc_client_is_connected)(PlcClient*);

extern int        (*sdk_plc_client_read_register_ex)(PlcClient*, uint32_t, uint16_t, uint16_t*);
extern int        (*sdk_plc_client_write_register_ex)(PlcClient*, uint32_t, uint16_t, uint16_t);
extern int        (*sdk_plc_client_read_register_32)(PlcClient*, uint32_t, uint16_t, uint32_t*);
extern int        (*sdk_plc_client_write_register_32)(PlcClient*, uint32_t, uint16_t, uint32_t);
extern int        (*sdk_plc_client_read_registers_ex)(PlcClient*, uint32_t, uint16_t, uint16_t, uint16_t*);
extern int        (*sdk_plc_client_write_registers_ex)(PlcClient*, uint32_t, uint16_t, uint16_t, const uint16_t*);

extern int        (*sdk_plc_client_read_discrete_single)(PlcClient*, uint8_t, uint16_t, uint8_t*);
extern int        (*sdk_plc_client_write_discrete_single)(PlcClient*, uint8_t, uint16_t, uint8_t);
extern int        (*sdk_plc_client_read_discrete_batch)(PlcClient*, uint8_t, uint16_t, uint16_t, uint8_t*);
extern int        (*sdk_plc_client_write_discrete_batch)(PlcClient*, uint8_t, uint16_t, uint16_t, const uint8_t*);

extern int        (*sdk_plc_client_read_string)(PlcClient*, const char*, uint32_t*);
extern int        (*sdk_plc_client_write_string)(PlcClient*, const char*, uint32_t);
extern int        (*sdk_plc_client_read_typed)(PlcClient*, const char*, DataType, void*);
extern int        (*sdk_plc_client_write_typed)(PlcClient*, const char*, DataType, const void*);
extern int        (*sdk_plc_client_read_multiple_string)(PlcClient*, const char**, int, uint32_t*);
extern int        (*sdk_plc_client_write_multiple_string)(PlcClient*, const char**, const uint32_t*, int);

extern int        (*sdk_plc_client_get_system_status)(PlcClient*, PlcSystemStatus*);
extern int        (*sdk_plc_client_set_run_stop)(PlcClient*, uint8_t);
extern int        (*sdk_plc_client_control_discrete)(PlcClient*, uint8_t, uint16_t, uint8_t);
extern int        (*sdk_plc_client_read_enable_status)(PlcClient*, uint8_t, uint16_t, uint16_t, uint8_t*);

extern int        (*sdk_plc_client_random_read)(PlcClient*, const RandomReadItem*, uint16_t, RandomReadResult*);
extern int        (*sdk_plc_client_random_write)(PlcClient*, const RandomWriteItem*, uint16_t);

extern int        (*sdk_plc_client_loopback_test)(PlcClient*, const uint8_t*, size_t, uint8_t*, size_t*);

extern int         (*sdk_plc_client_get_last_error)(PlcClient*);
extern const char* (*sdk_plc_client_get_last_error_string)(PlcClient*);
extern void        (*sdk_plc_client_set_timeout)(PlcClient*, int);
extern void        (*sdk_plc_client_set_retry_count)(PlcClient*, int);

// ---------------------------------------------------------------------------
// Loader
// ---------------------------------------------------------------------------
bool sdkLoad(QString* errorMsg);

// Releases client_lib.dll (called once at shutdown).
void sdkUnload();

// ---------------------------------------------------------------------------
// Protocol probing
// ---------------------------------------------------------------------------
enum class DetectedProtocol {
    None,
    Binary,
    ASCII,
    Both
};

DetectedProtocol sdkDetectProtocol();

// ---------------------------------------------------------------------------
// Convenience macros — so mainwindow.cpp code reads exactly like before
// ---------------------------------------------------------------------------

#define plc_client_create              (sdk_plc_client_create)
#define plc_client_destroy             (sdk_plc_client_destroy)
#define plc_client_connect             (sdk_plc_client_connect)
#define plc_client_connect_ex          (sdk_plc_client_connect_ex)
#define plc_client_disconnect          (sdk_plc_client_disconnect)
#define plc_client_is_connected        (sdk_plc_client_is_connected)

#define plc_client_read_register_ex    (sdk_plc_client_read_register_ex)
#define plc_client_write_register_ex   (sdk_plc_client_write_register_ex)
#define plc_client_read_register_32    (sdk_plc_client_read_register_32)
#define plc_client_write_register_32   (sdk_plc_client_write_register_32)
#define plc_client_read_registers_ex   (sdk_plc_client_read_registers_ex)
#define plc_client_write_registers_ex  (sdk_plc_client_write_registers_ex)

#define plc_client_read_discrete_single  (sdk_plc_client_read_discrete_single)
#define plc_client_write_discrete_single (sdk_plc_client_write_discrete_single)
#define plc_client_read_discrete_batch   (sdk_plc_client_read_discrete_batch)
#define plc_client_write_discrete_batch  (sdk_plc_client_write_discrete_batch)

#define plc_client_read_string           (sdk_plc_client_read_string)
#define plc_client_write_string          (sdk_plc_client_write_string)
#define plc_client_read_typed            (sdk_plc_client_read_typed)
#define plc_client_write_typed           (sdk_plc_client_write_typed)
#define plc_client_read_multiple_string  (sdk_plc_client_read_multiple_string)
#define plc_client_write_multiple_string (sdk_plc_client_write_multiple_string)

#define plc_client_get_system_status   (sdk_plc_client_get_system_status)
#define plc_client_set_run_stop        (sdk_plc_client_set_run_stop)
#define plc_client_control_discrete    (sdk_plc_client_control_discrete)
#define plc_client_read_enable_status  (sdk_plc_client_read_enable_status)

#define plc_client_random_read         (sdk_plc_client_random_read)
#define plc_client_random_write        (sdk_plc_client_random_write)

#define plc_client_loopback_test       (sdk_plc_client_loopback_test)

#define plc_client_get_last_error         (sdk_plc_client_get_last_error)
#define plc_client_get_last_error_string  (sdk_plc_client_get_last_error_string)
#define plc_client_set_timeout            (sdk_plc_client_set_timeout)
#define plc_client_set_retry_count        (sdk_plc_client_set_retry_count)

#endif // SDKLOADER_H
