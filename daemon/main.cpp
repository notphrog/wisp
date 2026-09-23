#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#endif

#include "storage.h"
#include "ram_buffer.h"
#include "socket_server.h"
#include "http_server.h"

#include <iostream>
#include <thread>
#include <chrono>

int main() {
#ifdef _WIN32
    // Initialize Winsock for Windows local testing
    WSADATA wsaData;
    int wsa_err = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsa_err != 0) {
        std::cerr << "[error] WSAStartup failed with error: " << wsa_err << std::endl;
        return 1;
    }
#endif

    std::cout << "Starting Wisp Daemon..." << std::endl;

    // initialize storage managers - "wisp_data" is relative to the process's
    // working directory, which matches WorkingDirectory=/home/wisp/wisp in
    // systemd/wisp-relay.service, so this lands at /home/wisp/wisp/wisp_data
    StorageManager storage("wisp_data");
    RamBuffer ram;

    // start tcp socket ingestion server on port 8080 (for wisp-cli)
    SocketServer socket_server(8080, storage, ram);
    if (!socket_server.start()) {
        std::cerr << "[error] failed to start TCP socket server on port 8080" << std::endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    std::cout << "[wisp-daemon] TCP socket server listening on port 8080" << std::endl;

    // start web server on port 80 (for wisp.local web browser access) -
    // web_root defaults to "web", also relative to the working directory
    HttpServer http_server(80, storage, ram);
    if (!http_server.start()) {
        std::cerr << "[error] failed to start HTTP server on port 80" << std::endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    std::cout << "[wisp-daemon] HTTP server listening on port 80 (http://wisp.local)" << std::endl;

    std::cout << "[wisp-daemon] running. Press Ctrl+C to stop." << std::endl;

    // main service loop: runs periodic TTL cleanups every 15 minutes
    while (true) {
        std::this_thread::sleep_for(std::chrono::minutes(15));
        
        // enforce 48-hour disk cleanup and note expirations
        storage.enforce_ttl_cleanup();
        ram.purge_expired();
    }

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}