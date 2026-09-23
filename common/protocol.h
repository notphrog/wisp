#ifndef WISP_PROTOCOL_H
#define WISP_PROTOCOL_H

#include <cstdint>

#pragma pack(push, 1)

struct NetworkPacketHeader {
    char     magic[4];       // must be {'W', 'I', 'S', 'P'}
    uint16_t version;        // v1.0 = 0x0100
    uint8_t  command;        // command code enum
    char     pin[4];         // 4-character PIN array
    uint64_t payload_len;    // total payload size in bytes (manifest + data, for CMD_PUSH_FILE)
};

#pragma pack(pop)

enum CommandCode : uint8_t {
    CMD_PUSH_FILE    = 0x01,
    CMD_PUSH_MSG     = 0x02,
    CMD_FETCH_INFO   = 0x03,
    CMD_FETCH_STREAM = 0x04,
    CMD_PING_PIN     = 0x05,
    CMD_VERSION_ERR  = 0xFF
};

constexpr char PROTOCOL_MAGIC[4] = {'W', 'I', 'S', 'P'};
constexpr uint16_t WISP_VERSION_1_0 = 0x0100;

// ---------------------------------------------------------------------------
// header.pin semantics for CMD_PUSH_FILE / CMD_PUSH_MSG:
//   - "RAND" (literally those 4 characters) means "assign me a random,
//     non-colliding PIN" - the daemon picks one and echoes it back.
//   - any other 4-character value (e.g. "9999" for admin mode, or a
//     user-chosen custom PIN) is used LITERALLY as the PIN - no collision
//     check, since reserved/custom channels are meant to be requested and
//     reused on purpose.
// In both cases, after the payload is fully received, the daemon replies
// on the same socket with the ACTUAL assigned PIN as a raw string (no
// framing) - the client must read this and display it, never the PIN it
// originally requested, since those can differ.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// CMD_PUSH_FILE payload layout (everything below is sent AFTER the header;
// header.payload_len == the total byte count of all of it, manifest included):
//
//   uint32_t file_count
//   repeated file_count times:
//       uint32_t name_len
//       char     name[name_len]      // NOT null-terminated
//       uint64_t file_size
//   ... immediately followed by the raw bytes of file[0], then file[1], ...
//       (each file's byte count == its file_size from the manifest above)
//
// This lets one TCP push carry any number of files while preserving their
// original names. All integers are sent in host byte order - fine for now
// since this is LAN-only between known architectures; revisit with
// htons/ntohs-style conversion if that ever changes.
// ---------------------------------------------------------------------------

#endif // WISP_PROTOCOL_H