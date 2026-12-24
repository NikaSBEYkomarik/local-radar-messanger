// tcp_client.cpp — TCP-клиент чата ITTOP.
//
// Отвечает за одну простую операцию: отправить готовый пакет (например, MSG)
// получателю по TCP и дождаться от него ACK. На каждое сообщение открывается
// своё соединение, после получения ответа оно закрывается — проще, чем держать
// постоянный сокет, и не требует отдельного потока чтения.
//
// Windows-only: используется Winsock (WSAStartup делается снаружи, в main).

#include "tcp_client.hpp"
#include "protocol.hpp"

namespace {

// Собирает текст ошибки для диагностики: название этапа + код Winsock.
std::string format_wsa_error(const char* stage, int err) {
    return std::string(stage) + " (код " + std::to_string(err) + ")";
}

// Подключается к серверу с ограничением по времени.
//
// connect() на блокирующем сокете под Windows может висеть несколько секунд
// (системный таймаут, управлять им нельзя). Поэтому приём такой:
//   1. Переводим сокет в неблокирующий режим — connect() вернётся сразу
//      с WSAEWOULDBLOCK, если соединение не установлено моментально;
//   2. Ждём готовности на запись через select() не дольше timeout_ms;
//   3. Уточняем результат через getsockopt(SO_ERROR): если соединение
//      удалось, там будет 0; при ошибке — её код.
//   4. Возвращаем сокет в обычный блокирующий режим.
bool connect_with_timeout(SOCKET s, const sockaddr_in& addr, int timeout_ms, std::string& out_reason) {
    u_long non_blocking = 1;
    if (::ioctlsocket(s, FIONBIO, &non_blocking) == SOCKET_ERROR) {
        out_reason = format_wsa_error("ioctlsocket(FIONBIO=1)", ::WSAGetLastError());
        return false;
    }

    const int conn_res = ::connect(s, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
    if (conn_res == SOCKET_ERROR) {
        const int err = ::WSAGetLastError();
        // WSAEWOULDBLOCK — не ошибка, а «соединение в процессе»:
        // подключение продолжается в фоне, ждём его завершения в select().
        // Любой другой код — реальный провал (нет маршрута, отказ, порт закрыт).
        if (err != WSAEWOULDBLOCK) {
            out_reason = format_wsa_error("connect", err);
            return false;
        }

        fd_set write_fds{};   // сработает, когда сокет готов к записи (соединение установлено)
        fd_set except_fds{};  // сработает, если соединение не удалось
        FD_ZERO(&write_fds);
        FD_ZERO(&except_fds);
        FD_SET(s, &write_fds);
        FD_SET(s, &except_fds);

        timeval tv{};
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;

        const int sel = ::select(0, nullptr, &write_fds, &except_fds, &tv);
        if (sel == 0) {
            // Ноль означает «срок вышел, ни один дескриптор не готов».
            out_reason = "таймаут подключения (" + std::to_string(timeout_ms) + " мс)";
            return false;
        }
        if (sel == SOCKET_ERROR) {
            out_reason = format_wsa_error("select(connect)", ::WSAGetLastError());
            return false;
        }

        // Итог неблокирующего connect() добираем из SO_ERROR:
        // сам connect() уже ничего не вернёт, результат там не хранится.
        int so_err = 0;
        int so_len = sizeof(so_err);
        if (::getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&so_err), &so_len) == SOCKET_ERROR) {
            out_reason = format_wsa_error("getsockopt(SO_ERROR)", ::WSAGetLastError());
            return false;
        }
        if (so_err != 0 || FD_ISSET(s, &except_fds)) {
            out_reason = format_wsa_error("ошибка подключения", so_err);
            return false;
        }
    }
    // Если conn_res == 0 — соединение установилось сразу, ждать не нужно.

    u_long blocking = 0;
    if (::ioctlsocket(s, FIONBIO, &blocking) == SOCKET_ERROR) {
        out_reason = format_wsa_error("ioctlsocket(FIONBIO=0)", ::WSAGetLastError());
        return false;
    }
    return true;
}

// Отправляет весь буфер целиком.
//
// send() отправляет столько байтов, сколько влезло в буфер ядра в данный
// момент, и возвращает это количество — за один вызов весь пакет может
// не уйти, поэтому пишем в цикле, сдвигаясь на уже отправленное.
bool send_all(SOCKET s, const std::string& data, std::string& out_reason) {
    std::size_t total_sent = 0;
    while (total_sent < data.size()) {
        const int sent = ::send(
            s,
            data.data() + total_sent,
            static_cast<int>(data.size() - total_sent),
            0);
        if (sent == SOCKET_ERROR) {
            out_reason = format_wsa_error("send", ::WSAGetLastError());
            return false;
        }
        if (sent == 0) {
            out_reason = "соединение закрыто при отправке";
            return false;
        }
        total_sent += static_cast<std::size_t>(sent);
    }
    return true;
}

