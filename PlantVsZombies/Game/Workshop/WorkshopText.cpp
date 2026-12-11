#include "WorkshopText.h"
#include "InfoText.h"
#include <utility>
#include <cmath>

namespace Workshop {
namespace {
std::unordered_map<std::string, std::string> entries;
}

std::string CompactSun(double amount) {
    if (amount >= 1e12) return std::format("{:.2e}", amount);
    if (amount >= 1e8) return std::format("{:.1f}亿", amount / 1e8);
    if (amount >= 1e5) return std::format("{:.1f}万", amount / 1e4);
    return std::format("{:.0f}", std::floor(amount));
}

void LoadText(std::string infoFile) {
    entries = ParseInfoText(std::move(infoFile), "WORKSHOP.");
}

const std::string& Text(const std::string& key) {
    auto& value = entries[key];
    if (value.empty()) value = "[WORKSHOP." + key + "]";
    return value;
}

std::string FormatTextArgs(const std::string& key, std::format_args args) {
    try {
        return std::vformat(Text(key), args);
    } catch (const std::format_error&) {
        return "[WORKSHOP." + key + "]";
    }
}
}
