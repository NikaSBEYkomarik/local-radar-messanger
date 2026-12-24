#include "peer_manager.hpp"
#include "protocol.hpp"
#include "tcp_client.hpp"
#include "tcp_server.hpp"
#include "udp_socket.hpp"
#include "win_net.hpp"
// Подключение атомарных типов для потокобезопасного флага остановки.
#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

namespace {

// Прерываемое ожидание: спит заданное время шагами по 100 мс, проверяя флаг остановки.
void sleep_interruptible(const std::atomic<bool>& stop, std::chrono::milliseconds total) {
    // Шаг проверки флага завершения.
    constexpr auto kStep = std::chrono::milliseconds(100);
    // Счётчик прошедшего времени.
    auto elapsed = std::chrono::milliseconds(0);
    // Ждём, пока не истечёт время или не поступит сигнал остановки.
    while (!stop.load() && elapsed < total) {
        // Приостанавливаем текущий поток на один шаг.
        std::this_thread::sleep_for(kStep);
        // Увеличиваем прошедшее время.
        elapsed += kStep;
    }
}

// Поток периодической широковещательной рассылки маяков присутствия (HELLO) по UDP.
void run_udp_broadcaster(const UdpSocket& sock,
                         // Широковещательный IP-адрес подсети.
                         const std::string& broadcast_ip,
                         // Уникальный идентификатор текущего узла.
                         const std::string& my_id,
                         // Отображаемый никнейм текущего узла.
                         const std::string& my_nick,
                         // Атомарный флаг завершения работы программы.
                         const std::atomic<bool>& stop) {
    // Формируем пакет приветствия HELLO.
    const auto hello = ittop::build_hello(my_id, my_nick);
    // Формируем пакет выхода BYE.
    const auto bye = ittop::build_bye(my_id, my_nick);
    // Если пакеты невалидны, завершаем работу потока.
    if (!hello.has_value() || !bye.has_value()) {
        return;
    }

    // Основной цикл рассылки маяков каждые 3 секунды до остановки программы.
    while (!stop.load()) {
        // Отправляем HELLO-пакет на широковещательный адрес.
        sock.send_to(broadcast_ip, ittop::kDefaultPort, *hello);
        // Ждём 3 секунды с возможностью мгновенного прерывания при выходе.
        sleep_interruptible(stop, std::chrono::seconds(3));
    }

    // При завершении работы отправляем пакет BYE для уведомления соседей.
    sock.send_to(broadcast_ip, ittop::kDefaultPort, *bye);
    // Небольшая пауза перед повторной отправкой для надёжности доставки по UDP.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    // Дублируем пакет BYE.
    sock.send_to(broadcast_ip, ittop::kDefaultPort, *bye);
}

// Поток прослушивания входящих UDP-пакетов для обнаружения узлов в локальной сети.
void run_udp_listener(const UdpSocket& sock,
                      // Ссылка на потокобезопасный список пиров.
                      PeerManager& peers,
                      // Собственный ID (чтобы игнорировать свои же широковещательные пакеты).
                      const std::string& my_id,
                      // Атомарный флаг завершения работы.
                      const std::atomic<bool>& stop) {
    // Буфер для сырых данных принятого пакета.
    std::string raw;
    // Переменная для сохранения IP-адреса отправителя.
    std::string sender_ip;

    // Цикл приёма дейтаграмм до получения сигнала остановки.
    while (!stop.load()) {
        // Читаем входящий UDP-пакет (с таймаутом, заданным при открытии сокета).
        const auto res = sock.recv_from(raw, sender_ip, ittop::kMaxPacketBytes);
        // Если пакет успешно получен:
        if (res == UdpSocket::RecvResult::Ok) {
            // Парсим и валидируем пакет согласно правилам UDP-транспорта.
            const auto pkt = ittop::parse_packet(raw, ittop::Transport::Udp);
            // Обрабатываем пакет, если он корректен и отправлен не нами самими.
            if (pkt.has_value() && pkt->sender_id != my_id) {
                // Если пришёл маяк HELLO — добавляем или обновляем информацию о пире.
                if (pkt->type == ittop::PacketType::Hello) {
                    peers.upsert(pkt->sender_id, pkt->nickname, sender_ip);
                // Если пришёл пакет BYE — удаляем пользователя из списка активных.
                } else if (pkt->type == ittop::PacketType::Bye) {
                    peers.remove(pkt->sender_id);
                }
            }
        }
        // Удаляем пиров, от которых не было сигналов более 10 секунд.
        peers.remove_expired(std::chrono::seconds(10));
    }
}

// Вывод в консоль актуального списка онлайн-пользователей.
void print_peers(const PeerManager& peers, std::mutex& cout_mutex) {
    // Получаем потокобезопасную копию списка пиров.
    const auto list = peers.list_peers();
    // Фиксируем текущее время для расчёта давности последней активности.
    const auto now = std::chrono::steady_clock::now();

    // Блокируем мьютекс консоли для предотвращения перемешивания вывода из разных потоков.
    std::lock_guard<std::mutex> lock(cout_mutex);
    // Если список пуст, сообщаем об этом и выходим.
    if (list.empty()) {
        std::cout << "Активных пользователей нет.\n";
        return;
    }

    // Выводим заголовок с количеством найденных узлов.
    std::cout << "Активные пользователи (" << list.size() << "):\n";
    // Проходим по каждому пиру и выводим его ID, ник, IP и время с последнего маяка.
    for (const auto& [id, info] : list) {
        // Вычисляем разницу в секундах с момента последнего полученного HELLO.
        const auto age = std::chrono::duration_cast<std::chrono::seconds>(now - info.last_seen).count();
        std::cout << "  " << id << " | " << info.nickname
                  << " | " << info.ip << " | " << age << " с назад\n";
    }
}

// Разбор и выполнение консольной команды отправки личного сообщения (/msg).
void handle_msg_command(std::string_view args,
                        // Список пиров для поиска IP-адреса получателя.
                        const PeerManager& peers,
                        // ID отправителя (наш ID).
                        const std::string& my_id,
                        // Никнейм отправителя (наш ник).
                        const std::string& my_nick,
                        // Мьютекс для безопасного вывода статуса отправки в консоль.
                        std::mutex& cout_mutex) {
    // Пропускаем ведущие пробелы перед ID получателя.
    while (!args.empty() && args.front() == ' ') {
        args.remove_prefix(1);
    }

    // Ищем разделитель (пробел) между ID получателя и текстом сообщения.
    const std::size_t space_pos = args.find(' ');
    // Если пробел не найден, формат команды нарушен — выводим подсказку.
    if (space_pos == std::string_view::npos) {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "Использование: /msg <SENDER_ID> <текст>\n";
        return;
    }

    // Извлекаем ID получателя.
    const std::string_view target_id_sv = args.substr(0, space_pos);
    // Извлекаем оставшуюся часть строки как текст сообщения.
    std::string_view text_sv = args.substr(space_pos + 1);
    // Пропускаем лишние пробелы перед началом текста сообщения.
    while (!text_sv.empty() && text_sv.front() == ' ') {
        text_sv.remove_prefix(1);
    }

    // Проверяем корректность формата ID получателя.
    if (!ittop::is_valid_sender_id(target_id_sv)) {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "Некорректный SENDER_ID получателя.\n";
        return;
    }
    // Проверяем, что текст не пустой и не содержит запрещённых символов протокола (например, '|').
    if (!ittop::is_valid_msg_payload(text_sv)) {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "Текст сообщения пустой или содержит запрещённые символы.\n";
        return;
    }

    // Преобразуем string_view в std::string для поиска и сравнения.
    const std::string target_id(target_id_sv);
    // Запрещаем отправку сообщений самому себе.
    if (target_id == my_id) {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "Нельзя отправить сообщение самому себе.\n";
        return;
    }

    // Ищем получателя среди активных узлов, обнаруженных по UDP.
    const auto peer = peers.find(target_id);
    // Если пользователь не найден или уже вышел из сети, прерываем отправку.
    if (!peer.has_value()) {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "Пользователь " << target_id << " не найден в списке онлайн.\n";
        return;
    }

    // Формируем строку пакета формата ITTOP|1|MSG|...
    const auto packet = ittop::build_msg(my_id, my_nick, text_sv);
    // Проверяем, что итоговый пакет укладывается в лимит размера.
    if (!packet.has_value()) {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "Ошибка: сообщение превышает лимит 1024 байта.\n";
        return;
    }

    // Создаём одноразовый TCP-клиент для доставки сообщения.
    TcpClient client;
    // Устанавливаем TCP-соединение с узлом, отправляем сообщение и ждём подтверждения (ACK).
