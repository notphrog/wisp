#include "qr_render.h"
#include <iostream>

namespace WispQR {
    void render_terminal_box(const std::string& pin, const std::string& url) {
        std::cout << "\n+------------------------------------------+" << std::endl;
        std::cout << "|              WISP SHARE PIN              |" << std::endl;
        std::cout << "|                                          |" << std::endl;
        std::cout << "|               [ " << pin << " ]                 |" << std::endl;
        std::cout << "|                                          |" << std::endl;
        std::cout << "|  URL: " << url << std::endl;
        std::cout << "+------------------------------------------+\n" << std::endl;
    }
}