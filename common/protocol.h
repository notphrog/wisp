#ifndef WISP_PROTOCOL_H
#define WISP_PROTOCOL_H

#include <cstdint>

#pragma pack(push, 1)

struct NetworkPacketHeader {
    char     magic[4];       // must be {'W', 'I', 'S', 'P'}
    uint16_t version;        // v1.0 = 0x0100
    uint8_t  command;        // command code enum
    char     pin[4];         // 4-character PIN array
    uint64_t payload_len;    // payload size in bytes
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

#endif // WISP_PROTOCOL_H