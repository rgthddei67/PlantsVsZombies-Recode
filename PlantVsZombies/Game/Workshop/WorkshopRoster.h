#pragma once
#include "Workshop.h"
#include "Game/Plant/PlantType.h"
#include "Game/Zombie/ZombieType.h"
#include "Game/Board/WaveSpawnRules.h"
#include <algorithm>
#include <string_view>
#include <limits>

namespace Workshop {
/** 工坊独立购买表；不读取冒险解锁，价格只用于本模式。 */
struct PlantDefinition {
    PlantType type;
    const char* key;
    const char* name;
    const std::string& Role() const;
    int cost;
    int unlockWave;
    Ammo ammo;
    bool upgrades;
    Blueprint blueprint = Blueprint::Count;
};
inline constexpr std::array<PlantDefinition, 17> Plants{{
    {PlantType::PLANT_PEASHOOTER, "pea", "豌豆射手", ShooterCost, 0, Ammo::Pea, true},
    {PlantType::PLANT_SNOWPEA, "snowpea", "寒冰射手", IceShooterCost, 3, Ammo::Ice, true},
    {PlantType::PLANT_WALLNUT, "wallnut", "坚果", 50, 2, Ammo::Count, false},
    {PlantType::PLANT_ELITE_SCAREDYSHROOM, "elite_scaredy", "精英胆小菇", 200, 4, Ammo::Spore, false},
    {PlantType::PLANT_MELONPULT, "melon", "西瓜投手", 300, 5, Ammo::Melon, true},
    {PlantType::PLANT_TALLNUT, "tallnut", "高坚果", 125, 7, Ammo::Count, false},
    {PlantType::PLANT_WINTERMELON, "wintermelon", "冰瓜", 350, 8, Ammo::IceMelon, true},
    {PlantType::PLANT_ICESTORAGENUT, "ice_nut", "冰仓坚果", 300, 10, Ammo::Count, false},
    {PlantType::PLANT_GATLINGPEA, "heavy_gatling", "重装机枪射手", HeavyGatlingCost, BlueprintUnlockWaves[static_cast<int>(Blueprint::HeavyGatling)], Ammo::Pea, true, Blueprint::HeavyGatling},
    {PlantType::PLANT_TORCHWOOD, "blaze_torch", "炽焰树桩", BlazeTorchCost, BlueprintUnlockWaves[static_cast<int>(Blueprint::BlazeTorch)], Ammo::Count, false, Blueprint::BlazeTorch},
    {PlantType::PLANT_MAGNETSHROOM, "rapid_magnet", "强磁菇", 200, BlueprintUnlockWaves[static_cast<int>(Blueprint::RapidMagnet)], Ammo::Count, false, Blueprint::RapidMagnet},
    {PlantType::PLANT_THREEPEATER, "heavy_threepeater", "重装三线射手", 450, BlueprintUnlockWaves[static_cast<int>(Blueprint::HeavyThreepeater)], Ammo::Pea, true, Blueprint::HeavyThreepeater},
    {PlantType::PLANT_MENDINGCOTTON, "emergency_cotton", "急救棉花", 250, BlueprintUnlockWaves[static_cast<int>(Blueprint::EmergencyCotton)], Ammo::RepairKit, false, Blueprint::EmergencyCotton},
    {PlantType::PLANT_UMBRELLA, "umbrella", "叶子保护伞", 100, 21, Ammo::Count, false}, // 投篮车第 20 波首发，留出两波无伞防守
    {PlantType::PLANT_SQUASH, "spring_squash", "弹簧倭瓜", 200, BlueprintUnlockWaves[static_cast<int>(Blueprint::SpringSquash)], Ammo::RepairKit, false, Blueprint::SpringSquash},
    {PlantType::PLANT_DEEPWINTERMELON, "deep_wintermelon", "深寒冰瓜", 350, BlueprintUnlockWaves[static_cast<int>(Blueprint::DeepWinterMelon)], Ammo::IceMelon, true, Blueprint::DeepWinterMelon},
    {PlantType::PLANT_PUMPKINSHELL, "pumpkin", "南瓜头", 100, BlueprintUnlockWaves[static_cast<int>(Blueprint::Pumpkin)], Ammo::Count, false, Blueprint::Pumpkin}
}}; // cost 单位阳光，unlockWave 为必须守住的波数；每格同时允许一株主植物和一个南瓜头
inline const PlantDefinition* FindPlant(PlantType type) {
    for (const auto& plant : Plants) if (plant.type == type) return &plant;
    return nullptr;
}
inline const PlantDefinition* FindPlant(std::string_view key) {
    for (const auto& plant : Plants) if (plant.key == key) return &plant;
    return nullptr;
}
inline bool PlantUnlocked(const World& world, const PlantDefinition& plant) {
    return world.CompletedWaves() >= plant.unlockWave && (plant.blueprint == Blueprint::Count || world.Tasks().Has(plant.blueprint));
}
inline int PlantCost(const World& world, const PlantDefinition& plant) {
    return world.Tasks().FreeUses(plant.blueprint) > 0 ? 0 : plant.cost;
}

inline bool CanRetrofit(PlantType type) {
    return type == PlantType::PLANT_GATLINGPEA || type == PlantType::PLANT_WINTERMELON
        || type == PlantType::PLANT_DEEPWINTERMELON || type == PlantType::PLANT_PUMPKINSHELL
        || type == PlantType::PLANT_MAGNETSHROOM || type == PlantType::PLANT_ICESTORAGENUT;
}

/** 首尾出兵时刻沿用的参考数量，也是旧版普通波的累计出兵数。wave 从 1 开始。 */
inline constexpr int AssaultPacingCount(int wave) {
    return 5 + 2 * std::clamp(wave - 1, 0, 50);
}

/** 每波新排入名单的基础只数，挑战倍率由开波事务应用。 */
inline constexpr int BaseAssaultCount(int wave, bool legacyAssault = false) {
    constexpr std::array earlyCounts{3, 4, 6, 8, 10, 12, 15, 18}; // 第 1～8 波的普通袭击只数，给开局产线留出补弹时间
    if (!legacyAssault && wave >= 1 && wave <= static_cast<int>(earlyCounts.size())) return earlyCounts[wave - 1];
    if (legacyAssault || wave <= 40) return AssaultPacingCount(wave);
    // 第41波每波加3只，之后每十波再多加1只，直到每波加8只。
    int total = 83 + 3 * (wave - 40);
    for (int threshold = 50; threshold <= 90; threshold += 10)
        total += std::max(0, wave - threshold);
    return total;
}

/** 存档中可接受的排期规模，覆盖旧名单和当前波型、委托倍率的最大组合。 */
inline constexpr int AssaultSaveCountLimit(int wave) {
    return std::max(LegacyMaxAssaultSpawns, (BaseAssaultCount(wave) + 1) * 8);
}

struct Threat {
    int wave; ZombieType type; const char* name;
    int period, slot; // period 同时表达新池稀有度；slot 仅用于旧版定表迁移，零基序号
    int debutSlot = -1; // 非负时首次登场整波只使用这一个出兵序号
};
inline constexpr std::array<Threat, 8> LegacyThreats{{
    {3, ZombieType::ZOMBIE_TRAFFIC_CONE, "路障", 4, 3}, {5, ZombieType::ZOMBIE_NEWSPAPER, "报纸", 6, 5},
    {7, ZombieType::ZOMBIE_BUCKET, "铁桶", 8, 7}, {8, ZombieType::ZOMBIE_FOOTBALL, "橄榄球", 8, 3},
    {14, ZombieType::ZOMBIE_GARGANTUAR, "巨人", 18, 9, 4}, {18, ZombieType::ZOMBIE_HEALER, "急救员", 16, 12},
    {22, ZombieType::ZOMBIE_CRYSTAL_DRUMMER, "震晶鼓手", 20, 16}, {26, ZombieType::ZOMBIE_ADAPTIVE_HELMET, "适应头盔", 14, 10}
}}; // wave 是首次登场波次，顺序也表示重合时的替换优先级；预告与正式出兵共用

inline constexpr std::array<Threat, 37> Threats{{
    LegacyThreats[0], LegacyThreats[1], LegacyThreats[2], LegacyThreats[3],
    {9, ZombieType::ZOMBIE_DOOR, "铁门", 8, 0},
    {10, ZombieType::ZOMBIE_POLEVAULTER, "撑杆", 8, 0},
    {12, ZombieType::ZOMBIE_DANCER, "舞王", 14, 0}, LegacyThreats[4],
    {16, ZombieType::ZOMBIE_LADDER, "扶梯", 12, 0}, LegacyThreats[5],
    {20, ZombieType::ZOMBIE_CATAPULT, "投篮", 16, 0}, LegacyThreats[6],
    {24, ZombieType::ZOMBIE_POGO, "跳跳", 14, 0}, LegacyThreats[7],
    {28, ZombieType::ZOMBIE_ELITE_POLEVAULTER, "精英撑杆", 16, 0},
    {30, ZombieType::ZOMBIE_ELITE_CATAPULT, "精英投篮", 20, 0},
    {32, ZombieType::ZOMBIE_JACK_IN_THE_BOX, "小丑", 16, 0},
    {34, ZombieType::ZOMBIE_FASTPAPER, "加强报纸", 12, 0},
    {34, ZombieType::ZOMBIE_POLAR_CLOCKMAKER, "极夜钟匠", 24, 0},
    {36, ZombieType::ZOMBIE_REINFORCED_DOOR, "加固铁门", 16, 0},
    {38, ZombieType::ZOMBIE_PINK_FOOTBALL, "粉色橄榄球", 18, 0},
    {39, ZombieType::ZOMBIE_GILDED_ZAMBONI, "鎏金冰车", 24, 0},
    {40, ZombieType::ZOMBIE_ELITE_LADDER, "精英扶梯", 20, 0},
    {42, ZombieType::ZOMBIE_ELITE_POGO, "精英跳跳", 20, 0},
    {44, ZombieType::ZOMBIE_REDEYE_GARGANTUAR, "红眼巨人", 24, 0},
    {46, ZombieType::ZOMBIE_PRESSURE_SHOOTER, "气压射手", 24, 0},
    {48, ZombieType::ZOMBIE_SLUDGE, "淤泥", 24, 0},
    {50, ZombieType::ZOMBIE_CRYSTAL_HORN_MINER, "晶角矿工", 24, 0},
    {52, ZombieType::ZOMBIE_ELITE_JACK_IN_THE_BOX, "精英小丑", 24, 0},
    {54, ZombieType::ZOMBIE_LOTUS_PARASOL, "荷伞", 24, 0},
    {56, ZombieType::ZOMBIE_PRESSURE_GUARD, "承压护卫", 24, 0},
    {58, ZombieType::ZOMBIE_FLOOD_MORTAR, "蓄洪", 24, 0},
    {60, ZombieType::ZOMBIE_SNOW_BURROW, "潜雪", 24, 0},
    {62, ZombieType::ZOMBIE_BUNGEE, "蹦极", 24, 0},
    {64, ZombieType::ZOMBIE_AURORA_PRIEST, "极光祭司", 24, 0},
    {66, ZombieType::ZOMBIE_FASTBUCKET, "狂暴铁桶", 24, 0},
    {68, ZombieType::ZOMBIE_ELITE_DANCER, "精英舞王", 24, 0}
}}; // period 保留为混编稀有度：越大越少；首次登场固定一只，其后进入随机池

struct EnemyChoice { int id; const char* name; };
/** 选项顺序仅供展示。存档保存类型本身，出兵表扩充或重排不会把目标改成别的兵种。 */
inline constexpr auto EnemyChoices = [] {
    std::array<EnemyChoice, 6 + Elites.size() + Threats.size()> choices{};
    int n = 0;
    choices[n++] = {HeavyEnemies,"所有重型"};
    choices[n++] = {EliteEnemies,"工坊精英"};
    choices[n++] = {AnyEnemy,"任意敌人"};
    for (const auto& elite : Elites) choices[n++] = {static_cast<int>(elite.type),elite.name};
    choices[n++] = {static_cast<int>(ZombieType::ZOMBIE_NORMAL),"普通僵尸"};
    choices[n++] = {static_cast<int>(ZombieType::ZOMBIE_IMP),"小鬼"};
    choices[n++] = {static_cast<int>(ZombieType::ZOMBIE_BACKUP_DANCER),"伴舞"};
    for (const auto& threat : Threats) choices[n++] = {static_cast<int>(threat.type),threat.name};
    return choices;
}();

constexpr const char* EnemyName(int id) {
    for (const auto& choice : EnemyChoices) if (choice.id == id) return choice.name;
    return nullptr;
}

/** 同波首发逐种核对，旧名单可能只包含其中一部分。 */
inline ThreatPreview NextThreatPreview(int completedWaves, const std::vector<int>* committed = nullptr) {
    ThreatPreview preview;
    for (const auto& threat : Threats) {
        if (threat.wave <= completedWaves) continue;
        if (preview.wave != 0 && threat.wave != preview.wave) break;
        if (committed && threat.wave == completedWaves + 1
            && std::find(committed->begin(), committed->end(), static_cast<int>(threat.type)) == committed->end()) continue;
        preview.wave = threat.wave;
        if (!preview.names.empty()) preview.names += "、";
        preview.names += threat.name;
    }
    if (!preview.wave) for (const auto& e : Elites) {
        if (e.debut <= completedWaves) continue;
        if (committed && e.debut == completedWaves + 1
            && std::find(committed->begin(), committed->end(), static_cast<int>(e.type)) == committed->end()) continue;
        return {e.debut, e.name};
    }
    return preview;
}

/** 整波总量与各品种上限共用未取整的增兵倍率，避免从已取整的总只数反推。 */
struct AssaultScale {
    int millionths = 1'000'000; // 快攻、围攻和攻坚的三个百分数连乘，含委托数量倍率
    constexpr int Apply(int base) const {
        return static_cast<int>((static_cast<std::int64_t>(base) * millionths + 500'000) / 1'000'000);
    }
};

/** 每次进攻排入名单的累计上限，跨波残兵和现场召唤不占名额。 */
inline constexpr int ThreatWaveLimit(ZombieType type, AssaultScale scale) {
    switch (type) {
    case ZombieType::ZOMBIE_GILDED_ZAMBONI: return scale.Apply(WaveSpawnRules::kGildedZamboniMaxPerWave);
    case ZombieType::ZOMBIE_ELITE_DANCER: return scale.Apply(WaveSpawnRules::kEliteDancerMaxPerWave);
    default: return std::numeric_limits<int>::max();
    }
}

/** 仅供 v7 正在进行的袭击迁移，保持旧档已经承诺的后续编成。 */
inline ZombieType SpawnType(int wave, int number) {
    auto type = ZombieType::ZOMBIE_NORMAL;
    for (const auto& threat : LegacyThreats) {
        if (wave < threat.wave) continue;
        const bool chosen = wave == threat.wave && threat.debutSlot >= 0
            ? number == threat.debutSlot : number % threat.period == threat.slot;
        if (chosen) type = threat.type;
    }
    return type;
}

/** 每波一次性抽选：普通僵尸固定保留，首次开放品种保证一只；结果必须随本波保存。 */
inline std::vector<int> RollAssaultTypes(int wave, int count, std::uint32_t& random, int eliteWeight = 1, AssaultScale scale = {}) {
    constexpr int kNormalWeight = 12; // 前期随机名额的普通僵尸权重，另每三只保留一只普通
    constexpr int kMixStartWave = 20, kMixEndWave = 30; // 此区间逐步降低额外普通权重，成熟池约三分之一普通
    constexpr int kMatureNormalWeight = 1; // 保留少量普通随机候选，让精锐挑战的特殊权重倍率仍能提高占比
    const int normalWeight = std::max(kMatureNormalWeight, kNormalWeight * std::clamp(kMixEndWave - wave, 0, kMixEndWave - kMixStartWave) / (kMixEndWave - kMixStartWave));
    auto next = [&] { random ^= random << 13; random ^= random >> 17; random ^= random << 5; return random; };
    std::vector<int> result(count, static_cast<int>(ZombieType::ZOMBIE_NORMAL));
    std::array<int, Threats.size()> remaining{};
    for (size_t t = 0; t < Threats.size(); ++t) {
        if (Threats[t].wave < wave) remaining[t] = ThreatWaveLimit(Threats[t].type, scale);
    }
    int debutSlot = std::min(4, count - 1);
    for (size_t t = 0; t < Threats.size() && count > 1; ++t) if (Threats[t].wave == wave) {
        // 同波多种首发各占独立名额；不覆盖已放入的首发或每三只保留的普通。
        while (debutSlot < count && debutSlot % 3 == 0) ++debutSlot;
        if (debutSlot >= count) break;
        result[debutSlot++] = static_cast<int>(Threats[t].type);
    }
    for (int i = 0; i < count; ++i) {
        if (i % 3 == 0 || result[i] != static_cast<int>(ZombieType::ZOMBIE_NORMAL)) continue;
        int total = normalWeight;
        for (size_t t = 0; t < Threats.size(); ++t) if (remaining[t] > 0)
            total += std::max(1, 24 / Threats[t].period) * eliteWeight;
        if (total == 0) continue;
        int choice = static_cast<int>(next() % total) - normalWeight;
        if (choice < 0) continue;
        for (size_t t = 0; t < Threats.size(); ++t) {
            const auto& threat = Threats[t];
            if (remaining[t] == 0) continue;
            choice -= std::max(1, 24 / threat.period) * eliteWeight;
            if (choice < 0) { result[i] = static_cast<int>(threat.type); --remaining[t]; break; }
        }
    }
    return result;
}
}
