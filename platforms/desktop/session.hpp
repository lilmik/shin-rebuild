#pragma once
#include "game/progress_save.hpp"
#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>

namespace shin::desktop {
inline int parse_number(std::string_view text, int minimum, int maximum) {
    if (text.empty()) throw std::invalid_argument("Missing integer");
    int value = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end ||
        value < minimum || value > maximum) {
        throw std::invalid_argument("Expected an integer in range " +
                                    std::to_string(minimum) + ".." + std::to_string(maximum));
    }
    return value;
}

// Fresh sessions keep all progress in memory, including retries on exit.
class SessionProgress : public ProgressSave {
    const std::filesystem::path path_;
public:
    SessionProgress(const std::filesystem::path& path, bool fresh)
        : path_(fresh ? std::filesystem::path{} : path) {
        if (!path_.empty()) load(path_);
    }

    bool persist(std::string& error) const noexcept {
        if (!path_.empty()) return try_save(path_, error);
        error.clear();
        return true;
    }
};
}
