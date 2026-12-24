// Комментарий к строки.
#include "tcp_server.hpp"
// Комментарий к строки.
#include "protocol.hpp"

// Комментарий к строки.
#include <iostream>
// Комментарий к строки.
#include <utility>

// Комментарий к строки.
namespace {

// Комментарий к строки.
class ClientSocketGuard {
// Комментарий к строки.
public:
    // Комментарий к строки.
    explicit ClientSocketGuard(SOCKET s) noexcept : sock_(s) {}
    // Комментарий к строки.
    ~ClientSocketGuard() {
        // Комментарий к строки.
        if (sock_ != INVALID_SOCKET) {
            // Комментарий к строки.
            ::closesocket(sock_);
        // Комментарий к строки.
        }
    // Комментарий к строки.
    }

    // Комментарий к строки.
    ClientSocketGuard(const ClientSocketGuard&) = delete;
    // Комментарий к строки.
    ClientSocketGuard& operator=(const ClientSocketGuard&) = delete;

    // Комментарий к строки.
    SOCKET get() const noexcept {
        return sock_;
    // Комментарий к строки.
    }

// Комментарий к строки.
private:
    // Комментарий к строки.
    SOCKET sock_;
// Комментарий к строки.
};

// Комментарий к строки.
bool send_all(SOCKET s, const std::string& data) noexcept {
    // Комментарий к строки.
    std::size_t total_sent = 0;
    // Комментарий к строки.
    while (total_sent < data.size()) {
        // Комментарий к строки.
        const int chunk = ::send(
            // Комментарий к строки.
            s,
            // Комментарий к строки.
            data.data() + total_sent,
            // Комментарий к строки.
            static_cast<int>(data.size() - total_sent),
            // Комментарий к строки.
            0);
        // Комментарий к строки.
        if (chunk <= 0) {
            return false;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        total_sent += static_cast<std::size_t>(chunk);
    // Комментарий к строки.
    }
    return true;
// Комментарий к строки.
}

// Комментарий к строки.
bool read_line_with_limit(SOCKET s, std::size_t max_bytes, std::string& out_line) noexcept {
    // Комментарий к строки.
    out_line.clear();
    // Комментарий к строки.
    char ch = '\0';

    // Комментарий к строки.
    while (out_line.size() < max_bytes) {
        // Комментарий к строки.
        const int received = ::recv(s, &ch, 1, 0);
        // Комментарий к строки.
        if (received <= 0) {
            return false;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        out_line.push_back(ch);
        // Комментарий к строки.
        if (ch == '\n') {
            return true;
        // Комментарий к строки.
        }
    // Комментарий к строки.
    }

    return false;
// Комментарий к строки.
}

// Комментарий к строки.
}

// Комментарий к строки.
TcpServer::TcpServer(std::string my_id, std::string my_nick, std::mutex& cout_mutex)
    // Комментарий к строки.
    : my_id_(std::move(my_id)),
      // Комментарий к строки.
      my_nick_(std::move(my_nick)),
      // Комментарий к строки.
      cout_mutex_(cout_mutex) {}

// Комментарий к строки.
TcpServer::~TcpServer() {
    // Комментарий к строки.
    close();
// Комментарий к строки.
}

// Комментарий к строки.
void TcpServer::close() noexcept {
    // Комментарий к строки.
    if (listen_sock_ != INVALID_SOCKET) {
        // Комментарий к строки.
        ::closesocket(listen_sock_);
        // Комментарий к строки.
        listen_sock_ = INVALID_SOCKET;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
bool TcpServer::start(std::uint16_t port) {
    // Комментарий к строки.
    close();

    // Комментарий к строки.
    listen_sock_ = ::socket(AF_INET, SOCK_STREAM, 0);
    // Комментарий к строки.
    if (listen_sock_ == INVALID_SOCKET) {
        // Комментарий к строки.
        std::cerr << "Ошибка socket(TCP server): " << ::WSAGetLastError() << '\n';
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const BOOL reuse_addr = TRUE;
    // Комментарий к строки.
    if (::setsockopt(listen_sock_, SOL_SOCKET, SO_REUSEADDR,
                     // Комментарий к строки.
                     reinterpret_cast<const char*>(&reuse_addr),
                     // Комментарий к строки.
                     sizeof(reuse_addr)) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка setsockopt(SO_REUSEADDR TCP): " << ::WSAGetLastError() << '\n';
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
    if (::bind(listen_sock_, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка bind(TCP " << port << "): " << ::WSAGetLastError() << '\n';
        // Комментарий к строки.
        close();
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    if (::listen(listen_sock_, SOMAXCONN) == SOCKET_ERROR) {
        // Комментарий к строки.
        std::cerr << "Ошибка listen(TCP): " << ::WSAGetLastError() << '\n';
        // Комментарий к строки.
        close();
        return false;
    // Комментарий к строки.
    }

    return true;
// Комментарий к строки.
}

// Комментарий к строки.
void TcpServer::run(const std::atomic<bool>& stop) {
    // Комментарий к строки.
    if (listen_sock_ == INVALID_SOCKET) {
        return;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    while (!stop.load()) {
        // Комментарий к строки.
        fd_set read_fds{};
        // Комментарий к строки.
        FD_ZERO(&read_fds);
        // Комментарий к строки.
        FD_SET(listen_sock_, &read_fds);

        // Комментарий к строки.
        timeval tv{};
        // Комментарий к строки.
        tv.tv_sec = 0;
        // Комментарий к строки.
        tv.tv_usec = 500000;

        // Комментарий к строки.
        const int ready = ::select(0, &read_fds, nullptr, nullptr, &tv);
        // Комментарий к строки.
        if (ready == SOCKET_ERROR) {
            // Комментарий к строки.
            if (!stop.load()) {
                // Комментарий к строки.
                std::lock_guard<std::mutex> lock(cout_mutex_);
                // Комментарий к строки.
                std::cerr << "Ошибка select(TCP server): " << ::WSAGetLastError() << '\n';
            // Комментарий к строки.
            }
            // Комментарий к строки.
            break;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        if (ready == 0 || !FD_ISSET(listen_sock_, &read_fds)) {
            // Комментарий к строки.
            continue;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        sockaddr_in client_addr{};
        // Комментарий к строки.
        ::SecureZeroMemory(&client_addr, sizeof(client_addr));
        // Комментарий к строки.
        int addr_len = sizeof(client_addr);

        // Комментарий к строки.
        SOCKET client_sock = ::accept(
            // Комментарий к строки.
            listen_sock_,
            // Комментарий к строки.
            reinterpret_cast<sockaddr*>(&client_addr),
            // Комментарий к строки.
            &addr_len);
        // Комментарий к строки.
        if (client_sock == INVALID_SOCKET) {
            // Комментарий к строки.
            continue;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        char ip_buf[INET_ADDRSTRLEN]{};
        // Комментарий к строки.
        ::SecureZeroMemory(ip_buf, sizeof(ip_buf));
        // Комментарий к строки.
        if (::inet_ntop(AF_INET, &client_addr.sin_addr, ip_buf, sizeof(ip_buf)) == nullptr) {
            // Комментарий к строки.
            ::closesocket(client_sock);
            // Комментарий к строки.
            continue;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        handle_client(client_sock, std::string(ip_buf));
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
void TcpServer::handle_client(SOCKET client_sock, const std::string& client_ip) {
    // Комментарий к строки.
    ClientSocketGuard guard(client_sock);

    // Комментарий к строки.
    const DWORD io_timeout_ms = 3000;
    // Комментарий к строки.
    ::setsockopt(guard.get(), SOL_SOCKET, SO_RCVTIMEO,
                 // Комментарий к строки.
                 reinterpret_cast<const char*>(&io_timeout_ms), sizeof(io_timeout_ms));
    // Комментарий к строки.
    ::setsockopt(guard.get(), SOL_SOCKET, SO_SNDTIMEO,
                 // Комментарий к строки.
                 reinterpret_cast<const char*>(&io_timeout_ms), sizeof(io_timeout_ms));

    // Комментарий к строки.
    std::string raw_line;
    // Комментарий к строки.
    if (!read_line_with_limit(guard.get(), ittop::kMaxPacketBytes, raw_line)) {
        return;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const auto packet = ittop::parse_packet(raw_line, ittop::Transport::Tcp);
    // Комментарий к строки.
    if (!packet.has_value() || packet->type != ittop::PacketType::Msg) {
        return;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    {
        // Комментарий к строки.
        std::lock_guard<std::mutex> lock(cout_mutex_);
        // Комментарий к строки.
        std::cout << "\n[MSG] " << packet->nickname
                  // Комментарий к строки.
                  << " (" << packet->sender_id << " / " << client_ip << "): "
                  // Комментарий к строки.
                  << packet->payload << '\n';
    // Комментарий к строки.
    }

    // Комментарий к строки.
    const auto ack = ittop::build_ack(my_id_, my_nick_);
    // Комментарий к строки.
    if (ack.has_value()) {
        // Комментарий к строки.
        send_all(guard.get(), *ack);
    // Комментарий к строки.
    }
// Комментарий к строки.
}
