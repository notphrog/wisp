#include "socket_server.h"
#include "pin_generator.h"
#include "../common/protocol.h"

#include <iostream>
#include <cstring>
#include <vector>
#include <algorithm>

#if defined(_WIN32) || defined(_WIN64)
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #define close_socket_fd closesocket
#else
    #include <unistd.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #define close_socket_fd close
#endif

SocketServer::SocketServer(int port, StorageManager& storage, RamBuffer& ram)
    : server_port(port), storage_mgr(storage), ram_mgr(ram) {}

SocketServer::~SocketServer() {
    stop();
}

bool SocketServer::start() {
#ifndef _WIN32
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return false;

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(server_port);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        close_socket_fd(server_fd);
        server_fd = -1;
        return false;
    }

    if (listen(server_fd, 10) < 0) {
        close_socket_fd(server_fd);
        server_fd = -1;
        return false;
    }
#endif

    is_running = true;
    accept_thread = std::thread(&SocketServer::listen_loop, this);
    return true;
}

void SocketServer::stop() {
    if (is_running) {
        is_running = false;
        if (server_fd >= 0) {
            close_socket_fd(server_fd);
            server_fd = -1;
        }
        if (accept_thread.joinable()) {
            accept_thread.join();
        }
    }
}

void SocketServer::listen_loop() {
    while (is_running) {
#ifndef _WIN32
        sockaddr_in client_addr{};
        socklen_t addr_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
        
        if (client_fd < 0) {
            if (!is_running) break;
            continue;
        }

        std::thread(&SocketServer::handle_client, this, client_fd).detach();
#endif
    }
}

void SocketServer::handle_client(int client_socket) {
#ifndef _WIN32
    NetworkPacketHeader header{};
    ssize_t bytes_read = recv(client_socket, &header, sizeof(NetworkPacketHeader), 0);

    if (bytes_read != sizeof(NetworkPacketHeader)) {
        close_socket_fd(client_socket);
        return;
    }

    // validate magic header signature
    if (std::memcmp(header.magic, PROTOCOL_MAGIC, 4) != 0) {
        close_socket_fd(client_socket);
        return;
    }

    // handle text note payload
    if (header.command == CMD_PUSH_MSG) {
        std::vector<char> buffer(header.payload_len);
        ssize_t total_received = 0;

        while (total_received < static_cast<ssize_t>(header.payload_len)) {
            ssize_t chunk = recv(client_socket, buffer.data() + total_received, header.payload_len - total_received, 0);
            if (chunk <= 0) break;
            total_received += chunk;
        }

        if (total_received == static_cast<ssize_t>(header.payload_len)) {
            std::string note_text(buffer.begin(), buffer.end());
            std::string assigned_pin = PinGenerator::generate_unique_pin(storage_mgr, ram_mgr);
            ram_mgr.store_note(assigned_pin, note_text);

            send(client_socket, assigned_pin.c_str(), assigned_pin.length(), 0);
        }
    }
    // handle binary file payload stream
    else if (header.command == CMD_PUSH_FILE) {
        std::string assigned_pin = PinGenerator::generate_unique_pin(storage_mgr, ram_mgr);
        std::vector<char> chunk_buf(4096);
        uint64_t remaining_bytes = header.payload_len;

        while (remaining_bytes > 0) {
            size_t to_read = std::min(remaining_bytes, static_cast<uint64_t>(chunk_buf.size()));
            ssize_t chunk = recv(client_socket, chunk_buf.data(), to_read, 0);
            if (chunk <= 0) break;

            storage_mgr.save_file_payload(assigned_pin, "incoming_payload.bin", chunk_buf.data(), chunk);
            remaining_bytes -= chunk;
        }

        send(client_socket, assigned_pin.c_str(), assigned_pin.length(), 0);
    }

    close_socket_fd(client_socket);
#endif
}