// Читает строку ответа (ACK) посимвольно, до '\n'.
//
// Посимвольный recv упрощает поиск конца строки, но на каждый байт
// даёт системный вызов — для короткого ACK (сотни байтов) это нормально.
bool recv_ack_line(SOCKET s, std::size_t max_bytes, std::string& out_line, std::string& out_reason) {
    out_line.clear();
    char ch = '\0';

    while (out_line.size() < max_bytes) {
        const int received = ::recv(s, &ch, 1, 0);
        if (received == SOCKET_ERROR) {
            const int err = ::WSAGetLastError();
            // WSAETIMEDOUT — сработал SO_RCVTIMEO, поставленный перед recv.
            out_reason = (err == WSAETIMEDOUT)
                ? "таймаут ожидания ACK"
                : format_wsa_error("recv(ACK)", err);
            return false;
        }
        if (received == 0) {
            // recv() вернул 0 — другая сторона аккуратно закрыла соединение,
            // не ответив: например, процесс на сервере упал.
            out_reason = "получатель закрыл соединение без ACK";
            return false;
        }
        out_line.push_back(ch);
        if (ch == '\n') {
            return true; // конец строки — ACK прочитан полностью
        }
    }

    // Лимит превышен, а конца строки нет — такой ответ не похож на ACK.
    out_reason = "ответ получателя превысил 1024 байта";
    return false;
}

} // namespace

// Деструктор гарантирует закрытие сокета: даже если путь выполнения
// вышел по исключению или раннему return, соединение не утечёт.
TcpClient::~TcpClient() {
    close();
}

// Закрывает сокет и сбрасывает его в «пустое» состояние.
// Повторный вызов безопасен: без INVALID_SOCKET ничего не делает.
void TcpClient::close() noexcept {
    if (sock_ != INVALID_SOCKET) {
        ::closesocket(sock_);
        sock_ = INVALID_SOCKET;
    }
}

// Отправляет пакет и ждёт ACK.
// Каждый вызов начинает с чистого листа: старое соединение закрывается.
SendResult TcpClient::send_message(const std::string& ip,
                                   std::uint16_t port,
                                   const std::string& packet_data,
                                   int timeout_ms) {
    close();

    // 1. Создаём TCP-сокет.
    sock_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock_ == INVALID_SOCKET) {
        return {false, format_wsa_error("socket", ::WSAGetLastError())};
    }

    // 2. Заполняем адрес получателя: семейство, порт (в сетевом порядке
    //    байтов), IP. inet_pton также проверяет, что строка — валидный
    //    IPv4-адрес; при ошибке возвращает не 1.
    sockaddr_in addr{};
    ::SecureZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = ::htons(port);
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        close();
        return {false, "некорректный IP получателя: " + ip};
    }

    // 3. Подключаемся с таймаутом (connect_with_timeout объясняет, как).
    std::string reason;
    if (!connect_with_timeout(sock_, addr, timeout_ms, reason)) {
        close();
        return {false, reason};
    }

    // 4. Таймауты на чтение и запись: если send() заблокируется надолго
    //    (переполненный буфер) или recv() не дождётся ACK, операция
    //    прервётся с WSAETIMEDOUT, а не зависнет навсегда.
    //    Возвращаемое значение setsockopt не проверяем: без этих таймаутов
    //    функциональность сохраняется — просто время работы станет хуже.
    const DWORD io_timeout = static_cast<DWORD>(timeout_ms);
    ::setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO,
                 reinterpret_cast<const char*>(&io_timeout), sizeof(io_timeout));
    ::setsockopt(sock_, SOL_SOCKET, SO_SNDTIMEO,
                 reinterpret_cast<const char*>(&io_timeout), sizeof(io_timeout));

    // 5. Отправляем пакет целиком и читаем строку ответа (ACK).
    if (!send_all(sock_, packet_data, reason)) {
        close();
        return {false, reason};
    }

    std::string reply;
    if (!recv_ack_line(sock_, ittop::kMaxPacketBytes, reply, reason)) {
        close();
        return {false, reason};
    }

    // 6. Соединение больше не нужно — ACK получен.
    close();

    // 7. Валидируем ответ по тем же правилам протокола, что и любой пакет:
    //    проверяется сигнатура, версия, формат и транспорт.
    //    Годится только настоящий ACK — всё остальное считаем ошибкой.
    const auto parsed = ittop::parse_packet(reply, ittop::Transport::Tcp);
    if (!parsed.has_value() || parsed->type != ittop::PacketType::Ack) {
        return {false, "некорректный ответ ACK от получателя"};
    }

    return {true, ""};
}
