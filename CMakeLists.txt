cmake_minimum_required(VERSION 3.15)
project(Wisp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# put every built executable straight into build/, so it lines up with
# ExecStart=/home/pi/wisp/build/wisp-daemon in systemd/wisp-relay.service
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# wisp-daemon is POSIX-only (all its actual socket logic is in #ifndef _WIN32)
# and only ever runs on the Pi, so don't even try to build it on Windows -
# doing so previously failed at link time (WSAStartup undefined, since the
# #pragma comment(lib, "ws2_32.lib") in daemon/main.cpp is MSVC-only and
# MinGW/g++ silently ignores it).
if (NOT WIN32)
    add_subdirectory(daemon)
endif()

# wisp-cli only builds on Windows for now - network_win.cpp is Winsock-only.
# a POSIX network_posix.cpp + its own guarded target can be added later if
# you ever want the CLI to run from Linux/Mac too.
if (WIN32)
    add_executable(wisp-cli
        client/main.cpp
        client/network_win.cpp
        client/qr_render.cpp
        client/scanner.cpp
    )
    target_include_directories(wisp-cli PRIVATE client common)
    target_link_libraries(wisp-cli PRIVATE ws2_32)
endif()
