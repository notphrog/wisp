#include "network_win.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>

#pragma comment(lib, "ws2_32.lib")

NetworkClient::NetworkClient() : winsock_initialized(false) {
    winsock_initialized = init_winsock();
}

NetworkClient::~NetworkClient() {
    cleanup_winsock();
}

bool NetworkClient::init_winsock() {
    WSADATA wsa_data;
    int res = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (res != 0) {
        std::cout << WispNetUI::WINSOCK_INIT_ERR << std::endl;
        return false;
    }
    return true;
}

void NetworkClient::cleanup_winsock() {
    if (winsock_initialized) {
        WSACleanup();
        winsock_initialized = false;
    }
}

bool NetworkClient::push_files(const std::string& host, uint16_t port, const std::string& pin, const std::vector<FileItem>& files) {
    if (!winsock_initialized) return false;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cout << WispNetUI::SOCKET_CREATE_ERR << std::endl;
        return false;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr);

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cout << WispNetUI::CONNECTION_ERR << host << ":" << port << std::endl;
        closesocket(sock);
        return false;
    }

    // manifest = file_count + (name_len, name, size) per file - see protocol.h
    uint32_t file_count = static_cast<uint32_t>(files.size());
    uint64_t manifest_size = sizeof(file_count);
    for (const auto& file : files) {
        manifest_size += sizeof(uint32_t) + file.name.size() + sizeof(uint64_t);
    }

    uint64_t total_file_bytes = 0;
    for (const auto& file : files) {
        total_file_bytes += file.size_bytes;
    }

    NetworkPacketHeader header{};
    std::copy(PROTOCOL_MAGIC, PROTOCOL_MAGIC + 4, header.magic);
    header.version = WISP_VERSION_1_0;
    header.command = CMD_PUSH_FILE;
    std::copy(pin.begin(), pin.begin() + 4, header.pin);
    header.payload_len = manifest_size + total_file_bytes;

    send(sock, reinterpret_cast<const char*>(&header), sizeof(header), 0);

    // send the manifest
    send(sock, reinterpret_cast<const char*>(&file_count), sizeof(file_count), 0);
    for (const auto& file : files) {
        uint32_t name_len = static_cast<uint32_t>(file.name.size());
        send(sock, reinterpret_cast<const char*>(&name_len), sizeof(name_len), 0);
        send(sock, file.name.data(), static_cast<int>(name_len), 0);
        uint64_t size64 = file.size_bytes;
        send(sock, reinterpret_cast<const char*>(&size64), sizeof(size64), 0);
    }

    // then stream each file's raw bytes, back to back, in manifest order
    char buffer[8192];
    for (const auto& file : files) {
        std::ifstream input_file(file.full_path, std::ios::binary);
        while (input_file.read(buffer, sizeof(buffer)) || input_file.gcount() > 0) {
            send(sock, buffer, static_cast<int>(input_file.gcount()), 0);
        }
    }

    closesocket(sock);
    std::cout << WispNetUI::TRANSFER_SUCCESS << std::endl;
    return true;
}

bool NetworkClient::push_message(const std::string& host, uint16_t port, const std::string& pin, const std::string& message) {
    if (!winsock_initialized) return false;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cout << WispNetUI::SOCKET_CREATE_ERR << std::endl;
        return false;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr);

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cout << WispNetUI::CONNECTION_ERR << host << ":" << port << std::endl;
        closesocket(sock);
        return false;
    }

    NetworkPacketHeader header{};
    std::copy(PROTOCOL_MAGIC, PROTOCOL_MAGIC + 4, header.magic);
    header.version = WISP_VERSION_1_0;
    header.command = CMD_PUSH_MSG;
    std::copy(pin.begin(), pin.begin() + 4, header.pin);
    header.payload_len = message.size();

    send(sock, reinterpret_cast<const char*>(&header), sizeof(header), 0);
    send(sock, message.c_str(), static_cast<int>(message.size()), 0);

    closesocket(sock);
    std::cout << WispNetUI::TRANSFER_SUCCESS << std::endl;
    return true;
}