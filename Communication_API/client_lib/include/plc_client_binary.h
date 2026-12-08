#ifndef PLC_CLIENT_BINARY_H
#define PLC_CLIENT_BINARY_H

/* ============================================================================
 * FATEK PLC client library - Binary protocol (M series)
 *
 * Include this header instead of plc_client.h when building against the
 * Binary protocol stack (packet_maker). It pulls in the protocol-neutral API
 * and then adds the Binary-specific pieces.
 *
 * The ASCII counterpart is plc_client_ascii.h. A translation unit includes
 * exactly one of them; the two are never combined in a single build.
 * ========================================================================== */

#include "plc_client.h"

/* Build identity. Kept here (not in plc_client.h) so the neutral header stays
 * free of protocol-specific definitions. */
#define FATEK_BUILD_NAME "Binary (M Series)"
#define FATEK_BUILD_ID   0

/* Binary command codes (CMD_*), CRC helpers and fatek_error_string(). */
#include "fatek_protocol.h"

#endif /* PLC_CLIENT_BINARY_H */
