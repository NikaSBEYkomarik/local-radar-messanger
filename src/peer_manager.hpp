// Комментарий к строки.
#pragma once

// Комментарий к строки.
#include <chrono>
// Комментарий к строки.
#include <mutex>
// Комментарий к строки.
#include <optional>
// Комментарий к строки.
#include <string>
// Комментарий к строки.
#include <unordered_map>
// Комментарий к строки.
#include <utility>
// Комментарий к строки.
#include <vector>

// Комментарий к строки.
struct PeerInfo {
    // Комментарий к строки.
    std::string nickname;
    // Комментарий к строки.
    std::string ip;
    // Комментарий к строки.
    std::chrono::steady_clock::time_point last_seen{};
// Комментарий к строки.
};

// Комментарий к строки.
class PeerManager {
// Комментарий к строки.
public:
    // Комментарий к строки.
    void upsert(const std::string& sender_id, const std::string& nickname, const std::string& ip);
    // Комментарий к строки.
    void remove(const std::string& sender_id);
    // Комментарий к строки.
    void remove_expired(std::chrono::seconds timeout);

    // Комментарий к строки.
    std::optional<PeerInfo> find(const std::string& sender_id) const;
    // Комментарий к строки.
    std::vector<std::pair<std::string, PeerInfo>> list_peers() const;

// Комментарий к строки.
private:
    // Комментарий к строки.
    std::unordered_map<std::string, PeerInfo> peers_;
    // Комментарий к строки.
    mutable std::mutex mutex_;
// Комментарий к строки.
};
