# Журнал разработки (WORKLOG)

## Этап 1. Каркас проекта и протокол ITTOP

### Определённая среда
- ОС: Windows 11 (`Microsoft Windows NT 10.0.26300.0`, x64)
- IDE / компилятор: Visual Studio 18 Insiders (MSVC, MSBuild `18.13.1`, стандарт C++20) и CMake `4.3.1-msvc1` (совместимая структура для «Открыть папку» в Visual Studio 2022 / 18)
- Python: `3.15.2`
- Данные участника: `SENDER_ID = 1332`, ник `karevoass`

### Что сделано
- Очищен [CMakeLists.txt](../CMakeLists.txt): настроена сборка статической библиотеки `ittop_protocol`, консольного приложения `radar_chat` и модульных тестов `protocol_tests` на C++20 со строгими предупреждениями (`/W4 /utf-8` для MSVC, `-Wall -Wextra -Wpedantic` для GCC/Clang), подключением `ws2_32` на Windows и `Threads::Threads` на POSIX.
- В [.gitignore](../.gitignore) добавлены правила для артефактов CMake (`build/`, `out/`, `compile_commands.json`, `CMakeUserPresets.json`).
- Создан кроссплатформенный заголовок [src/platform.hpp](../src/platform.hpp) с изоляцией различий Winsock2 и BSD Sockets (`SocketHandle`, `kInvalidSocket`, `kSocketError`, `SockLen`, `close_socket`, `last_socket_error`, `is_timeout_or_would_block`, `zero_memory`, `init_console_utf8`).
- Реализован модуль протокола [src/protocol.hpp](../src/protocol.hpp) и [src/protocol.cpp](../src/protocol.cpp) без сетевых вызовов и без утекающих исключений: сборка и разбор `HELLO`, `BYE`, `MSG`, `ACK`, проверка допустимости `TYPE` для `Udp`/`Tcp`, валидация `SENDER_ID` (`цифры` + необязательный суффикс `_N`), валидация ника по кодовым точкам UTF-8 (`2..20` символов, запрет `|`, `\r`, `\n`, `\0`), валидация `MSG` (непустой текст без `\r`, `\n`, `\0`, с сохранением `|`) и проверка лимита `1024` байта.
- Создана минимальная заглушка [src/main.cpp](../src/main.cpp) с настройкой консоли UTF-8 (`SetConsoleCP`/`SetConsoleOutputCP`) и разбором необязательного аргумента broadcast-адреса.
- Написаны модульные тесты [tests/protocol_tests.cpp](../tests/protocol_tests.cpp): сборка `Debug` прошла с 0 предупреждений, все 63 проверки пройдены (`protocol_tests: passed=63, failed=0`).

### Принятые решения
- Сборка и разбор пакетов возвращают `std::optional` (`noexcept`) вместо выброса исключений, чтобы любой битый вход тихо отбрасывался.
- Разбор строки выполняется поиском ровно первых пяти разделителей `'|'` без `std::stoi`, что сохраняет символ `'|'` внутри текста `MSG` и безопасно отклоняет некорректные версии или нехватку полей.
- В [src/platform.hpp](../src/platform.hpp) добавлена функция `net::zero_memory`, использующая `SecureZeroMemory` на Windows (в соответствии с лабораторными работами курса) и `std::memset` на POSIX.

