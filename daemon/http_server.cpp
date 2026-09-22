#include "http_server.h"
#include "pin_generator.h"

#include <iostream>
#include <sstream>
#include <cstring>
#include <vector>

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

HttpServer::HttpServer(int port, StorageManager& storage, RamBuffer& ram)
    : server_port(port), storage_mgr(storage), ram_mgr(ram) {}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::start() {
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
    accept_thread = std::thread(&HttpServer::listen_loop, this);
    return true;
}

void HttpServer::stop() {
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

void HttpServer::listen_loop() {
    while (is_running) {
#ifndef _WIN32
        sockaddr_in client_addr{};
        socklen_t addr_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
        
        if (client_fd < 0) {
            if (!is_running) break;
            continue;
        }

        std::vector<char> buffer(2048);
        ssize_t bytes_read = recv(client_fd, buffer.data(), buffer.size() - 1, 0);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            handle_http_request(client_fd, std::string(buffer.data()));
        }

        close_socket_fd(client_fd);
#endif
    }
}

void HttpServer::handle_http_request(int client_socket, const std::string& raw_request) {
    std::istringstream stream(raw_request);
    std::string method, path;
    stream >> method >> path;

    if (method != "GET") {
        send_response(client_socket, 405, "text/plain", "Method Not Allowed");
        return;
    }

    // strip leading slash from URL path
    std::string pin = (path.length() > 1) ? path.substr(1) : "";

    if (pin.empty()) {
        send_response(client_socket, 200, "text/html", "<h1>Wisp Local Drop</h1><p>Enter a 4-digit PIN in the URL.</p>");
        return;
    }

    // route functional channels
    if (PinGenerator::is_community_board(pin)) {
        send_response(client_socket, 200, "text/plain", "[Community Board 0000]\nWelcome to the public board!");
        return;
    }

    if (PinGenerator::is_announcement_channel(pin)) {
        send_response(client_socket, 200, "text/plain", "[Announcements 9999]\nNo active system announcements.");
        return;
    }

    // check RAM buffer for quick notes
    auto note = ram_mgr.fetch_note(pin);
    if (note.has_value()) {
        send_response(client_socket, 200, "text/plain", note.value());
        return;
    }

    // check disk storage for file payloads
    SharePayload payload;
    if (storage_mgr.get_payload_info(pin, payload)) {
        std::string html = "<h1>Wisp Share [" + pin + "]</h1><ul>";
        for (const auto& file : payload.files) {
            html += "<li>" + file.filename + " (" + std::to_string(file.size_bytes) + " bytes)</li>";
        }
        html += "</ul>";
        send_response(client_socket, 200, "text/html", html);
        return;
    }

    // PIN missing or expired
    send_response(client_socket, 404, "text/plain", "PIN not found or share has expired.");
}

void HttpServer::send_response(int client_socket, int status_code, const std::string& content_type, const std::string& body) {
#ifndef _WIN32
    std::ostringstream response;
    response << "HTTP/1.1 " << status_code << " OK\r\n"
             << "Content-Type: " << content_type << "\r\n"
             << "Content-Length: " << body.length() << "\r\n"
             << "Connection: close\r\n\r\n"
             << body;

    std::string resp_str = response.str();
    send(client_socket, resp_str.c_str(), resp_str.length(), 0);
#endif
}