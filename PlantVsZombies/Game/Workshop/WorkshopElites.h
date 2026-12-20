#pragma once
#include "../Zombie/ZombieType.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace Workshop {
inline constexpr float StandardEntry = 1.725f; // 常规入场点距最右列中心的格数，当前草坪为 x=1060
inline constexpr float MarshalEntry = .92f; // 铸帅先于军门亮旗，距最右列中心的格数
inline constexpr int EliteContractWave = 70; // 新签战斗委托改派精英的首个目标波
inline constexpr int VanguardWave = 150; // 协攻首次生效的目标波，已签单沿用旧排期
inline constexpr int MaxWaveElites = 7; // 自然与点名合计，单波累计上限
inline constexpr int MarshalNaturalWave = 100; // 万军铸帅开始参与自然抽取的波次，不抢占首发
inline constexpr unsigned MarshalChance = 10; // 每个非首发自然名额成为铸帅的百分比
inline constexpr int MaxWaveMarshals = 2; // 每波自然与点名合计，不限制跨波残留和麾下部队
inline constexpr int HeavyOrderInterval = 10; // 铸帅自然登场后每隔多少波多一轮重装增援
inline constexpr int MaxHeavyOrders = 3; // 每名铸帅起手的重装军令上限，后续始终可以召集步兵
inline constexpr float HardContractHealth = 1.5f; // 普通精英档困难委托的点名血甲倍率
inline constexpr float VanguardHealth = 1.25f; // 困难协攻中自然精英的血甲倍率，不传给援兵
inline constexpr float VanguardTargetHealth = 2.25f; // 困难协攻中点名精英的总血甲倍率
inline constexpr float VanguardGap = 4.f; // 同路两名精英的目标出场间隔，游戏秒
inline constexpr float ToolLead = 1.2f, ToolWarning = 2.8f; // 截料和吹号的进场、预警时间，游戏秒
inline constexpr int CrewLimit = 6; // 每次号角至多鼓舞的同路非精英数
inline constexpr float FirstMarch = 1.5f, FlagWindup = 1.5f; // 铸帅首令前行军和举旗时间，游戏秒
inline constexpr float SupplyCutSeconds = 5.f; // 截料工截断本路装填口补给的游戏秒数，已有库存仍可动用

/** 控制重兵的出场阶段，不限制发令次数、兵数或场上存量。 */
constexpr int MarshalHeavyOrders(int wave) {
    if (wave < MarshalNaturalWave) return 0;
    return std::min(MaxHeavyOrders, 1 + (wave - MarshalNaturalWave) / HeavyOrderInterval);
}

struct EliteDefinition {
    ZombieType type;
    const char* name;
    int debut; // 保底首发波；0 表示不进常规轮换，铸帅另走概率抽取
};
// 顺序也是玩家图鉴的永久位号；只能向末尾追加。
inline constexpr std::array<EliteDefinition, 7> Elites{{
    {ZombieType::ZOMBIE_RIVET_SHIELD, "铆盾工", 72},
    {ZombieType::ZOMBIE_LINE_CUTTER, "截料工", 85},
    {ZombieType::ZOMBIE_WALL_BREAKER, "破壁锤手", 100},
    {ZombieType::ZOMBIE_OVERDRIVE_FOREMAN, "超频领班", 0},
    {ZombieType::ZOMBIE_ARMORED_FORKLIFT, "装甲叉车", 0},
    {ZombieType::ZOMBIE_FURNACE_GIANT, "熔炉巨尸", 0},
    {ZombieType::ZOMBIE_LEGION_MARSHAL, "万军铸帅", 0},
}};
constexpr const EliteDefinition* FindElite(ZombieType type) {
    for (const auto& e : Elites) if (e.type == type) return &e;
    return nullptr;
}
constexpr unsigned EncounterBit(ZombieType type) {
    for (std::size_t i = 0; i < Elites.size(); ++i) if (Elites[i].type == type) return 1u << i;
    return 0;
}

/** 百分骰取值 0～99。分阶段截顶，多出的概率归本阶段上限。 */
constexpr int NaturalEliteCount(int wave, unsigned roll) {
    if (wave < Elites[0].debut) return 0;
    if (wave == Elites[0].debut || roll < 20) return 1;
    if (wave < Elites[1].debut || roll < 65) return 2;
    if (wave < Elites[2].debut || roll < 88) return 3;
    return roll < 98 ? 4 : 5;
}

struct EliteSchedule {
    struct Entry { ZombieType type; int ordinal; };
    std::array<Entry, MaxWaveElites> entries{};
    int count = 0;
    /** 指定序号替换原名额，不改变本波时长、路线、普通保留位或既有首发。 */
    void Apply(std::vector<int>& roster) const {
        for (int i = 0; i < count; ++i) roster[entries[i].ordinal] = static_cast<int>(entries[i].type);
    }
};
}
