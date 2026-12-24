// Комментарий к строки.
#pragma once

// Комментарий к строки.
#include "win_net.hpp"

// Комментарий к строки.
#include <atomic>
// Комментарий к строки.
#include <cstdint>
// Комментарий к строки.
#include <mutex>
// Комментарий к строки.
#include <string>

// Комментарий к строки.
class TcpServer {
// Комментарий к строки.
public:
    // Комментарий к строки.
    TcpServer(std::string my_id, std::string my_nick, std::mutex& cout_mutex);
    // Комментарий к строки.
    ~TcpServer();

    // Комментарий к строки.
    TcpServer(const TcpServer&) = delete;
    // Комментарий к строки.
    TcpServer& operator=(const TcpServer&) = delete;
    // Комментарий к строки.
    TcpServer(TcpServer&&) = delete;
    // Комментарий к строки.
    TcpServer& operator=(TcpServer&&) = delete;

    // Комментарий к строки.
    bool start(std::uint16_t port);
    // Комментарий к строки.
    void run(const std::atomic<bool>& stop);
    // Комментарий к строки.
    void close() noexcept;

// Комментарий к строки.
private:
    // Комментарий к строки.
    void handle_client(SOCKET client_sock, const std::string& client_ip);

    // Комментарий к строки.
    SOCKET listen_sock_ = INVALID_SOCKET;
    // Комментарий к строки.
    std::string my_id_;
    // Комментарий к строки.
    std::string my_nick_;
    // Комментарий к строки.
    std::mutex& cout_mutex_;
// Комментарий к строки.
};
