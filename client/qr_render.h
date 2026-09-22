#ifndef WISP_QR_RENDER_H
#define WISP_QR_RENDER_H

#include <string>

namespace WispQR {
    // renders a clean block ascii frame displaying URL and PIN info
    void render_terminal_box(const std::string& pin, const std::string& url);
}

#endif // WISP_QR_RENDER_H