cmake_minimum_required(VERSION 3.15)
project(wisp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# include directories
include_directories(common client daemon)

# build CLI executable (client)
add_executable(wisp-cli
    client/main.cpp
    client/scanner.cpp
    client/network_win.cpp
    client/qr_render.cpp
)

# build daemon executable (server)
add_executable(wisp-daemon
    daemon/main.cpp
    daemon/storage.cpp
    daemon/ram_buffer.cpp
    daemon/socket_server.cpp
    daemon/http_server.cpp
)

# link winsock if compiling on windows
if(WIN32)
    target_link_libraries(wisp-cli ws2_32)
    target_link_libraries(wisp-daemon ws2_32)
endif()