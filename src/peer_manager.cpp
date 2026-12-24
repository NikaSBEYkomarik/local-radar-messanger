// Комментарий к строки.
#include "peer_manager.hpp"

// Комментарий к строки.
#include <algorithm>

// Комментарий к строки.
void PeerManager::upsert(const std::string& sender_id, const std::string& nickname, const std::string& ip) {
    // Комментарий к строки.
    const auto now = std::chrono::steady_clock::now();
    // Комментарий к строки.
    std::lock_guard<std::mutex> lock(mutex_);
    // Комментарий к строки.
    peers_[sender_id] = PeerInfo{nickname, ip, now};
// Комментарий к строки.
}

// Комментарий к строки.
void PeerManager::remove(const std::string& sender_id) {
    // Комментарий к строки.
    std::lock_guard<std::mutex> lock(mutex_);
    // Комментарий к строки.
    peers_.erase(sender_id);
// Комментарий к строки.
}

// Комментарий к строки.
void PeerManager::remove_expired(std::chrono::seconds timeout) {
    // Комментарий к строки.
    const auto now = std::chrono::steady_clock::now();
    // Комментарий к строки.
    std::lock_guard<std::mutex> lock(mutex_);
    // Комментарий к строки.
    for (auto it = peers_.begin(); it != peers_.end();) {
        // Комментарий к строки.
        if (now - it->second.last_seen > timeout) {
            // Комментарий к строки.
            it = peers_.erase(it);
        // Комментарий к строки.
        } else {
            // Комментарий к строки.
            ++it;
        // Комментарий к строки.
        }
    // Комментарий к строки.
    }
// Комментарий к строки.
}

// Комментарий к строки.
std::optional<PeerInfo> PeerManager::find(const std::string& sender_id) const {
    // Комментарий к строки.
    std::lock_guard<std::mutex> lock(mutex_);
    // Комментарий к строки.
    const auto it = peers_.find(sender_id);
    // Комментарий к строки.
    if (it == peers_.end()) {
        return std::nullopt;
    // Комментарий к строки.
    }
    return it->second;
// Комментарий к строки.
}

// Комментарий к строки.
std::vector<std::pair<std::string, PeerInfo>> PeerManager::list_peers() const {
    // Комментарий к строки.
    std::vector<std::pair<std::string, PeerInfo>> result;
    // Комментарий к строки.
    {
        // Комментарий к строки.
        std::lock_guard<std::mutex> lock(mutex_);
        // Комментарий к строки.
        result.reserve(peers_.size());
        // Комментарий к строки.
        for (const auto& entry : peers_) {
            // Комментарий к строки.
            result.push_back(entry);
        // Комментарий к строки.
        }
    // Комментарий к строки.
    }
    // Комментарий к строки.
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    // Комментарий к строки.
    });
    return result;
// Комментарий к строки.
}
