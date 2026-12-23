#pragma once

#include <Geode/Geode.hpp>
#include <filesystem>
#include <string>

// Geode v6 uses asp::fs paths (UTF-8), xdBot uses std::filesystem internally.
namespace paths {
    inline std::string toString(std::filesystem::path const& path) {
        auto str = path.u8string();
        return std::string(str.begin(), str.end());
    }

    inline asp::fs::Path toGeode(std::filesystem::path const& path) {
        return asp::fs::Path(toString(path));
    }

    inline std::filesystem::path fromGeode(asp::fs::Path const& path) {
        auto str = path.string();
        return std::filesystem::path(std::u8string(str.begin(), str.end()));
    }

    inline std::filesystem::path setting(std::string_view key) {
        return fromGeode(geode::Mod::get()->getSettingValue<asp::fs::Path>(key));
    }
}
