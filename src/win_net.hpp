// Комментарий к строки.
#pragma once

// Комментарий к строки.
#ifndef WIN32_LEAN_AND_MEAN
    // Комментарий к строки.
    #define WIN32_LEAN_AND_MEAN
// Комментарий к строки.
#endif
// Комментарий к строки.
#ifndef NOMINMAX
    // Комментарий к строки.
    #define NOMINMAX
// Комментарий к строки.
#endif

// Комментарий к строки.
#include <WinSock2.h>
// Комментарий к строки.
#include <WS2tcpip.h>
// Комментарий к строки.
#include <Windows.h>

// Комментарий к строки.
#include <iostream>

// Комментарий к строки.
#pragma comment(lib, "Ws2_32.lib")

// Комментарий к строки.
namespace net {

// Комментарий к строки.
inline void init_console_utf8() noexcept {
    // Комментарий к строки.
    ::SetConsoleCP(CP_UTF8);
    // Комментарий к строки.
    ::SetConsoleOutputCP(CP_UTF8);
// Комментарий к строки.
}

// Комментарий к строки.
class WsaSession {
// Комментарий к строки.
public:
    // Комментарий к строки.
    WsaSession() noexcept {
        // Комментарий к строки.
        ::SecureZeroMemory(&ws_data_, sizeof(ws_data_));
        // Комментарий к строки.
        const int res = ::WSAStartup(MAKEWORD(2, 2), &ws_data_);
        // Комментарий к строки.
        if (res != 0) {
            // Комментарий к строки.
            std::cerr << "Ошибка WSAStartup: " << res << '\n';
            return;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        initialized_ = true;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    ~WsaSession() {
        // Комментарий к строки.
        if (initialized_) {
            // Комментарий к строки.
            ::WSACleanup();
        // Комментарий к строки.
        }
    // Комментарий к строки.
    }

    // Комментарий к строки.
    WsaSession(const WsaSession&) = delete;
    // Комментарий к строки.
    WsaSession& operator=(const WsaSession&) = delete;
    // Комментарий к строки.
    WsaSession(WsaSession&&) = delete;
    // Комментарий к строки.
    WsaSession& operator=(WsaSession&&) = delete;

    // Комментарий к строки.
    bool is_ok() const noexcept {
        return initialized_;
    // Комментарий к строки.
    }

// Комментарий к строки.
private:
    // Комментарий к строки.
    WSADATA ws_data_{};
    // Комментарий к строки.
    bool initialized_ = false;
// Комментарий к строки.
};

// Комментарий к строки.
}
