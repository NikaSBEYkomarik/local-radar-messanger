// Комментарий к строки.
#pragma once

// Комментарий к строки.
#include "win_net.hpp"

// Комментарий к строки.
#include <cstdint>
// Комментарий к строки.
#include <string>

// Комментарий к строки.
struct SendResult {
    // Комментарий к строки.
    bool delivered = false;
    // Комментарий к строки.
    std::string reason;
// Комментарий к строки.
};

// Комментарий к строки.
class TcpClient {
// Комментарий к строки.
public:
    // Комментарий к строки.
    TcpClient() = default;
    // Комментарий к строки.
    ~TcpClient();

    // Комментарий к строки.
    TcpClient(const TcpClient&) = delete;
    // Комментарий к строки.
    TcpClient& operator=(const TcpClient&) = delete;
    // Комментарий к строки.
    TcpClient(TcpClient&&) = delete;
    // Комментарий к строки.
    TcpClient& operator=(TcpClient&&) = delete;

    // Комментарий к строки.
    SendResult send_message(const std::string& ip,
                            // Комментарий к строки.
                            std::uint16_t port,
                            // Комментарий к строки.
                            const std::string& packet_data,
                            // Комментарий к строки.
                            int timeout_ms = 3000);
    // Комментарий к строки.
    void close() noexcept;

// Комментарий к строки.
private:
    // Комментарий к строки.
    SOCKET sock_ = INVALID_SOCKET;
// Комментарий к строки.
};
