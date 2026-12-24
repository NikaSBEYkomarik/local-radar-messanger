// Комментарий к строки.
#include "udp_socket.hpp"

// Комментарий к строки.
#include <iostream>
// Комментарий к строки.
#include <vector>

// Комментарий к строки.
UdpSocket::~UdpSocket() {
    // Комментарий к строки.
    close();
// Комментарий к строки.
}

// Комментарий к строки.
void UdpSocket::close() noexcept {
    // Комментарий к строки.
    if (sock_ != INVALID_SOCKET) {
        // Комментарий к строки.
        ::closesocket(sock_);
        // Комментарий к строки.
        sock_ = INVALID_SOCKET;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
bool UdpSocket::open_broadcaster() {
    // Комментарий к строки.
    close();

    // Комментарий к строки.
    sock_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    // Комментарий к строки.
    if (sock_ == INVALID_SOCKET) {
        // Комментарий к строки.
        std::cerr << "Ошибка socket(UDP broadcaster): " << ::WSAGetLastError() << '\n';
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const BOOL broadcast_enable = TRUE;
    // Комментарий к строки.
    if (::setsockopt(sock_, SOL_SOCKET, SO_BROADCAST,
                     // Комментарий к строки.
                     reinterpret_cast<const char*>(&broadcast_enable),
                     // Комментарий к строки.
                     sizeof(broadcast_enable)) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка setsockopt(SO_BROADCAST): " << ::WSAGetLastError() << '\n';
        // Комментарий к строки.
        close();
        return false;
    // Комментарий к строки.
    }

    return true;
// Комментарий к строки.
}

// Комментарий к строки.
bool UdpSocket::open_listener(std::uint16_t port, int recv_timeout_ms) {
    // Комментарий к строки.
    close();

    // Комментарий к строки.
    sock_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    // Комментарий к строки.
    if (sock_ == INVALID_SOCKET) {
        // Комментарий к строки.
        std::cerr << "Ошибка socket(UDP listener): " << ::WSAGetLastError() << '\n';
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const BOOL reuse_addr = TRUE;
    // Комментарий к строки.
    if (::setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR,
                     // Комментарий к строки.
                     reinterpret_cast<const char*>(&reuse_addr),
                     // Комментарий к строки.
                     sizeof(reuse_addr)) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка setsockopt(SO_REUSEADDR): " << ::WSAGetLastError() << '\n';
        // Комментарий к строки.
        close();
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const DWORD timeout = static_cast<DWORD>(recv_timeout_ms);
    // Комментарий к строки.
    if (::setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO,
                     // Комментарий к строки.
                     reinterpret_cast<const char*>(&timeout),
                     // Комментарий к строки.
                     sizeof(timeout)) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка setsockopt(SO_RCVTIMEO): " << ::WSAGetLastError() << '\n';
        // Комментарий к строки.
        close();
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    sockaddr_in addr{};
    // Комментарий к строки.
    ::SecureZeroMemory(&addr, sizeof(addr));
    // Комментарий к строки.
    addr.sin_family = AF_INET;
    // Комментарий к строки.
    addr.sin_addr.s_addr = ::htonl(INADDR_ANY);
    // Комментарий к строки.
    addr.sin_port = ::htons(port);

    // Комментарий к строки.
    if (::bind(sock_, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка bind(UDP " << port << "): " << ::WSAGetLastError() << '\n';
        // Комментарий к строки.
        close();
        return false;
    // Комментарий к строки.
    }

    return true;
// Комментарий к строки.
}

// Комментарий к строки.
bool UdpSocket::send_to(const std::string& ip, std::uint16_t port, const std::string& data) const {
    // Комментарий к строки.
    if (sock_ == INVALID_SOCKET) {
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    sockaddr_in addr{};
    // Комментарий к строки.
    ::SecureZeroMemory(&addr, sizeof(addr));
    // Комментарий к строки.
    addr.sin_family = AF_INET;
    // Комментарий к строки.
    addr.sin_port = ::htons(port);
    // Комментарий к строки.
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        // Комментарий к строки.
        std::cerr << "Некорректный IP для UDP sendto: " << ip << '\n';
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const int sent = ::sendto(sock_, data.data(), static_cast<int>(data.size()), 0,
                              // Комментарий к строки.
                              reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
    // Комментарий к строки.
    if (sent == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка sendto: " << ::WSAGetLastError() << '\n';
        return false;
    // Комментарий к строки.
    }

    return true;
// Комментарий к строки.
}

// Комментарий к строки.
UdpSocket::RecvResult UdpSocket::recv_from(std::string& out_data,
                                           // Комментарий к строки.
                                           std::string& out_ip,
                                           // Комментарий к строки.
                                           std::size_t max_bytes) const {
    // Комментарий к строки.
    out_data.clear();
    // Комментарий к строки.
    out_ip.clear();

    // Комментарий к строки.
    if (sock_ == INVALID_SOCKET) {
        return RecvResult::Error;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    std::vector<char> buffer(max_bytes + 1);
    // Комментарий к строки.
    sockaddr_in from_addr{};
    // Комментарий к строки.
    ::SecureZeroMemory(&from_addr, sizeof(from_addr));
    // Комментарий к строки.
    int from_len = sizeof(from_addr);

    // Комментарий к строки.
    const int received = ::recvfrom(sock_, buffer.data(), static_cast<int>(buffer.size()), 0,
                                    // Комментарий к строки.
                                    reinterpret_cast<sockaddr*>(&from_addr), &from_len);
    // Комментарий к строки.
    if (received == SOCKET_ERROR) {
        // Комментарий к строки.
        const int err = ::WSAGetLastError();
        // Комментарий к строки.
        if (err == WSAETIMEDOUT) {
            return RecvResult::Timeout;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        if (err == WSAEMSGSIZE) {
            return RecvResult::TooLarge;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        std::cerr << "Ошибка recvfrom: " << err << '\n';
        return RecvResult::Error;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    if (static_cast<std::size_t>(received) > max_bytes) {
        return RecvResult::TooLarge;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    char ip_buf[INET_ADDRSTRLEN]{};
    // Комментарий к строки.
    ::SecureZeroMemory(ip_buf, sizeof(ip_buf));
    // Комментарий к строки.
    if (::inet_ntop(AF_INET, &from_addr.sin_addr, ip_buf, sizeof(ip_buf)) == nullptr) {
        return RecvResult::Error;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    out_data.assign(buffer.data(), static_cast<std::size_t>(received));
    // Комментарий к строки.
    out_ip = ip_buf;
    return RecvResult::Ok;
// Комментарий к строки.
}
