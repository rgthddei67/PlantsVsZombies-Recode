#include "InfoText.h"
#include <sstream>
#include <utility>

std::unordered_map<std::string, std::string> ParseInfoText(std::string content, std::string_view prefix)
{
    std::unordered_map<std::string, std::string> entries;
    if (content.starts_with("\xef\xbb\xbf")) content.erase(0, 3);
    std::istringstream input(std::move(content));
    std::string line;
    std::string* value = nullptr;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 2 && line.front() == '[' && line.back() == ']') {
            const std::string_view key(line.data() + 1, line.size() - 2);
            value = nullptr;
            if (key.starts_with(prefix) && key.size() > prefix.size()) {
                value = &entries[std::string(key.substr(prefix.size()))];
                value->clear();
            }
        } else if (value) {
            if (!value->empty()) *value += '\n';
            *value += line;
        }
    }
    for (auto& [key, text] : entries) text.erase(text.find_last_not_of(" \t\r\n") + 1);
    return entries;
}
