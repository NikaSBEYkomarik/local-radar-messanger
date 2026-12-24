// Комментарий к строки.
#pragma once

// Комментарий к строки.
#include <cstddef>
// Комментарий к строки.
#include <cstdint>
// Комментарий к строки.
#include <optional>
// Комментарий к строки.
#include <string>
// Комментарий к строки.
#include <string_view>

// Комментарий к строки.
namespace ittop {

// Комментарий к строки.
inline constexpr std::string_view kSignature = "ITTOP";
// Комментарий к строки.
inline constexpr std::string_view kVersion = "1";
// Комментарий к строки.
inline constexpr std::uint16_t kDefaultPort = 49500;
// Комментарий к строки.
inline constexpr std::size_t kMaxPacketBytes = 1024;
// Комментарий к строки.
inline constexpr std::size_t kMinNickCodepoints = 2;
// Комментарий к строки.
inline constexpr std::size_t kMaxNickCodepoints = 20;
// Комментарий к строки.
inline constexpr std::string_view kDefaultSenderId = "1332";
// Комментарий к строки.
inline constexpr std::string_view kDefaultNickname = "karevoASS";
// Комментарий к строки.
inline constexpr std::string_view kDefaultBroadcast = "10.1.255.255";

// Комментарий к строки.
enum class Transport {
    // Комментарий к строки.
    Udp,
    // Комментарий к строки.
    Tcp
// Комментарий к строки.
};

// Комментарий к строки.
enum class PacketType {
    // Комментарий к строки.
    Hello,
    // Комментарий к строки.
    Bye,
    // Комментарий к строки.
    Msg,
    // Комментарий к строки.
    Ack
// Комментарий к строки.
};

// Комментарий к строки.
struct Packet {
    // Комментарий к строки.
    PacketType type{};
    // Комментарий к строки.
    std::string sender_id;
    // Комментарий к строки.
    std::string nickname;
    // Комментарий к строки.
    std::string payload;
// Комментарий к строки.
};

// Комментарий к строки.
std::string_view packet_type_to_string(PacketType type) noexcept;
// Комментарий к строки.
std::optional<PacketType> parse_packet_type(std::string_view text) noexcept;
// Комментарий к строки.
bool is_type_allowed(PacketType type, Transport transport) noexcept;

// Комментарий к строки.
std::optional<std::size_t> count_utf8_codepoints(std::string_view text) noexcept;
// Комментарий к строки.
bool is_valid_sender_id(std::string_view sender_id) noexcept;
// Комментарий к строки.
bool is_valid_nickname(std::string_view nickname) noexcept;
// Комментарий к строки.
bool is_valid_msg_payload(std::string_view payload) noexcept;

// Комментарий к строки.
std::optional<std::string> build_packet(const Packet& packet, Transport transport) noexcept;
// Комментарий к строки.
std::optional<std::string> build_hello(std::string_view sender_id, std::string_view nickname) noexcept;
// Комментарий к строки.
std::optional<std::string> build_bye(std::string_view sender_id, std::string_view nickname) noexcept;
// Комментарий к строки.
std::optional<std::string> build_msg(std::string_view sender_id,
                                     // Комментарий к строки.
                                     std::string_view nickname,
                                     // Комментарий к строки.
                                     std::string_view text) noexcept;
// Комментарий к строки.
std::optional<std::string> build_ack(std::string_view sender_id, std::string_view nickname) noexcept;

// Комментарий к строки.
std::optional<Packet> parse_packet(std::string_view raw, Transport transport) noexcept;

// Комментарий к строки.
}
