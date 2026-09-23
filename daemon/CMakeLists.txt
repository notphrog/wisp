add_executable(wisp-daemon
    main.cpp
    http_server.cpp
    socket_server.cpp
    storage.cpp
    ram_buffer.cpp
)

target_include_directories(wisp-daemon PRIVATE . ..)

find_package(Threads REQUIRED)
target_link_libraries(wisp-daemon PRIVATE Threads::Threads)

# Note: on Raspberry Pi OS Bookworm (gcc 12) std::filesystem needs no extra
# link flag. If you're on an older Pi OS / gcc < 9, you may need to add:
#   target_link_libraries(wisp-daemon PRIVATE stdc++fs)