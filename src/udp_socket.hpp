// Комментарий к строки.
#pragma once

// Комментарий к строки.
#include "win_net.hpp"

// Комментарий к строки.
#include <cstddef>
// Комментарий к строки.
#include <cstdint>
// Комментарий к строки.
#include <string>

// Комментарий к строки.
class UdpSocket {
// Комментарий к строки.
public:
    // Комментарий к строки.
    enum class RecvResult {
        // Комментарий к строки.
        Ok,
        // Комментарий к строки.
        Timeout,
        // Комментарий к строки.
        TooLarge,
        // Комментарий к строки.
        Error
    // Комментарий к строки.
    };

    // Комментарий к строки.
    UdpSocket() = default;
    // Комментарий к строки.
    ~UdpSocket();

    // Комментарий к строки.
    UdpSocket(const UdpSocket&) = delete;
    // Комментарий к строки.
    UdpSocket& operator=(const UdpSocket&) = delete;
    // Комментарий к строки.
    UdpSocket(UdpSocket&&) = delete;
    // Комментарий к строки.
    UdpSocket& operator=(UdpSocket&&) = delete;

    // Комментарий к строки.
    bool open_broadcaster();
    // Комментарий к строки.
    bool open_listener(std::uint16_t port, int recv_timeout_ms = 500);
    // Комментарий к строки.
    void close() noexcept;

    // Комментарий к строки.
    bool send_to(const std::string& ip, std::uint16_t port, const std::string& data) const;
    // Комментарий к строки.
    RecvResult recv_from(std::string& out_data, std::string& out_ip, std::size_t max_bytes) const;

// Комментарий к строки.
private:
    // Комментарий к строки.
    SOCKET sock_ = INVALID_SOCKET;
// Комментарий к строки.
};
