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
}

class NetworkClient {
public:
    NetworkClient();
    ~NetworkClient();

    bool push_files(const std::string& host, uint16_t port, const std::string& pin, const std::vector<FileItem>& files);
    bool push_message(const std::string& host, uint16_t port, const std::string& pin, const std::string& message);

private:
    bool init_winsock();
    void cleanup_winsock();
    bool winsock_initialized;
};

#endif // WISP_NETWORK_WIN_H