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

std::string generate_random_pin() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9998);
    return std::to_string(dis(gen));
}

int main() {
    std::cout << WispAppUI::BANNER << std::endl;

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

            std::string pin = is_admin_mode ? "9999" : generate_random_pin();
            std::string url = "http://wisp.local/" + pin;

            WispQR::render_terminal_box(pin, url);
            net_client.push_files("127.0.0.1", 8080, pin, selected_files);
        }
        else if (choice == "2") {
            std::cout << WispAppUI::ENTER_MSG;
            std::string msg;
            std::getline(std::cin, msg);

            if (msg.empty()) {
                std::cout << "[wisp] message cannot be empty." << std::endl;
                continue;
            }

            std::string pin = is_admin_mode ? "9999" : generate_random_pin();
            std::string url = "http://wisp.local/" + pin;

            WispQR::render_terminal_box(pin, url);
            net_client.push_message("127.0.0.1", 8080, pin, msg);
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