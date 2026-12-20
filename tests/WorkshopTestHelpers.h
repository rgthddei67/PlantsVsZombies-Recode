#pragma once
#include <nlohmann/json.hpp>

/** 重试必须精确回滚整个波前基地，唯一新增的数据是本波已承诺的名单、编队和随机状态。 */
inline nlohmann::json ExpectedWorkshopRetry(nlohmann::json planning, const nlohmann::json& assault) {
    const auto& state = assault.at("state");
    planning.at("state")["retryRoster"] = {{"challenge", state.at("waveChallenge")}, {"optionalSiege", state.at("optionalSiege")},
        {"spawnRandom", state.at("spawnRandom")}, {"assaultTypes", state.at("assaultTypes")}, {"formations", state.at("formations")}};
    return planning;
}
