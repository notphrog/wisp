#pragma once

#include "storage.h"
#include "ram_buffer.h"
#include <string>
#include <atomic>
#include <thread>

class HttpServer {
public:
    HttpServer(int port, StorageManager& storage, RamBuffer& ram);
    ~HttpServer();

    bool start();
    void stop();

private:
    void listen_loop();
    void handle_http_request(int client_socket, const std::string& raw_request);
    void send_response(int client_socket, int status_code, const std::string& content_type, const std::string& body);

    int server_port;
    int server_fd{-1};
    std::atomic<bool> is_running{false};
    std::thread accept_thread;

    StorageManager& storage_mgr;
    RamBuffer& ram_mgr;
};