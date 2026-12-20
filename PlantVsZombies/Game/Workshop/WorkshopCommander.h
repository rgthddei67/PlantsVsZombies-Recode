#pragma once
#include "WorkshopAssault.h"

namespace Workshop {
inline constexpr int MaxFormations = 3; // 每波指挥官主动调度的配合组上限，不限制自然相遇

/** 在已抽出的正式名单内换位。仅依赖波前种子与上波火力，不推进随机流，不改变精英、首发和普通保留位。 */
FormationOrders ArrangeFormations(const AssaultPlan& plan, std::vector<int>& types, const DefenseRecord& defense,
    std::uint32_t seed, Challenge challenge);
}