### Расхождения материалов курса с ТЗ (приоритет у ТЗ)
1. **Кодировка консоли и пауза**: в лабораторных курса используются `system("chcp 1251")` и `system("pause")`; по ТЗ и заданию включён UTF-8 (`SetConsoleCP(CP_UTF8)` / `SetConsoleOutputCP(CP_UTF8)`), `system("pause")` не используется.
2. **Инкапсуляция сокетов**: в лабораторных сетевые вызовы и `WSAStartup`/`WSACleanup` выполняются прямо в `main()`; по ТЗ весь сетевой код будет изолирован в RAII-классах (`UdpSocket`, `TcpServer`, `TcpClient` и обёртка Winsock), а `main()` не вызывает сетевое API.
3. **Синхронизация**: в лабораторной работе 4 используется глобальный `std::mutex` с ручными `.lock()`/`.unlock()`; по ТЗ применяются мьютексы уровня компонентов и `std::lock_guard`.
4. **Формат сообщений**: в лабораторной работе 2 отправляется фиксированный буфер `resize(1024)` с нулями; по ТЗ передаются текстовые пакеты `ITTOP|1|...` точной длины (для TCP с `\n` в конце) с отбрасыванием пакетов длиннее 1024 байт.
5. **Выбор сетевого интерфейса**: в лабораторной работе 4 используются `GetAddrInfoW`/`std::wstring` и ручной выбор интерфейса; по ТЗ используются `INADDR_ANY`, UTF-8 строки и broadcast-адрес из аргумента запуска (по умолчанию `255.255.255.255`).

### Встреченные проблемы и решения
- В исходном `CMakeLists.txt` конфигурация была продублирована три раза, отсутствовали `/W4` и `ws2_32`, а ссылки на несуществующий каталог `src/` или конфликтующий `local-radar-messanger/main.cpp` мешали сборке — файл переписан на чистую структуру с библиотекой `ittop_protocol`.
- Каталог `build/` отсутствовал в `.gitignore` — правило добавлено, кэш CMake пересобран с нуля.

## Этап 2. RAII-обёртки Winsock2, UdpSocket и PeerManager

### Что сделано
- По решению студента проект переведён на Windows-only (Winsock2) и нативную сборку Visual Studio (`local-radar-messanger.slnx` / `local-radar-messanger.vcxproj`, `/W4 /utf-8`, C++20, `ws2_32.lib`); удалены `CMakeLists.txt`, `src/platform.hpp`, `tests/protocol_tests.cpp` и лишняя заготовка `local-radar-messanger/main.cpp`.
- Создан [src/win_net.hpp](../src/win_net.hpp): включение `WinSock2.h`/`WS2tcpip.h`/`Windows.h`, `#pragma comment(lib, "Ws2_32.lib")`, функция `init_console_utf8()` и RAII-класс `WsaSession` (единственное место вызова `WSAStartup`/`WSACleanup`).
- Реализован [src/peer_manager.hpp](../src/peer_manager.hpp) / [src/peer_manager.cpp](../src/peer_manager.cpp): потокобезопасная таблица `SenderID -> {Nickname, IP, LastSeen}` на `std::mutex` + `std::lock_guard` без удержания мьютекса во время сетевых операций и с удалением устаревших пиров.
- Реализован [src/udp_socket.hpp](../src/udp_socket.hpp) / [src/udp_socket.cpp](../src/udp_socket.cpp): RAII-обёртка над UDP-сокетом с запретом копирования/перемещения, `SO_BROADCAST` для вещания, `SO_REUSEADDR` и `SO_RCVTIMEO` (~500 мс) для слушателя, извлечением IP отправителя из `sockaddr_in` и отбрасыванием датаграмм длиннее 1024 байт.

### Принятые решения
- Для `UdpSocket::recv_from` выделяется буфер `max_bytes + 1` (1025 байт): если пришло больше 1024 байт или Winsock вернул `WSAEMSGSIZE`, пакет классифицируется как `TooLarge` и тихо отбрасывается.
- Задействован `SecureZeroMemory` для обнуления `WSADATA`, `sockaddr_in` и строкового буфера IP в соответствии с материалами курса.

## Этап 3. TcpServer, TcpClient, многопоточность и команды

