// Комментарий к строки.
#include "protocol.hpp"

// Комментарий к строки.
#include <array>

// Комментарий к строки.
namespace ittop {

// Комментарий к строки.
namespace {

// Комментарий к строки.
bool is_ascii_digit(char ch) noexcept {
    return ch >= '0' && ch <= '9';
// Комментарий к строки.
}

// Комментарий к строки.
bool contains_control_chars(std::string_view text, bool forbid_pipe) noexcept {
    // Комментарий к строки.
    for (char ch : text) {
        // Комментарий к строки.
        if (ch == '\0' || ch == '\r' || ch == '\n') {
            return true;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        if (forbid_pipe && ch == '|') {
            return true;
        // Комментарий к строки.
        }
    // Комментарий к строки.
    }
    return false;
// Комментарий к строки.
}

// Комментарий к строки.
bool is_continuation_byte(unsigned char byte) noexcept {
    return (byte & 0xC0u) == 0x80u;
// Комментарий к строки.
}

// Комментарий к строки.
}

// Комментарий к строки.
std::string_view packet_type_to_string(PacketType type) noexcept {
    // Комментарий к строки.
    switch (type) {
    // Комментарий к строки.
    case PacketType::Hello:
        return "HELLO";
    // Комментарий к строки.
    case PacketType::Bye:
        return "BYE";
    // Комментарий к строки.
    case PacketType::Msg:
        return "MSG";
    // Комментарий к строки.
    case PacketType::Ack:
        return "ACK";
    // Комментарий к строки.
    }
    return "";
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<PacketType> parse_packet_type(std::string_view text) noexcept {
    // Комментарий к строки.
    if (text == "HELLO") {
        return PacketType::Hello;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    if (text == "BYE") {
        return PacketType::Bye;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    if (text == "MSG") {
        return PacketType::Msg;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    if (text == "ACK") {
        return PacketType::Ack;
    // Комментарий к строки.
    }
    return std::nullopt;
// Комментарий к строки.
}

// Комментарий к строки.
bool is_type_allowed(PacketType type, Transport transport) noexcept {
    // Комментарий к строки.
    if (transport == Transport::Udp) {
        return type == PacketType::Hello || type == PacketType::Bye;
    // Комментарий к строки.
    }
    return type == PacketType::Msg || type == PacketType::Ack;
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<std::size_t> count_utf8_codepoints(std::string_view text) noexcept {
    // Комментарий к строки.
    std::size_t count = 0;
    // Комментарий к строки.
    std::size_t i = 0;

    // Комментарий к строки.
    while (i < text.size()) {
        // Комментарий к строки.
        const unsigned char b0 = static_cast<unsigned char>(text[i]);

        // Комментарий к строки.
        if (b0 <= 0x7Fu) {
            // Комментарий к строки.
            i += 1;
        // Комментарий к строки.
        } else if ((b0 & 0xE0u) == 0xC0u) {
            // Комментарий к строки.
            if (i + 1 >= text.size()) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
            // Комментарий к строки.
            if (!is_continuation_byte(b1)) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            const std::uint32_t cp =
                // Комментарий к строки.
                (static_cast<std::uint32_t>(b0 & 0x1Fu) << 6) |
                // Комментарий к строки.
                static_cast<std::uint32_t>(b1 & 0x3Fu);
            // Комментарий к строки.
            if (cp < 0x80u) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            i += 2;
        // Комментарий к строки.
        } else if ((b0 & 0xF0u) == 0xE0u) {
            // Комментарий к строки.
            if (i + 2 >= text.size()) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
            // Комментарий к строки.
            const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
            // Комментарий к строки.
            if (!is_continuation_byte(b1) || !is_continuation_byte(b2)) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            const std::uint32_t cp =
                // Комментарий к строки.
                (static_cast<std::uint32_t>(b0 & 0x0Fu) << 12) |
                // Комментарий к строки.
                (static_cast<std::uint32_t>(b1 & 0x3Fu) << 6) |
                // Комментарий к строки.
                static_cast<std::uint32_t>(b2 & 0x3Fu);
            // Комментарий к строки.
            if (cp < 0x800u || (cp >= 0xD800u && cp <= 0xDFFFu)) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            i += 3;
        // Комментарий к строки.
        } else if ((b0 & 0xF8u) == 0xF0u) {
            // Комментарий к строки.
            if (i + 3 >= text.size()) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
            // Комментарий к строки.
            const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
            // Комментарий к строки.
            const unsigned char b3 = static_cast<unsigned char>(text[i + 3]);
            // Комментарий к строки.
            if (!is_continuation_byte(b1) || !is_continuation_byte(b2) || !is_continuation_byte(b3)) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            const std::uint32_t cp =
                // Комментарий к строки.
                (static_cast<std::uint32_t>(b0 & 0x07u) << 18) |
                // Комментарий к строки.
                (static_cast<std::uint32_t>(b1 & 0x3Fu) << 12) |
                // Комментарий к строки.
                (static_cast<std::uint32_t>(b2 & 0x3Fu) << 6) |
                // Комментарий к строки.
                static_cast<std::uint32_t>(b3 & 0x3Fu);
            // Комментарий к строки.
            if (cp < 0x10000u || cp > 0x10FFFFu) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            i += 4;
        // Комментарий к строки.
        } else {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        ++count;
    // Комментарий к строки.
    }

    return count;
// Комментарий к строки.
}

// Комментарий к строки.
bool is_valid_sender_id(std::string_view sender_id) noexcept {
    // Комментарий к строки.
    if (sender_id.empty()) {
        return false;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    std::size_t i = 0;
    // Комментарий к строки.
    while (i < sender_id.size() && is_ascii_digit(sender_id[i])) {
        // Комментарий к строки.
        ++i;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    if (i == 0) {
        return false;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    if (i == sender_id.size()) {
        return true;
    // Комментарий к строки.
    }

    // Комментарий к строки.
    if (sender_id[i] != '_') {
        return false;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    ++i;
    // Комментарий к строки.
    if (i == sender_id.size()) {
        return false;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    while (i < sender_id.size()) {
        // Комментарий к строки.
        if (!is_ascii_digit(sender_id[i])) {
            return false;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        ++i;
    // Комментарий к строки.
    }
    return true;
// Комментарий к строки.
}

// Комментарий к строки.
bool is_valid_nickname(std::string_view nickname) noexcept {
    // Комментарий к строки.
    if (contains_control_chars(nickname, true)) {
        return false;
    // Комментарий к строки.
    }
    // Комментарий к строки.
    const auto codepoints = count_utf8_codepoints(nickname);
    // Комментарий к строки.
    if (!codepoints.has_value()) {
        return false;
    // Комментарий к строки.
    }
    return *codepoints >= kMinNickCodepoints && *codepoints <= kMaxNickCodepoints;
// Комментарий к строки.
}

// Комментарий к строки.
bool is_valid_msg_payload(std::string_view payload) noexcept {
    // Комментарий к строки.
    if (payload.empty()) {
        return false;
    // Комментарий к строки.
    }
    return !contains_control_chars(payload, false);
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<std::string> build_packet(const Packet& packet, Transport transport) noexcept {
    // Комментарий к строки.
    try {
        // Комментарий к строки.
        if (!is_type_allowed(packet.type, transport)) {
            return std::nullopt;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        if (!is_valid_sender_id(packet.sender_id) || !is_valid_nickname(packet.nickname)) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        if (packet.type == PacketType::Msg) {
            // Комментарий к строки.
            if (!is_valid_msg_payload(packet.payload)) {
                return std::nullopt;
            // Комментарий к строки.
            }
        // Комментарий к строки.
        } else if (!packet.payload.empty()) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        const std::string_view type_str = packet_type_to_string(packet.type);
        // Комментарий к строки.
        const std::size_t suffix_len = (transport == Transport::Tcp) ? 1 : 0;
        // Комментарий к строки.
        const std::size_t total_len =
            // Комментарий к строки.
            kSignature.size() + 1 + kVersion.size() + 1 + type_str.size() + 1 +
            // Комментарий к строки.
            packet.sender_id.size() + 1 + packet.nickname.size() + 1 +
            // Комментарий к строки.
            packet.payload.size() + suffix_len;

        // Комментарий к строки.
        if (total_len > kMaxPacketBytes) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        std::string result;
        // Комментарий к строки.
        result.reserve(total_len);
        // Комментарий к строки.
        result.append(kSignature);
        // Комментарий к строки.
        result.push_back('|');
        // Комментарий к строки.
        result.append(kVersion);
        // Комментарий к строки.
        result.push_back('|');
        // Комментарий к строки.
        result.append(type_str);
        // Комментарий к строки.
        result.push_back('|');
        // Комментарий к строки.
        result.append(packet.sender_id);
        // Комментарий к строки.
        result.push_back('|');
        // Комментарий к строки.
        result.append(packet.nickname);
        // Комментарий к строки.
        result.push_back('|');
        // Комментарий к строки.
        result.append(packet.payload);
        // Комментарий к строки.
        if (transport == Transport::Tcp) {
            // Комментарий к строки.
            result.push_back('\n');
        // Комментарий к строки.
        }
        return result;
    // Комментарий к строки.
    } catch (...) {
        return std::nullopt;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<std::string> build_hello(std::string_view sender_id, std::string_view nickname) noexcept {
    // Комментарий к строки.
    try {
        return build_packet(
            // Комментарий к строки.
            Packet{PacketType::Hello, std::string(sender_id), std::string(nickname), {}},
            // Комментарий к строки.
            Transport::Udp);
    // Комментарий к строки.
    } catch (...) {
        return std::nullopt;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<std::string> build_bye(std::string_view sender_id, std::string_view nickname) noexcept {
    // Комментарий к строки.
    try {
        return build_packet(
            // Комментарий к строки.
            Packet{PacketType::Bye, std::string(sender_id), std::string(nickname), {}},
            // Комментарий к строки.
            Transport::Udp);
    // Комментарий к строки.
    } catch (...) {
        return std::nullopt;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<std::string> build_msg(std::string_view sender_id,
                                     // Комментарий к строки.
                                     std::string_view nickname,
                                     // Комментарий к строки.
                                     std::string_view text) noexcept {
    // Комментарий к строки.
    try {
        return build_packet(
            // Комментарий к строки.
            Packet{PacketType::Msg, std::string(sender_id), std::string(nickname), std::string(text)},
            // Комментарий к строки.
            Transport::Tcp);
    // Комментарий к строки.
    } catch (...) {
        return std::nullopt;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<std::string> build_ack(std::string_view sender_id, std::string_view nickname) noexcept {
    // Комментарий к строки.
    try {
        return build_packet(
            // Комментарий к строки.
            Packet{PacketType::Ack, std::string(sender_id), std::string(nickname), {}},
            // Комментарий к строки.
            Transport::Tcp);
    // Комментарий к строки.
    } catch (...) {
        return std::nullopt;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<Packet> parse_packet(std::string_view raw, Transport transport) noexcept {
    // Комментарий к строки.
    try {
        // Комментарий к строки.
        if (raw.empty() || raw.size() > kMaxPacketBytes) {
            return std::nullopt;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        if (raw.find('\0') != std::string_view::npos) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        if (transport == Transport::Tcp) {
            // Комментарий к строки.
            if (raw.back() != '\n') {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            raw.remove_suffix(1);
        // Комментарий к строки.
        }

        // Комментарий к строки.
        if (raw.find('\r') != std::string_view::npos || raw.find('\n') != std::string_view::npos) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        std::array<std::size_t, 5> sep{};
        // Комментарий к строки.
        std::size_t search_pos = 0;
        // Комментарий к строки.
        for (std::size_t i = 0; i < sep.size(); ++i) {
            // Комментарий к строки.
            const std::size_t found = raw.find('|', search_pos);
            // Комментарий к строки.
            if (found == std::string_view::npos) {
                return std::nullopt;
            // Комментарий к строки.
            }
            // Комментарий к строки.
            sep[i] = found;
            // Комментарий к строки.
            search_pos = found + 1;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        const std::string_view sig = raw.substr(0, sep[0]);
        // Комментарий к строки.
        const std::string_view ver = raw.substr(sep[0] + 1, sep[1] - sep[0] - 1);
        // Комментарий к строки.
        const std::string_view type_sv = raw.substr(sep[1] + 1, sep[2] - sep[1] - 1);
        // Комментарий к строки.
        const std::string_view sender_id = raw.substr(sep[2] + 1, sep[3] - sep[2] - 1);
        // Комментарий к строки.
        const std::string_view nickname = raw.substr(sep[3] + 1, sep[4] - sep[3] - 1);
        // Комментарий к строки.
        const std::string_view payload = raw.substr(sep[4] + 1);

        // Комментарий к строки.
        if (sig != kSignature || ver != kVersion) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        const auto type = parse_packet_type(type_sv);
        // Комментарий к строки.
        if (!type.has_value() || !is_type_allowed(*type, transport)) {
            return std::nullopt;
        // Комментарий к строки.
        }
        // Комментарий к строки.
        if (!is_valid_sender_id(sender_id) || !is_valid_nickname(nickname)) {
            return std::nullopt;
        // Комментарий к строки.
        }

        // Комментарий к строки.
        if (*type == PacketType::Msg) {
            // Комментарий к строки.
            if (!is_valid_msg_payload(payload)) {
                return std::nullopt;
            // Комментарий к строки.
            }
        // Комментарий к строки.
        } else if (!payload.empty()) {
            return std::nullopt;
        // Комментарий к строки.
        }

        return Packet{
            // Комментарий к строки.
            *type,
            // Комментарий к строки.
            std::string(sender_id),
            // Комментарий к строки.
            std::string(nickname),
            // Комментарий к строки.
            std::string(payload)
        // Комментарий к строки.
        };
    // Комментарий к строки.
    } catch (...) {
        return std::nullopt;
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
}
