#include "WorkshopText.h"
#include "InfoText.h"
#include <utility>

namespace Workshop {
namespace {
std::unordered_map<std::string, std::string> entries;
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
