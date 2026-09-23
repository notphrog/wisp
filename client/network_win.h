#ifndef WISP_NETWORK_WIN_H
#define WISP_NETWORK_WIN_H

#include <string>
#include <vector>
#include <cstdint>
#include "../common/protocol.h"
#include "scanner.h"

namespace WispNetUI {
    const std::string WINSOCK_INIT_ERR = "[wisp] failed to initialize windows socket system.";
    const std::string SOCKET_CREATE_ERR = "[wisp] failed to create tcp socket.";
    const std::string CONNECTION_ERR = "[wisp] could not connect to wisp daemon at ";
    const std::string TRANSFER_SUCCESS = "[wisp] payload successfully pushed to relay.";
    const std::string PIN_CONFIRM_ERR = "[wisp] warning: payload sent, but daemon did not confirm a PIN.";
}

class NetworkClient {
public:
    NetworkClient();
    ~NetworkClient();

    // requested_pin: "RAND" to let the daemon assign one, or an explicit
    // 4-character PIN (e.g. "9999" for admin mode). out_assigned_pin is
    // filled with whatever PIN the daemon actually confirmed - this is the
    // ONLY pin that should ever be shown to the user, since it can differ
    // from requested_pin (always does, for "RAND" requests).
    bool push_files(const std::string& host, uint16_t port, const std::string& requested_pin, const std::vector<FileItem>& files, std::string& out_assigned_pin);
    bool push_message(const std::string& host, uint16_t port, const std::string& requested_pin, const std::string& message, std::string& out_assigned_pin);

private:
    bool init_winsock();
    void cleanup_winsock();
    bool winsock_initialized;
};

#endif // WISP_NETWORK_WIN_H