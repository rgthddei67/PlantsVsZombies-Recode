#pragma once

#include "AdventureProgression.h"
#include <array>
#include <algorithm>

namespace MiniGame {
inline constexpr int LAST_SAVINGS_LEVEL = 2000; // 小游戏独立关卡号，不占用冒险和无尽编号
inline constexpr int BRAWL_LEVEL = 2001; // 复用第十大关冷藏站经济与地图的独立试玩关
inline constexpr int STORM_LEVEL = 2002; // 暴风雨前的宁静，复用雾夜泳池
inline constexpr int STORM_CARD_END = 4 * AdventureProgression::LEVELS_PER_AREA; // 进入 4-9 前的临时卡池，不含通关奖励
inline constexpr const char* STORM_NAME = "暴风雨前的宁静";
inline constexpr int INITIAL_SUN = 3000; // 最后的家底整局唯一阳光预算
inline constexpr int BRAWL_INITIAL_SUN = 3000; // 大混战开局阳光，之后沿用冷藏站正常经济
inline constexpr int STORM_INITIAL_SUN = 1000; // 暴风雨前的宁静新局基础阳光，续局沿用存档余额
inline constexpr int BRAWL_ENEMY_ICE = 850; // 大混战敌方固定初始冰块，不按难度放大
inline constexpr int WAVES = 10; // 清理第十波全部敌人后通关
inline constexpr float PREPARATION_SECONDS = 60.0f; // 首波前可自由布阵的游戏秒数
inline constexpr float WAVE_SECONDS = 35.0f; // 后续波次最长间隔，单位：游戏秒
inline constexpr const char* NAME = "最后的家底";
inline constexpr const char* BRAWL_NAME = "大混战";
inline constexpr std::array<PlantType, 7> CARDS = {
    PlantType::PLANT_PEASHOOTER, PlantType::PLANT_SNOWPEA,
    PlantType::PLANT_REPEATER, PlantType::PLANT_WALLNUT,
    PlantType::PLANT_POTATOMINE, PlantType::PLANT_CHERRYBOMB,
    PlantType::PLANT_SQUASH
};

inline bool IsLastSavings(int level) { return level == LAST_SAVINGS_LEVEL; }
inline bool IsBrawl(int level) { return level == BRAWL_LEVEL; }
inline bool IsStorm(int level) { return level == STORM_LEVEL; }
inline bool IsMiniGame(int level) { return IsLastSavings(level) || IsBrawl(level) || IsStorm(level); }
inline const char* GetName(int level) { return IsStorm(level) ? STORM_NAME : IsBrawl(level) ? BRAWL_NAME : NAME; }
/** 小游戏选卡和正式落种共用门禁，不写玩家解锁。 */
inline bool AllowsPlant(int level, PlantType type) {
    if (IsStorm(level)) {
        if (type == PlantType::PLANT_PEASHOOTER) return true;
        if (type == AdventureProgression::NO_PLANT_REWARD) return false;
        for (int i = 1; i < STORM_CARD_END; ++i)
            if (AdventureProgression::GetPlantReward(i) == type) return true;
        return false;
    }
    return !IsLastSavings(level) || std::find(CARDS.begin(), CARDS.end(), type) != CARDS.end();
}
}
