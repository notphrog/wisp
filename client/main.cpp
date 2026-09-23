#include <iostream>
#include <string>
#include <random>
#include <algorithm>
#include "scanner.h"
#include "network_win.h"
#include "qr_render.h"
#include "../common/utils.h"

namespace WispAppUI {
    const std::string BANNER = 
        "========================================\n"
        "             W I S P  v1.0              \n"
        "      zero-knowledge local drop         \n"
        "========================================";
    const std::string HOST_PROMPT = "enter wisp-daemon IP address (e.g. 192.168.1.146): ";
    const std::string MENU_PROMPT = 
        "\n[1] share a folder or file\n"
        "[2] send quick text note\n"
        "[3] exit\n"
        "select option: ";
    const std::string ENTER_PATH = "enter file or folder path: ";
    const std::string ENTER_MSG = "enter text note to drop: ";
    const std::string INVALID_OPTION = "[wisp] invalid option. please enter 1, 2, or 3.";
}

constexpr const char* ADMIN_SECRET_PASSPHRASE = "wisp-admin-auth";
constexpr uint16_t WISP_DAEMON_PORT = 8080;

std::string prompt_for_daemon_host() {
    std::string host;
    while (host.empty()) {
        std::cout << WispAppUI::HOST_PROMPT;
        std::getline(std::cin, host);

        host.erase(0, host.find_first_not_of(" \t\r\n"));
        host.erase(host.find_last_not_of(" \t\r\n") + 1);

        if (host.empty()) {
            std::cout << "[wisp] IP address cannot be empty." << std::endl;
        }
    }
    return host;
}

int main() {
    std::cout << WispAppUI::BANNER << std::endl;

    // ask once at startup - every device running wisp-cli points at the same
    // always-on daemon on the Pi, so there's nothing to hardcode per-machine
    std::string daemon_host = prompt_for_daemon_host();
    std::cout << "[wisp] using wisp-daemon at " << daemon_host << ":" << WISP_DAEMON_PORT << std::endl;

    DirectoryScanner scanner;
    NetworkClient net_client;
    bool is_admin_mode = false;

    while (true) {
        if (is_admin_mode) {
            std::cout << "\n*** ADMIN PRIVILEGES ACTIVE (Channel 9999) ***";
        }

        std::cout << WispAppUI::MENU_PROMPT;
        std::string choice;
        std::getline(std::cin, choice);

        choice.erase(0, choice.find_first_not_of(" \t\r\n"));
        choice.erase(choice.find_last_not_of(" \t\r\n") + 1);

        if (choice == "1") {
            std::cout << WispAppUI::ENTER_PATH;
            std::string path;
            std::getline(std::cin, path);

            ScanResult scan = scanner.scan_directory(path);
            if (scan.items.empty() || scan.exceeds_limit) continue;

            std::cout << "\nindexed files:" << std::endl;
            for (const auto& item : scan.items) {
                std::cout << "  [" << item.id << "] " << item.name << " (" << WispUtils::format_bytes(item.size_bytes) << ")" << std::endl;
            }

            std::cout << "\nenter file numbers to include (e.g., '1 2', or 'all'): ";
            std::string selection_input;
            std::getline(std::cin, selection_input);

            bool valid_selection = false;
            std::vector<FileItem> selected_files = scanner.filter_selection(scan, selection_input, valid_selection);

            if (!valid_selection || selected_files.empty()) continue;

            std::string requested_pin = is_admin_mode ? "9999" : "RAND";
            std::string assigned_pin;

            bool ok = net_client.push_files(daemon_host, WISP_DAEMON_PORT, requested_pin, selected_files, assigned_pin);
            if (!ok || assigned_pin.empty()) {
                std::cout << "[wisp] push failed - no PIN confirmed by daemon." << std::endl;
                continue;
            }

            std::string url = "http://wisp.local/" + assigned_pin;
            WispQR::render_terminal_box(assigned_pin, url);
        }
        else if (choice == "2") {
            std::cout << WispAppUI::ENTER_MSG;
            std::string msg;
            std::getline(std::cin, msg);

            if (msg.empty()) {
                std::cout << "[wisp] message cannot be empty." << std::endl;
                continue;
            }

            std::string requested_pin = is_admin_mode ? "9999" : "RAND";
            std::string assigned_pin;

            bool ok = net_client.push_message(daemon_host, WISP_DAEMON_PORT, requested_pin, msg, assigned_pin);
            if (!ok || assigned_pin.empty()) {
                std::cout << "[wisp] push failed - no PIN confirmed by daemon." << std::endl;
                continue;
            }

            std::string url = "http://wisp.local/" + assigned_pin;
            WispQR::render_terminal_box(assigned_pin, url);
        }
        else if (choice == "0") {
            if (is_admin_mode) {
                std::cout << "[wisp] admin mode is already active." << std::endl;
            } else {
                while (true) {
                    std::cout << "enter admin passphrase (or 'cancel'): ";
                    std::string passphrase;
                    std::getline(std::cin, passphrase);

                    // Strip any whitespace or trailing carriage returns (\r) from Windows terminal
                    passphrase.erase(0, passphrase.find_first_not_of(" \t\r\n"));
                    passphrase.erase(passphrase.find_last_not_of(" \t\r\n") + 1);

                    if (passphrase == ADMIN_SECRET_PASSPHRASE) {
                        is_admin_mode = true;
                        std::cout << "[wisp] success! unlocked channel 9999 posting rights." << std::endl;
                        break;
                    } 
                    else if (passphrase == "cancel") {
                        std::cout << "[wisp] cancelled passphrase entry." << std::endl;
                        break;
                    } 
                    else {
                        std::cout << "[wisp] error: invalid passphrase. try again." << std::endl;
                    }
                }
            }
        }
        else if (choice == "3" || choice == "exit") {
            std::cout << "[wisp] shutting down." << std::endl;
            break;
        }
        else {
            std::cout << WispAppUI::INVALID_OPTION << std::endl;
        }
    }

    return 0;
}