#include "http_server.h"

#include <iostream>
#include <sstream>
#include <fstream>
#include <cstring>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cctype>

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

namespace {
    std::string json_escape(const std::string& in) {
        std::string out;
        out.reserve(in.size());
        for (char c : in) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                        out += buf;
                    } else {
                        out += c;
                    }
            }
        }
        return out;
    }

    std::string url_decode(const std::string& in) {
        std::string out;
        out.reserve(in.size());
        for (size_t i = 0; i < in.size(); ++i) {
            if (in[i] == '%' && i + 2 < in.size()) {
                int value = std::stoi(in.substr(i + 1, 2), nullptr, 16);
                out += static_cast<char>(value);
                i += 2;
            } else if (in[i] == '+') {
                out += ' ';
            } else {
                out += in[i];
            }
        }
        return out;
    }

    std::string content_type_for_path(const std::string& path) {
        if (path.size() >= 5 && path.compare(path.size() - 5, 5, ".html") == 0) return "text/html";
        if (path.size() >= 3 && path.compare(path.size() - 3, 3, ".js") == 0) return "application/javascript";
        if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".css") == 0) return "text/css";
        return "application/octet-stream";
    }

    // splits "/api/download/1234/2" into {"api","download","1234","2"}
    std::vector<std::string> split_path(const std::string& path) {
        std::vector<std::string> parts;
        std::stringstream ss(path);
        std::string part;
        while (std::getline(ss, part, '/')) {
            if (!part.empty()) parts.push_back(part);
        }
        return parts;
    }
}

HttpServer::HttpServer(int port, StorageManager& storage, RamBuffer& ram, std::string web_root_dir)
    : server_port(port), storage_mgr(storage), ram_mgr(ram), web_root(std::move(web_root_dir)) {}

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

        std::vector<char> buffer(4096);
        ssize_t bytes_read = recv(client_fd, buffer.data(), buffer.size() - 1, 0);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            handle_http_request(client_fd, std::string(buffer.data()));
        }

        close_socket_fd(client_fd);
#endif
    }
}

bool HttpServer::serve_static_asset(int client_socket, const std::string& path) {
    std::string relative = (path == "/" || path.empty()) ? "index.html" : path.substr(1);

    // only ever serve these three known files - no arbitrary path traversal
    if (relative != "index.html" && relative != "app.js" && relative != "style.css") {
        return false;
    }

    std::string full_path = web_root + "/" + relative;
    std::ifstream file(full_path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    std::ostringstream contents;
    contents << file.rdbuf();
    send_response(client_socket, 200, content_type_for_path(relative), contents.str());
    return true;
}

void HttpServer::handle_api_share(int client_socket, const std::string& pin) {
    // check RAM buffer for quick notes first
    auto note = ram_mgr.fetch_note(pin);
    if (note.has_value()) {
        std::string body = "{\"type\":\"text\",\"content\":\"" + json_escape(note.value()) + "\"}";
        send_response(client_socket, 200, "application/json", body);
        return;
    }

    // then check disk storage for file payloads
    SharePayload payload;
    if (storage_mgr.get_payload_info(pin, payload)) {
        std::ostringstream body;
        body << "{\"type\":\"files\",\"files\":[";
        for (size_t i = 0; i < payload.files.size(); ++i) {
            const auto& f = payload.files[i];
            if (i > 0) body << ",";
            body << "{\"id\":" << f.id
                 << ",\"name\":\"" << json_escape(f.filename) << "\""
                 << ",\"size\":" << f.size_bytes << "}";
        }
        body << "]}";
        send_response(client_socket, 200, "application/json", body.str());
        return;
    }

    send_response(client_socket, 404, "application/json", "{\"error\":\"PIN not found or share has expired.\"}");
}

void HttpServer::handle_api_download(int client_socket, const std::string& pin, const std::string& file_id_str) {
    int file_id;
    try {
        file_id = std::stoi(file_id_str);
    } catch (...) {
        send_response(client_socket, 400, "text/plain", "Bad file id");
        return;
    }

    StoredFileMeta meta;
    if (!storage_mgr.get_file_by_id(pin, file_id, meta)) {
        send_response(client_socket, 404, "text/plain", "File not found or share has expired.");
        return;
    }

    send_file_response(client_socket, meta.filesystem_path, "application/octet-stream", true, meta.filename);
}

void HttpServer::handle_http_request(int client_socket, const std::string& raw_request) {
    std::istringstream stream(raw_request);
    std::string method, path;
    stream >> method >> path;

    if (method != "GET") {
        send_response(client_socket, 405, "text/plain", "Method Not Allowed");
        return;
    }

    size_t query_pos = path.find('?');
    if (query_pos != std::string::npos) path = path.substr(0, query_pos);

    auto parts = split_path(path);

    // GET /api/share/:pin
    if (parts.size() == 3 && parts[0] == "api" && parts[1] == "share") {
        handle_api_share(client_socket, url_decode(parts[2]));
        return;
    }

    // GET /api/download/:pin/:id
    if (parts.size() == 4 && parts[0] == "api" && parts[1] == "download") {
        handle_api_download(client_socket, url_decode(parts[2]), parts[3]);
        return;
    }

    // known static assets: /, /app.js, /style.css
    if (serve_static_asset(client_socket, path)) {
        return;
    }

    // anything else (e.g. /1234) falls back to index.html - app.js reads the
    // PIN straight out of the URL path itself and calls the API from there
    if (serve_static_asset(client_socket, "/")) {
        return;
    }

    send_response(client_socket, 404, "text/plain", "Not found.");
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

void HttpServer::send_file_response(int client_socket, const std::string& filesystem_path, const std::string& content_type, bool as_attachment, const std::string& download_name) {
#ifndef _WIN32
    std::ifstream file(filesystem_path, std::ios::binary);
    if (!file.is_open()) {
        send_response(client_socket, 404, "text/plain", "File not found.");
        return;
    }

    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::ostringstream header;
    header << "HTTP/1.1 200 OK\r\n"
           << "Content-Type: " << content_type << "\r\n"
           << "Content-Length: " << size << "\r\n";
    if (as_attachment) {
        header << "Content-Disposition: attachment; filename=\"" << download_name << "\"\r\n";
    }
    header << "Connection: close\r\n\r\n";

    std::string header_str = header.str();
    send(client_socket, header_str.c_str(), header_str.length(), 0);

    std::vector<char> buffer(8192);
    while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0) {
        send(client_socket, buffer.data(), static_cast<int>(file.gcount()), 0);
    }
#endif
}