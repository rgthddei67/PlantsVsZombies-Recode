#pragma once
#include <string>
#include <string_view>
#include <unordered_map>

/** 解析 info.txt 的 [键] 和多行正文。指定前缀时只返回该组条目，键省略此前缀。 */
std::unordered_map<std::string, std::string> ParseInfoText(std::string content, std::string_view prefix = {});
