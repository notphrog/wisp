#pragma once

#include "storage.h"
#include "ram_buffer.h"
#include <string>
#include <atomic>
#include <thread>

class SocketServer {
public:
    SocketServer(int port, StorageManager& storage, RamBuffer& ram);
    ~SocketServer();

    bool start();
    void stop();

private:
    void listen_loop();
    void handle_client(int client_socket);

    int server_port;
    int server_fd{-1};
    std::atomic<bool> is_running{false};
    std::thread accept_thread;

    StorageManager& storage_mgr;
    RamBuffer& ram_mgr;
};