### Что сделано
- Реализован [src/tcp_server.hpp](../src/tcp_server.hpp) / [src/tcp_server.cpp](../src/tcp_server.cpp): RAII-сервер на порту `49500`, ожидание подключений через `select` с таймаутом 500 мс, отдельная функция `TcpServer::handle_client` (после `accept`) с локальной RAII-обёрткой `ClientSocketGuard`, таймаутом 3 с на чтение/запись, чтением строки до `\n` с лимитом 1024 байта, выводом сообщения под `cout_mutex` и отправкой `ITTOP|1|ACK|3317|desolate|\n`.
- Реализован [src/tcp_client.hpp](../src/tcp_client.hpp) / [src/tcp_client.cpp](../src/tcp_client.cpp): RAII-клиент с неблокирующим `connect` под `select` (таймаут 3 с), отправкой пакета `MSG`, ожиданием `ACK` до 3 с и возвратом `SendResult` с причиной при ошибке.
- Завершена реализация [src/main.cpp](../src/main.cpp): 4 потока (`main`, `broadcaster_thread`, `listener_thread`, `server_thread`), рассылка `HELLO` каждые 3 с, двойная отправка `BYE` при выходе, удаление неактивных пиров старше 10 с в `UdpListener`, команды `/list`, `/msg <SENDER_ID> <текст>`, `/exit`. В `main()` отсутствуют прямые вызовы сетевого API.

### Принятые решения
- Для разблокировки `accept` использован `select` с таймаутом 500 мс, для `recvfrom` — `SO_RCVTIMEO` 500 мс; оба цикла проверяют `std::atomic<bool> stop`, сокеты из других потоков не закрываются, все фоновые потоки корректно завершаются через `join()`.
- При `read_line_with_limit` в `TcpServer` и `TcpClient` читаются байты до `\n` в пределах `1024` байт; поток без `\n` или превысивший лимит тихо отбрасывается без зависания.

## Этап 4. Тесты устойчивости и проверка сценариев

### Что сделано
- Написан компактный скрипт [tests/robustness.py](../tests/robustness.py) (13 строк): отправляет на `49500/UDP` пустой пакет, строку без `ITTOP` и строку с нехваткой разделителей `|`, а на `49500/TCP` — строку без завершающего `\n`.
- Написан имитатор соседа [tests/peer_stub.py](../tests/peer_stub.py) (`1206` / `Petr` на `127.0.0.2:49500`): шлёт `HELLO` каждые 2 с на `127.0.0.1:49500`, принимает `MSG` и отвечает `ACK`, поддерживает отправку `MSG` и `BYE`.
- Проведён полный сквозной прогон `x64\Debug\local-radar-messanger.exe 127.0.0.1` совместно с `peer_stub.py` и `robustness.py`:
  - `/list` обнаружил пира `1206 | Petr | 127.0.0.2`;
  - `/msg 1206 Привет|тест` доставлен, символ `|` сохранён, `ACK` получен;
  - входящее сообщение от соседа выведено на экран, ответ `ITTOP|1|ACK|3317|desolate|\n` получен заглушкой;
  - `/msg 9999 привет` вывел `Пользователь 9999 не найден в списке онлайн.`;
  - после `tests/robustness.py` программа не упала и не зависла, повторная отправка `/msg 1206 Проверка после мусора` прошла успешно;
  - выход по `/exit` завершился с кодом `0` за `0.084s` (быстрее 2 с).

## Этап 5. Документация, отчёт и материалы для защиты

### Что сделано
- Оформлена полная документация проекта [docs/DOCUMENTATION.md](DOCUMENTATION.md): сборка и запуск в Visual Studio, описание всех классов с полями и методами, приёмы RAII/синхронизации/валидации/разблокировки, диаграмма взаимодействия потоков (`sequenceDiagram`) и перечень использованных инструментов.
- Подготовлен скелет отчёта по Этапу 2 [docs/REPORT.md](REPORT.md): фильтры Wireshark, место и условие условной точки останова в Visual Studio (`TcpServer::handle_client`), шаги замера памяти/дескрипторов и запуска `tests/robustness.py` с местами под реальные скриншоты.
- Подготовлена шпаргалка к устной защите [docs/DEFENSE.md](DEFENSE.md): разбор каждого модуля и 18 вопросов с короткими ответами.
