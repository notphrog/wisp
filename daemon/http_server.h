#pragma once

#include "storage.h"
#include "ram_buffer.h"
#include <string>
#include <atomic>
#include <thread>

class HttpServer {
public:
    HttpServer(int port, StorageManager& storage, RamBuffer& ram, std::string web_root = "web");
    ~HttpServer();

    bool start();
    void stop();

private:
    void listen_loop();
    void handle_http_request(int client_socket, const std::string& raw_request);
    void send_response(int client_socket, int status_code, const std::string& content_type, const std::string& body);
    void send_file_response(int client_socket, const std::string& filesystem_path, const std::string& content_type, bool as_attachment, const std::string& download_name);

    bool serve_static_asset(int client_socket, const std::string& path);
    void handle_api_share(int client_socket, const std::string& pin);
    void handle_api_download(int client_socket, const std::string& pin, const std::string& file_id_str);

    int server_port;
    int server_fd{-1};
    std::atomic<bool> is_running{false};
    std::thread accept_thread;

    StorageManager& storage_mgr;
    RamBuffer& ram_mgr;
    std::string web_root;
};