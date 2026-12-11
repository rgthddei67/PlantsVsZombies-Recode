#pragma once
#include <format>
#include <string>

namespace Workshop {
/** 每次进入工坊时替换整组文案。Text 返回的引用有效至下次加载。 */
void LoadText(std::string infoFile);
const std::string& Text(const std::string& key);
/** 工具栏余额按可用整阳光显示，巨额余额缩写以预留生命与波次信息的位置。 */
std::string CompactSun(double amount);

/** 用当前玩法数值填充 info.txt 中的格式串。缺键或无效格式在界面上显示对应资源键。 */
std::string FormatTextArgs(const std::string& key, std::format_args args);
template<class... Args>
std::string FormatText(const std::string& key, const Args&... args) {
    return FormatTextArgs(key, std::make_format_args(args...));
}
}
