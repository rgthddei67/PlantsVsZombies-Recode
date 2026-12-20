#include "Game/Workshop/Workshop.h"
#include "Game/Workshop/WorkshopRoster.h"
#include "Game/Workshop/WorkshopAssault.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
using namespace Workshop;
void Check(bool value, const char* message) {
    if (!value) { std::cerr << "FAILED commissions: " << message << '\n'; std::exit(1); }
}
void Near(float value, float expected, const char* message) { Check(std::abs(value - expected) < .001f, message); }
/** 还原 v14/v15 的八格库存与无奖励编号，波前检查点也使用旧格式。 */
nlohmann::json BeforePumpkin(nlohmann::json save, int version) {
    save["schemaVersion"] = version;
    for (const char* key : {"state", "checkpoint"}) if (save[key].is_object()) {
        auto& tasks = save[key].at("commissions");
        for (const char* inventory : {"blueprints", "freeUses"}) {
            auto& values = tasks.at(inventory);
            values.erase(values.begin() + 8, values.end());
        }
        for (const char* group : {"offers", "active"}) for (auto& task : tasks.at(group))
            if (task["blueprint"] == BlueprintCount) task["blueprint"] = 8;
    }
    return save;
}

void BattleOffer(nlohmann::json& document, Challenge challenge) {
    auto& c = document["state"]["commissions"]["offers"][4];
    c["difficulty"] = DescribeChallenge(challenge).difficulty; c["goal"] = static_cast<int>(CommissionGoal::Battle);
    c["challenge"] = static_cast<int>(challenge); c["target"] = 1; c["remaining"] = 0; c["timeLimit"] = 0;
    c["blueprint"] = BlueprintCount;
}

/** 从接单走到正式排兵，固定种子让两种限额都抽满，同时验证权重与数量独立。 */
void CheckScaledAssaultLimits() {
    auto world = std::make_unique<World>();
    const auto starter = world->Save();
    std::string error;
    auto roll = [&](int wave, Difficulty difficulty, Challenge challenge) {
        auto base = starter;
        base["state"]["completedWaves"] = wave - 1;
        base["state"]["difficulty"] = static_cast<int>(difficulty);
        base["state"]["spawnRandom"] = 22092;
        if (challenge != Challenge::None) BattleOffer(base, challenge);
        Check(world->Load(base, error), "load assault limit fixture");
        if (challenge != Challenge::None) Check(world->AcceptCommission(4), "sign assault limit challenge");
        Check(world->StartAssault(), "start scaled assault");
        return world->Save()["state"]["assaultTypes"].get<std::vector<int>>();
    };
    auto checkLate = [&](int wave, Difficulty difficulty, Challenge challenge, int dancers, int ice) {
        const auto roster = roll(wave, difficulty, challenge);
        Check(std::ranges::count(roster, static_cast<int>(ZombieType::ZOMBIE_ELITE_DANCER)) == dancers,
            "elite dancer cap follows the combined count multiplier");
        Check(std::ranges::count(roster, static_cast<int>(ZombieType::ZOMBIE_GILDED_ZAMBONI)) == ice,
            "gilded zamboni cap follows the combined count multiplier");
    };
    checkLate(121, Difficulty::Normal, Challenge::None, 2, 1);
    checkLate(121, Difficulty::Normal, Challenge::VeteranBlackout, 2, 1);
    checkLate(121, Difficulty::Normal, Challenge::DoubleHorde, 2, 1);
    checkLate(121, Difficulty::Normal, Challenge::TripleHorde, 2, 1);
    checkLate(121, Difficulty::Hard, Challenge::None, 3, 1); // 1.1 × 1.35，冰车上限不能先取整到 2
    checkLate(100, Difficulty::Hard, Challenge::TripleHorde, 4, 2); // 1.35 × 1.6，两段共用名额，委托不再额外翻倍
    checkLate(68, Difficulty::Normal, Challenge::TripleHorde, 1, 3); // 首发只安排一名舞王
    for (const auto c : {Challenge::None, Challenge::DoubleHorde, Challenge::TripleHorde}) {
        const auto roster = roll(8, Difficulty::Hard, c);
        for (const auto type : {ZombieType::ZOMBIE_NEWSPAPER, ZombieType::ZOMBIE_BUCKET})
            Check(std::ranges::count(roster, static_cast<int>(type)) == DescribeChallenge(c).count,
                "opening newspaper and bucket limits scale independently");
        Check(roster.back() == 0, "last hard opening slot stays ordinary");
    }
}

/** 穷举概率分界与所有委托，验证预告、开波、旧合约和重试的名单边界。 */
void CheckWorkshopElites() {
    std::array<int, 6> bins{};
    for (unsigned roll = 0; roll < 100; ++roll) {
        ++bins[NaturalEliteCount(100, roll)];
        Check(!NaturalEliteCount(71, roll) && NaturalEliteCount(72, roll) == 1
            && NaturalEliteCount(84, roll) <= 2 && NaturalEliteCount(99, roll) <= 3, "natural elite unlock caps");
    }
    Check(bins == std::array{0, 20, 45, 23, 10, 2}, "exact natural elite odds");
    Check(MarshalHeavyOrders(99) == 0 && MarshalHeavyOrders(100) == 1 && MarshalHeavyOrders(109) == 1
        && MarshalHeavyOrders(110) == 2 && MarshalHeavyOrders(119) == 2 && MarshalHeavyOrders(120) == 3
        && MarshalHeavyOrders(100000) == 3, "marshal opening armor grows in stages, not troop count");
    for (int d : {1, 2}) for (const auto base : ChallengeCandidates(d, 69)) {
        const auto old = ChallengeAtWave(base, 69);
        Check(ChallengeAtWave(old, 70) == old && !DescribeChallenge(old).TeamSize(), "signed challenge is immutable");
        const auto challenge = ChallengeAtWave(base, 70);
        const auto& rules = DescribeChallenge(challenge);
        Check(rules.TeamSize() == DescribeChallenge(base).mechanisms && rules.difficulty == d
            && rules.health == 1 && rules.movement == 1 && rules.count == 1 && rules.eliteWeight == 1
            && rules.power == 1 && !rules.lockFormation && !rules.noBreach, "neutral elite contract with preserved reward grade");
        for (int wave : {70, 71, 72, 73, 84, 85, 99, 100, 101, 142}) {
            const AssaultPlan plan{wave, Difficulty::Hard, false, false};
            const int total = plan.Count(challenge, false);
            Check(total == plan.Count(Challenge::None, false), "elites occupy existing slots");
            for (unsigned seed = 1; seed <= 256; ++seed) {
                const auto natural = plan.PlanElites(total, Challenge::None, seed);
                const auto combined = plan.PlanElites(total, challenge, seed);
                const bool debut = wave == 72 || wave == 85 || wave == 100;
                Check(combined.count == std::max(int(debut), natural.count - 1) + rules.TeamSize()
                    && combined.count <= MaxWaveElites, "only the first non-debut regular elite can be replaced");
                int previous = 4, assigned = 0, first = 0, marshals = 0;
                for (int i = 0; i < combined.count; ++i) {
                    const auto [type, ordinal] = combined.entries[i];
                    const auto* e = FindElite(type);
                    Check(e && ordinal % 3 && ordinal > previous && ordinal < total && e->debut <= wave, "valid staggered slot");
                    if (e->debut == wave) ++first;
                    const bool marshal = type == ZombieType::ZOMBIE_LEGION_MARSHAL;
                    if (marshal) ++marshals;
                    const bool booked = rules.TeamMember(i, combined.count) >= 0;
                    if (booked) Check(type == rules.team.at(assigned++), "booked team order");
                    else Check(marshal ? wave >= MarshalNaturalWave : e->debut > 0, "eligible natural slots");
                    Near(rules.EliteHealth(i, combined.count), d == 2 && booked ? 1.5f : 1.f, "only named hard elites scale");
                    previous = ordinal;
                }
                Check(first == int(debut) && assigned == rules.TeamSize() && marshals <= 2, "debut, team and per-wave leader limits");
            }
        }
    }
    auto world = std::make_unique<World>();
    auto base = world->Save();
    base["state"]["completedWaves"] = 141;
    BattleOffer(base, Challenge::ArmoredBlitz);
    std::string error;
    Check(world->Load(base, error) && world->AcceptCommission(4), "book late elite team");
    const auto challenge = world->Tasks().Active()[0].challenge;
    const auto forecast = world->AssaultForecast(142, challenge);
    Check(world->StartAssault() && world->RemainingSpawns() == 749 && forecast == world->AssaultForecast(142, challenge),
        "same preview and actual wave on normal base");
    const auto roster = world->Save()["state"]["assaultTypes"];
    world->CutSupply(2); world->Tick(.25f);
    Near(world->SupplyCutRemaining(2), SupplyCutSeconds - .25f, "one lane blocked");
    Near(world->SupplyCutRemaining(1), 0, "other lanes supply normally");
    Check(world->AbandonCommission(0) && world->Load(world->Save(), error), "abandon keeps frozen assault and save");
    Near(world->SupplyCutRemaining(2), SupplyCutSeconds - .25f, "persist supply cut");
    for (int i = 0; i < 3; ++i) world->RecordBreach();
    Check(world->Retry() && world->SupplyCutRemaining(2) == 0 && forecast == world->AssaultForecast(142, challenge)
        && world->StartAssault() && world->Save()["state"]["assaultTypes"] == roster, "retry keeps approved slots and pre-wave supply");
    auto old = base;
    old["schemaVersion"] = 20;
    old["state"].erase("supplyCut");
    Check(world->Load(old, error) && world->AcceptCommission(4), "legacy planning base accepts a new late team");
    old = world->Save();
    const auto signedOld = ChallengeAtWave(Challenge::ArmoredBlitz, 51);
    old["state"]["commissions"]["active"][0]["challenge"] = static_cast<int>(signedOld);
    old["state"]["commissions"]["offers"][4]["challenge"] = static_cast<int>(signedOld);
    Check(world->Load(old, error) && world->StartAssault() && world->RemainingSpawns() == 1498
        && world->ScheduledElites(142, signedOld).count == 0, "old signed multiplier is not combined with new elites");
    old["state"]["completedWaves"] = 71;
    old["state"]["commissions"]["active"][0]["targetWave"] = 72;
    Check(world->Load(old, error) && world->NextThreatPreview().wave == 85 && world->StartAssault()
        && world->NextThreatPreview().wave == 85, "legacy contract skips absent elite debut before and after launch");
    Check(world->Load(old, error) && world->AbandonCommission(0) && world->NextThreatPreview().wave == 72
        && world->StartAssault() && world->NextThreatPreview().wave == 72, "dropping the legacy contract restores the debut");

    // 这个种子会抽中三次铸帅。委托优先预占一个，另一个自然铸帅和它同型但倍率不同。
    base["state"]["spawnRandom"] = 214;
    BattleOffer(base, Challenge::FlawlessBlitz);
    Check(world->Load(base, error) && world->AcceptCommission(4) && world->StartAssault(), "twin marshals");
    const auto twins = world->ScheduledElites(142, world->WaveChallenge());
    const auto marshal = ZombieType::ZOMBIE_LEGION_MARSHAL;
    Check(twins.count == 7 && twins.entries[0].type == marshal && twins.entries[3].type == marshal, "natural and booked marshal");
    auto document = world->Save();
    auto overflow = document;
    overflow["state"]["assaultTypes"][twins.entries[2].ordinal] = static_cast<int>(marshal);
    Check(!world->Load(overflow, error), "reject third marshal even when the first already left");
    for (int i = 0; i < twins.count; ++i) {
        document["state"]["spawned"] = twins.entries[i].ordinal;
        document["state"]["remainingSpawns"] = 749 - twins.entries[i].ordinal;
        Check(world->Load(document, error), "committed ordinal reload");
        Near(world->NextEliteHealthMultiplier(), i % 2 ? 1.5f : 1.f, "preserve origin on resume");
    }
    Check(world->Load(base, error) && world->Build(2, Machine::Feeder, 0) && world->SetRoute(2, 2)
        && world->Build(3, Machine::Feeder, 0) && world->SetRoute(3, 3), "paired feeders");
    auto lines = world->Save();
    lines["state"]["lanes"][2]["ammo"] = 4;
    lines["state"]["cells"][2]["stock"] = lines["state"]["cells"][3]["stock"] = 1;
    Check(world->Load(lines, error) && world->StartAssault(), "loaded two lanes");
    world->CutSupply(2);
    Check(world->Status(2).contains("第3路截料") && world->Status(3) == "装填中", "feeder status follows the interrupted route");
    Check(world->ReserveAmmo(2, Ammo::Pea, 3), "can still fire from inventory");
    world->Tick(TransportPeriod + .01f);
    Check(world->Lanes()[2].ammo == 1 && world->Cells()[2].stock == 1 && world->Lanes()[3].ammo == 1, "only target lane dispatch pauses");
    Check(world->Load(world->Save(), error), "restore partial cutoff");
    Check(world->Status(2).contains("停补"), "restored feeder still reports the cutoff");
    for (int i = 0; i < 60; ++i) world->Tick(.1f);
    Check(world->Lanes()[2].ammo == 2 && world->Cells()[2].stock == 0 && !world->Status(2).contains("停补"),
        "buffer released once after interruption");
}

/** 协攻用现有出兵序号集结。覆盖换路、围攻、攻坚和快攻，防止预告同路而实战分流。 */
void CheckVanguard() {
    for (int d : {1, 2}) for (const auto base : ChallengeCandidates(d, 149)) {
        const auto old = ChallengeAtWave(base, 149);
        const auto current = ChallengeAtWave(base, 150);
        const auto& rules = DescribeChallenge(current);
        Check(!DescribeChallenge(old).Vanguard() && rules.Vanguard() && ChallengeAtWave(old, 172) == old
            && ChallengeAtWave(current, 200) == current && rules.team == DescribeChallenge(old).team,
            "signed tiers and named units remain fixed");
        for (const int wave : {150, 151, 153, 160, 172, 193, 220, 250, 400, 1000, 100000}) {
            for (const auto difficulty : {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard}) {
                const AssaultPlan plan{wave, difficulty, false, difficulty == Difficulty::Easy};
                const int total = plan.Count(current, false);
                Check(total == plan.Count(Challenge::None, false), "vanguard occupies existing slots");
                for (unsigned seed = 1; seed <= 32; ++seed) {
                    const auto regular = plan.PlanElites(total, Challenge::None, seed);
                    const auto booked = plan.PlanElites(total, current, seed);
                    Check(regular.count >= 3 && regular.count <= 5 && booked.count == (d == 2
                        ? std::min(MaxWaveElites, regular.count + rules.TeamSize()) : regular.count),
                        "only hard contracts keep extra natural elites");
                    auto checkPair = [&](const EliteSchedule& team, int i) {
                        const auto [type, a] = team.entries[i - 1];
                        const auto [other, b] = team.entries[i];
                        Check(type != ZombieType::ZOMBIE_LEGION_MARSHAL || other != type, "stagger two marshals");
                        Check(plan.SpawnRow(a, total) == plan.SpawnRow(b, total), "pair shares the actual spawn lane");
                        const auto gap = plan.Arrival(b, total) - plan.Arrival(a, total);
                        Check(gap >= 2.4f && gap <= 5.5f, "escort leads by a few game seconds");
                    };
                    checkPair(regular, 1);
                    if (regular.count >= 4) checkPair(regular, regular.count - 1);
                    int previous = 4, named = 0, marshals = 0;
                    for (int i = 0; i < booked.count; ++i) {
                        const auto [type, slot] = booked.entries[i];
                        Check(slot > previous && slot < total && slot % 3, "keep normal slots and elite order");
                        previous = slot;
                        if (type == ZombieType::ZOMBIE_LEGION_MARSHAL) ++marshals;
                        const bool target = rules.TeamMember(i, booked.count) >= 0;
                        if (target) {
                            Check(i && rules.team.at(named++) == type && rules.TeamMember(i - 1, booked.count) < 0,
                                "each booked unit follows a natural escort");
                            checkPair(booked, i);
                        }
                        Near(rules.EliteHealth(i, booked.count), d == 1 ? 1.f : target ? 2.25f : 1.25f,
                            "only hard vanguard elites receive the new health tiers");
                    }
                    Check(named == rules.TeamSize() && marshals <= 2, "vanguard leader cap includes contracts");
                }
            }
        }
    }

    // 同一目标波中，已签的旧精英单和协攻单可同时存在于不同档案，重试都要保留原排期。
    auto world = std::make_unique<World>();
    auto fixture = world->Save();
    fixture["state"]["completedWaves"] = 171;
    fixture["state"]["spawnRandom"] = 369;
    BattleOffer(fixture, Challenge::FlawlessBlitz);
    std::string error;
    Check(world->Load(fixture, error) && world->AcceptCommission(4), "accept vanguard at wave 172");
    auto signedBase = world->Save();
    for (const int tier : {150, 149}) {
        const auto challenge = ChallengeAtWave(Challenge::FlawlessBlitz, tier);
        auto& tasks = signedBase["state"]["commissions"];
        tasks["active"][0]["challenge"] = tasks["offers"][4]["challenge"] = static_cast<int>(challenge);
        Check(world->Load(signedBase, error), "restore signed late contract");
        const auto forecast = world->AssaultForecast(172, challenge);
        Check(world->EliteForecast(172, challenge).contains("秒") == (tier == 150) && world->StartAssault()
            && world->WaveChallenge() == challenge && world->AssaultForecast(172, challenge) == forecast,
            "wave preview and frozen tier agree");
        const auto roster = world->Save()["state"]["assaultTypes"];
        Check(world->AbandonCommission(0) && world->Load(world->Save(), error), "keep tier after abandoning mid-wave");
        for (int i = 0; i < 3; ++i) world->RecordBreach();
        Check(world->Retry() && world->Load(world->Save(), error) && world->AssaultForecast(172, challenge) == forecast
            && world->StartAssault() && world->Save()["state"]["assaultTypes"] == roster,
            "retry preserves old and paired rosters across a save");
    }
}

/** 签约专用编号只接受适用波次；检查未接、已接、本波和重试检查点四条读档路径。 */
void CheckSavedChallengeTiers() {
    auto world = std::make_unique<World>();
    std::string error;
    const auto starter = world->Save();
    const auto master = ChallengeAtWave(Challenge::Armor, 51);
    auto invalid = starter;
    BattleOffer(invalid, master);
    Check(!world->Load(invalid, error) && world->Save() == starter, "reject a master offer before wave one");
    invalid["state"]["completedWaves"] = 50;
    Check(!world->Load(invalid, error), "unsigned offers never contain signed tiers, even after unlock");

    auto fixture = starter;
    fixture["state"]["completedWaves"] = 49;
    BattleOffer(fixture, Challenge::Armor);
    Check(world->Load(fixture, error) && world->StartAssault() && world->AcceptCommission(4), "sign wave 51 during wave 50");
    const auto signedSave = world->Save();
    Check(world->Load(signedSave, error) && world->Tasks().Active()[0].challenge == master, "restore early booking for first master wave");

    invalid = signedSave;
    invalid["state"]["commissions"]["active"][0]["targetWave"] = 50;
    Check(!world->Load(invalid, error), "an active master task cannot target wave 50");
    invalid = signedSave;
    invalid["state"]["waveChallenge"] = static_cast<int>(master);
    Check(!world->Load(invalid, error), "current wave cannot use next wave's tier");
    invalid = signedSave;
    invalid["checkpoint"]["commissions"] = starter["state"]["commissions"];
    invalid["checkpoint"]["commissions"]["offers"][3]["challenge"] = static_cast<int>(master);
    Check(!world->Load(invalid, error) && world->Save() == signedSave, "reject premature tiers in retry checkpoint atomically");
}

/** 逐档核对显示值，再以正式刷新、接单和完成入口抽样验证封顶后的奖励分布。 */
void CheckLateRewardOdds() {
    Commissions tasks;
    for (const int wave : {1, 35, 36, 40, 41, 45, 46, 50, 51, 55, 56, 57, 100}) {
        const int bonus = wave < 36 ? 0 : wave < 41 ? 2 : wave < 46 ? 4 : wave < 51 ? 6 : wave < 56 ? 8 : 10;
        Check(BlueprintDropPercent(0, wave) == 0 && BlueprintDropPercent(1, wave) == 5 + bonus
            && BlueprintDropPercent(2, wave) == 25 + bonus, "blueprint grade boundaries");
        const auto rates = tasks.TraitDropPercents(wave);
        for (int i = 0; i < 3; ++i)
            Check(std::abs(rates[i] - (30 + bonus) * std::array{25, 4, 1}[i] / 30.0) < 1e-9, "exact rarity split");
    }
    std::array<int, 3> offers{}, blueprints{}, traits{};
    int completed = 0;
    for (unsigned seed = 1; seed <= 20000; ++seed) {
        tasks.Reset(seed, 55);
        int hard = -1;
        for (int i = 0; i < CommissionOfferCount; ++i) {
            const auto& c = tasks.Offers()[i];
            ++offers[c.difficulty];
            if (c.blueprint != Blueprint::Count) ++blueprints[c.difficulty];
            if (c.difficulty == 2) hard = i;
        }
        if (hard < 0) continue;
        Check(tasks.Accept(hard, 56), "accept capped reward offer");
        tasks.OnWaveCompleted(56);
        const auto trait = tasks.Active()[0].trait;
        if (trait != Trait::Count) ++traits[DescribeTrait(trait).rarity];
        ++completed;
    }
    Check(blueprints[0] == 0 && std::abs(blueprints[1] / double(offers[1]) - .15) < .01
        && std::abs(blueprints[2] / double(offers[2]) - .35) < .015, "cap applies when generating new offers");
    for (int i = 0; i < 3; ++i)
        Check(std::abs(traits[i] / double(completed) - std::array{25, 4, 1}[i] * .4 / 30) < (i == 2 ? .003 : .012),
            "cap applies at completion with the same advertised rarity weights");
    tasks.Reset(1, 55);
    auto full = tasks.Save();
    full["traits"][static_cast<int>(Trait::Miracle)] = full["traits"][static_cast<int>(Trait::EternalDay)] = 1;
    tasks.Load(full, 55);
    const auto rates = tasks.TraitDropPercents(56);
    Check(rates[2] == 0 && rates[0] + rates[1] < 39, "full legendary pool removes its chance without redistribution");
}
}

/** 同一波走正式出兵与收波入口，核对攻坚换路以及围攻委托结算后的历史。 */
static void CheckAssaultDisplay() {
    using namespace Workshop;
    auto world = std::make_unique<World>();
    std::string error;
    world->SeedBase(1, Difficulty::Hard);
    auto base = world->Save();
    base["state"]["completedWaves"] = 49;
    Check(world->Load(base, error), "load hard wave 50");
    auto checkLanes = [&](int first, int second) {
        for (int row = 0; row < Rows; ++row)
            Check(world->FocusedLane(row) == (row == first || row == second), "highlight both breach lanes and only those lanes");
    };
    checkLanes(3, 4);
    Check(world->StartAssault(), "start standalone breach");
    for (int step = 0; world->Spawned() < 72 && step < 400; ++step) {
        world->Tick(.25f);
        while (world->NextSpawnRow() >= 0 && world->Spawned() < 72) {
            checkLanes(3, 4);
            world->CommitSpawn();
        }
    }
    Check(world->Spawned() == 72, "reached second breach stage");
    checkLanes(0, 1);

    base["state"]["difficulty"] = static_cast<int>(Difficulty::Easy);
    base["state"]["completedWaves"] = 24;
    BattleOffer(base, Challenge::DoubleHorde);
    Check(world->Load(base, error) && world->AcceptCommission(4) && world->SetOptionalSiege(true)
        && world->StartAssault() && world->RemainingSpawns() == 122, "start optional signed siege after accepting offer");
    const auto forecast = world->AssaultForecast(25, Challenge::DoubleHorde);
    for (int step = 0; world->RemainingSpawns() && step < 400; ++step) {
        world->Tick(.25f);
        while (world->NextSpawnRow() >= 0) world->CommitSpawn();
    }
    world->CompleteAssault();
    auto completed = world->Save();
    Check(world->Load(completed, error), "reload completed optional siege");
    const auto& task = world->Tasks().Active().at(0);
    const auto history = world->CommissionSchedule(task);
    Check(task.status == CommissionStatus::Ready && history && history->baseCount == 61 && history->spawnCount == 122
        && world->AssaultForecast(25, *history) == forecast, "ready commission keeps actual size and routes");
    completed["state"]["commissions"]["active"][0].erase("assault");
    Check(world->Load(completed, error) && !world->CommissionSchedule(world->Tasks().Active().at(0))
        && world->ClaimCommission(0), "historical reward without saved schedule stays claimable");
}

void TestWorkshopCommissions() {
    CheckAssaultDisplay();
    {
        auto hard = std::make_unique<World>();
        hard->SeedBase(123, Difficulty::Hard);
        const auto& first = hard->Tasks().Offers()[0];
        Check(first.startupDelivery && first.target == 20 && first.sunReward == 150, "starter delivery supplement");
        const auto rates = hard->Tasks().TraitDropPercents(1);
        Check(rates == std::array<double, 3>{35, 8, 2}, "hard base trait rates differ from commission rank");
        auto late = hard->Tasks().TraitDropPercents(56);
        Near(static_cast<float>(late[0] + late[1] + late[2]), 55, "hard base late trait odds");
        hard->Tasks().OnWaveCompleted(5);
        Check(hard->Tasks().Offers()[0].startupDelivery && hard->Tasks().Offers()[0].sunReward == 225, "second delivery supplement");
        Check(hard->PlannedSpawnCount(40, Challenge::None) == 179 && hard->PlannedSpawnCount(40, Challenge::TripleHorde) == 538,
            "round once after multiplying siege, breach and commission");
        Check(BaseAssaultCount(44) == 95 && BaseAssaultCount(60) == 153 && BaseAssaultCount(100) == 413, "all-mode late growth");
        auto fixture = hard->Save();
        fixture["state"]["completedWaves"] = 39;
        BattleOffer(fixture, Challenge::TripleHorde);
        std::string why;
        Check(hard->Load(fixture, why) && hard->AcceptCommission(4) && hard->StartAssault(), "stacked assault starts");
        const auto started = hard->Save();
        Check(hard->RemainingSpawns() == 538 && hard->Load(started, why) && hard->Save() == started,
            "full stacked roster and hard retry checkpoint survive reload");
        hard->RecordBreach(); hard->RecordBreach(); hard->RecordBreach();
        Check(hard->Retry() && hard->StartAssault() && hard->Save() == started, "retry reproduces the same schedule and roster");

        auto easy = std::make_unique<World>();
        easy->SeedBase(555, Difficulty::Easy);
        auto base = easy->Save(); base["state"]["completedWaves"] = 49;
        Check(easy->Load(base, why) && easy->PlannedSpawnCount(50, Challenge::None) == 113 && easy->SetOptionalSiege(true)
            && easy->PlannedSpawnCount(50, Challenge::None) == 130, "easy siege is opt-in for one wave");
        base = easy->Save();
        Check(easy->Load(BeforePumpkin(base, 14), why) && easy->BaseDifficulty() == Difficulty::Normal && !easy->OptionalSiege(), "old planning base migrates to normal");

        for (int wave = 5; wave <= 8; ++wave) {
            auto early = hard->Save();
            early["state"] = early["checkpoint"]; early["checkpoint"] = nullptr;
            early["state"]["completedWaves"] = wave - 1;
            early["state"]["commissions"] = World().Save()["state"]["commissions"];
            Check(easy->Load(early, why) && easy->StartAssault(), "early hard assault starts");
            const auto roster = easy->Save()["state"]["assaultTypes"].get<std::vector<int>>();
            Check(roster.size() == static_cast<size_t>(BaseAssaultCount(wave) + 1) && roster.back() == 0, "one additional ordinary attacker");
            for (auto type : {ZombieType::ZOMBIE_NEWSPAPER, ZombieType::ZOMBIE_BUCKET})
                Check(std::ranges::count(roster, static_cast<int>(type)) <= 1, "opening special budget counts each arrival only once");
        }
        auto old = base;
        old["state"]["difficulty"] = 1; old["state"]["optionalSiege"] = false;
        old["state"]["completedWaves"] = 59; old["state"]["oldSchedule"] = true;
        Check(easy->Load(old, why) && easy->StartAssault() && easy->RemainingSpawns() == 105, "legacy wave uses original base count");
        auto oldActive = BeforePumpkin(easy->Save(), 14);
        for (const char* key : {"state", "checkpoint"}) {
            oldActive[key].erase("difficulty"); oldActive[key].erase("oldSchedule"); oldActive[key].erase("optionalSiege");
        }
        // 旧混编规则不一定能由当前种子重建，保留一份与今版不同的合法历史名单。
        auto& oldTypes = oldActive["state"]["assaultTypes"];
        oldTypes[1] = oldTypes[1] == 0 ? 1 : 0;
        oldActive["state"]["spawnRandom"] = 12345;
        Check(easy->Load(oldActive, why) && easy->Save()["state"]["assaultTypes"] == oldActive["state"]["assaultTypes"],
            "v14 in-flight roster survives migration");
        easy->RecordBreach(); easy->RecordBreach(); easy->RecordBreach();
        Check(easy->Retry(), "retry a migrated assault");
        const auto beforeReplay = easy->Save();
        auto invalid = beforeReplay;
        invalid["state"]["retryRoster"]["assaultTypes"][0] = -1;
        Check(!easy->Load(invalid, why) && easy->Save() == beforeReplay, "reject invalid retry roster atomically");
        Check(easy->Load(beforeReplay, why) && easy->StartAssault() && easy->Save()["state"]["assaultTypes"] == oldTypes
            && easy->Save()["state"]["spawnRandom"] == 12345, "v14 retry retains the roster and post-roll random state across a planning save");
        int hardOffers = 0;
        for (int seed = 1; seed <= 400; ++seed) {
            Commissions board; board.Reset(seed, 50, true);
            for (int i = 4; i < CommissionOfferCount; ++i) {
                const auto& task = board.Offers()[i];
                if (task.difficulty != 2) continue;
                ++hardOffers;
                const int baseSun = 900 * (1 + DescribeChallenge(task.challenge).mechanisms);
                Check(task.sunReward == baseSun * 11 * 5 / 4, "late hard rewards include base and contract bonuses");
            }
        }
        Check(hardOffers > 550 && hardOffers < 650, "both optional slots independently draw from hard-base offer odds");
    }

    using namespace Workshop;
    CheckLateRewardOdds();
    CheckSavedChallengeTiers();
    CheckScaledAssaultLimits();
    CheckWorkshopElites();
    CheckVanguard();
    {
        auto oldWorld = std::make_unique<World>(); auto old = oldWorld->Save(); std::string error;
        old["schemaVersion"] = 9; old["state"]["completedWaves"] = 14;
        auto& commissions = old["state"]["commissions"];
        commissions["blueprints"] = std::array<bool, 3>{true, false, false};
        commissions["freeUses"] = std::array<int, 3>{1, 0, 0};
        for (auto& offer : commissions["offers"]) offer["blueprint"] = 3;
        old["state"].erase("rewardedZombies");
        for (auto& cell : old["state"]["cells"]) cell.erase("upperSetting");
        Check(oldWorld->Load(old, error), "v9 workshop migrates new inventory and circuit state");
        Check(oldWorld->Tasks().Has(Blueprint::PressureGrower) && oldWorld->Tasks().FreeUses(Blueprint::PressureGrower) == 1
            && !oldWorld->Tasks().Has(Blueprint::RapidMagnet), "migration preserves old free use without granting new blueprint");
        for (const auto& offer : oldWorld->Tasks().Offers()) Check(offer.blueprint == Blueprint::Count, "old none sentinel never becomes a magnet reward");
        Check(oldWorld->Save()["state"]["spawnRandom"] == old["state"]["spawnRandom"], "migration preserves spawn RNG");
        const auto before = oldWorld->Save(); old["state"]["commissions"]["offers"][0]["blueprint"] = 4;
        Check(!oldWorld->Load(old, error) && oldWorld->Save() == before, "invalid old blueprint identity is rejected atomically");
    }
    {
        auto world = std::make_unique<World>();
        auto base = world->Save();
        base["state"]["completedWaves"] = 25;
        base["state"]["commissions"]["blueprints"][7] = true;
        base["state"]["commissions"]["freeUses"][7] = 1;
        std::string error;
        Check(world->Load(base, error) && world->AcceptCommission(0) && world->StartAssault(), "v15 active commission fixture");
        const auto current = world->Save();
        auto old = BeforePumpkin(current, 15);
        Check(world->Load(old, error) && world->Save() == current, "v15 preserves eight rewards and migrates none in both snapshots");
        old["checkpoint"]["commissions"]["active"][0]["blueprint"] = 9;
        Check(!world->Load(old, error) && world->Save() == current, "invalid legacy checkpoint is rejected atomically");
    }
    Commissions tasks; tasks.Reset(42, 15);
    for (const auto blueprint : {Blueprint::SpringSquash, Blueprint::DeepWinterMelon, Blueprint::Pumpkin}) {
        const int threshold = BlueprintUnlockWaves[static_cast<int>(blueprint)];
        bool offered = false;
        for (unsigned seed = 1; seed <= 300; ++seed) {
            tasks.Reset(seed, threshold - 1);
            for (const auto& task : tasks.Offers()) Check(task.blueprint != blueprint, "locked blueprint in early offers");
            tasks.Reset(seed, threshold);
            for (const auto& task : tasks.Offers()) offered |= task.blueprint == blueprint;
        }
        Check(offered, "new frontline blueprint enters the eligible commission pool");
    }
    tasks.Reset(42, 15);
    tasks.Record(CommissionGoal::Produce, 100000);
    Check(tasks.Accept(0) && tasks.Accept(2) && !tasks.Accept(1), "two simultaneous tasks, no pre-credit");
    Check(tasks.Active()[0].progress == 0, "activities before acceptance never count");
    const auto first = tasks.Active()[0]; tasks.Record(first.goal, first.target);
    const float remaining = tasks.Active()[0].remaining;
    tasks.Tick(1000); const auto beforeRefresh = tasks.Save();
    tasks.OnWaveCompleted(19); Check(tasks.Save() == beforeRefresh, "elapsed time and non-fifth waves cannot refresh");
    tasks.OnWaveCompleted(20);
    Check(tasks.Active()[0].status == CommissionStatus::Ready && tasks.Active()[0].remaining == remaining, "completion freezes deadline and survives refresh");
    Check(tasks.Claim(0) == first.sunReward && tasks.Claim(0) == -1, "manual claim is once-only");
    for (int tier = 0; tier < 2; ++tier) {
        tasks.Reset(); Check(tasks.Accept(tier == 0 ? 0 : 2), "accept timed tier");
        tasks.Tick(CommissionDeadlines[tier] - 1);
        Check(tasks.Active()[0].status == CommissionStatus::Running && tasks.Active()[0].remaining == 1, "last timed second remains playable");
        tasks.Tick(1);
        Check(tasks.Active()[0].status == CommissionStatus::Expired && tasks.ActiveCount() == 0 && tasks.Claim(0) == -1, "expiry frees slot without reward");
    }
    tasks.Reset(); Check(tasks.Accept(0) && tasks.Abandon(0) && !tasks.Accept(0), "abandoned offer cannot be retaken");
    tasks.Reset(99, 15); Check(tasks.Accept(3, 17), "battle accepted for next untouched wave");
    const auto battle = tasks.Active()[0]; tasks.Tick(10000); tasks.OnWaveCompleted(16);
    Check(tasks.Active()[0].status == CommissionStatus::Running && tasks.ChallengeForWave(16) == Challenge::None
        && tasks.ChallengeForWave(17) == battle.challenge, "current assault and elapsed minutes cannot finish future challenge");
    Commissions restored; restored.Load(tasks.Save(), 16); restored.OnWaveCompleted(17);
    Check(restored.Active()[0].status == CommissionStatus::Ready, "battle finishes at exact target clear");
    // 新签约按将要守的完整波绑定；已接旧档用原编号，即使在封顶波次也不重算。
    {
        auto factory = std::make_unique<World>();
        auto fixture = factory->Save();
        fixture["state"]["completedWaves"] = 29;
        BattleOffer(fixture, Challenge::FastHorde);
        std::string error;
        Check(factory->Load(fixture, error) && factory->StartAssault(), "start ordinary wave thirty");
        const auto& offer = factory->Tasks().Offers()[4];
        const auto preview = offer.ForTargetWave(factory->NextCommissionWave());
        Check(preview.targetWave == 31 && preview.challenge == Challenge::FastHordeTier3
            && factory->PlannedSpawnCount(preview.targetWave, preview.challenge) == 130, "wave thirty previews next full wave");
        Check(factory->AcceptCommission(4) && factory->ChallengeRules().movement == 1
            && factory->Tasks().Active()[0].challenge == preview.challenge, "accept during combat binds preview and preserves current wave");
        auto saved = fixture;
        saved["state"]["completedWaves"] = 30;
        saved["state"]["commissions"] = factory->Tasks().Save();
        Check(factory->Load(saved, error) && factory->StartAssault() && factory->AbandonCommission(0),
            "start bound tier and abandon after wave start");
        factory->RecordBreach(); factory->RecordBreach(); factory->RecordBreach();
        Check(factory->Retry() && factory->StartAssault() && factory->ChallengeRules().movement == 1.8f,
            "retry restores the signed tier");
        auto& tasksData = saved["state"]["commissions"];
        tasksData["offers"][4]["challenge"] = static_cast<int>(Challenge::FastHorde);
        tasksData["active"][0]["challenge"] = static_cast<int>(Challenge::FastHorde);
        Check(factory->Load(saved, error), "restore previously signed wave thirty-one at original speed");
        const auto& old = factory->Tasks().Active()[0];
        Check(old.ForTargetWave(31).challenge == Challenge::FastHorde
            && factory->StartAssault() && factory->ChallengeRules().movement == 1.5f, "old target wave keeps original terms");
    }
    for (const auto difficulty : {1, 2}) {
        const auto pool = ChallengeCandidates(difficulty, 35);
        Check(pool == ChallengeCandidates(difficulty, 51), "late tiers do not add lottery tickets");
        for (const auto base : pool) {
            const auto first = ChallengeAtWave(base, 36), last = ChallengeAtWave(base, 51);
            const auto& original = DescribeChallenge(ChallengeAtWave(base, 35));
            const auto& veteran = DescribeChallenge(first);
            const auto& master = DescribeChallenge(last);
            Check(first != base && last != first && ChallengeAtWave(base, 50) == first
                && ChallengeAtWave(first, 51) == first, "signed grade freezes across stage boundaries");
            Near(veteran.health, original.health * (difficulty == 1 ? 1.25f : 1.75f), "veteran armor");
            Near(master.health, original.health * (difficulty == 1 ? 1.5f : 2.25f), "master armor");
            Check(veteran.movement == original.movement && master.count == original.count
                && master.eliteWeight == original.eliteWeight + (difficulty == 2 ? 2 : 0), "late rules preserve identity and spawn schedule");
        }
    }
    for (const int waves : {30, 35, 45, 55, 60}) {
        Commissions late;
        for (unsigned seed = 1; seed < 30; ++seed) {
            late.Reset(seed, waves);
            for (const auto& c : late.Offers()) {
                if (c.IsBattle()) continue;
                const int base = c.goal == CommissionGoal::Produce ? (c.difficulty ? 180 : 60)
                    : c.goal == CommissionGoal::Deliver ? (c.difficulty ? 140 : 45) : (c.difficulty ? 20 : 8);
                const int extra = c.goal == CommissionGoal::Recycle ? 0 : base * std::min(5, (waves - 30) / 5) / (c.difficulty ? 1 : 2);
                Check(c.target == base + base * std::min(10, waves / 5) / 2 + extra, "late quotas follow goal, refresh stage and cap");
            }
        }
    }
    auto bad = restored.Save(); bad["traits"][0] = 6;
    bool rejected = false; try { tasks.Load(bad, 17); } catch (...) { rejected = true; }
    Check(rejected && tasks.Active()[0].status == CommissionStatus::Running, "corrupt trait load leaves live state intact");

    int noHard = 0, hard = 0, medium = 0, hardBlueprints = 0, mediumBlueprints = 0;
    std::array<int, 3> awards{}; int completed = 0;
    for (int seed = 1; seed <= 20000; ++seed) {
        tasks.Reset(seed, 15); int batchHard = 0, selected = -1;
        for (int i = 0; i < CommissionOfferCount; ++i) {
            const auto& c = tasks.Offers()[i];
            Check(c.difficulty != 2 || c.IsBattle(), "hard task is always a battle");
            if (i < 2) Check(c.difficulty == 0 && !c.IsBattle(), "first two slots are easy business");
            if (i == 2) Check(c.difficulty == 1 && !c.IsBattle(), "third slot is medium business");
            if (i == 3) Check(c.difficulty == 1 && c.IsBattle(), "fourth slot is medium battle");
            if (c.difficulty == 2) { ++hard; ++batchHard; selected = i; if (c.blueprint != Blueprint::Count) ++hardBlueprints; }
            if (c.difficulty == 1) { ++medium; if (c.blueprint != Blueprint::Count) ++mediumBlueprints; }
            if (c.difficulty == 0) Check(c.blueprint == Blueprint::Count, "easy never awards blueprints");
        }
        if (!batchHard) ++noHard;
        if (selected < 0) continue;
        const auto offered = tasks.Offers()[selected];
        Check(offered.sunReward == 900 * (DescribeChallenge(offered.challenge).mechanisms + 1) * 4, "hard sun contains threefold reward and stage scaling");
        Check(tasks.Accept(selected, 16) && !tasks.Accept(3, 16) && tasks.Accept(0, 16), "only one battle alongside business");
        restored.Load(tasks.Save(), 15); tasks.OnWaveCompleted(16); restored.OnWaveCompleted(16);
        Check(tasks.Save() == restored.Save(), "completion draw deterministic across restore");
        const auto prize = tasks.Active()[0].trait;
        if (prize != Trait::Count) ++awards[DescribeTrait(prize).rarity];
        const auto ready = tasks.Save(); restored.Load(ready, 16);
        Check(restored.Save() == ready, "ready reward not rerolled on load");
        Check(tasks.Claim(0) == offered.sunReward, "hard reward claimed exactly as displayed");
        if (prize != Trait::Count) Check(tasks.Traits()[static_cast<int>(prize)] == 1, "trait starts on claim");
        if (offered.blueprint != Blueprint::Count) Check(tasks.Has(offered.blueprint) && tasks.FreeUses(offered.blueprint) == 1, "blueprint and trait can coexist");
        ++completed;
    }
    Check(noHard > 4300 && noHard < 5700 && hard > 19000 && hard < 21000, "hard slots each fifty percent without pity");
    Check(hardBlueprints > hard * .22 && hardBlueprints < hard * .28 && mediumBlueprints > medium * .04 && mediumBlueprints < medium * .06, "blueprint chances retained");
    Check(awards[0] > completed * .22 && awards[0] < completed * .28 && awards[1] > completed * .025 && awards[1] < completed * .055
        && awards[2] > completed * .005 && awards[2] < completed * .017, "absolute common epic legendary drop chances");

    std::array<int, TraitCount> stacks{};
    auto b = AggregateTraits(stacks); Near(b.damage, 1, "zero traits neutral");
    stacks.fill(1); stacks[0] = 5; b = AggregateTraits(stacks);
    Near(b.damage, 4, "ordinary and epic add before legendary doubles"); Near(b.production, 1.7f, "industry adds production");
    Near(b.power, 2.8f, "eternal day doubles summed power"); Near(b.sunshine, 2.2f, "eternal day doubles summed sunlight");

    auto world = std::make_unique<World>(); auto document = world->Save();
    document["state"]["completedWaves"] = 50; document["state"]["energy"] = 0; BattleOffer(document, Challenge::TripleHorde);
    std::string error; Check(world->Load(document, error), "triple horde fixture");
    Check(world->AcceptCommission(4) && world->StartAssault() && world->RemainingSpawns() == 351, "threefold wave expands updated wave 51 schedule");
    Check(world->AbandonCommission(0) && world->ChallengeRules().count == 3, "abandon cannot withdraw live modifiers");
    auto checkpoint = world->Save(); Check(world->Load(checkpoint, error) && world->ChallengeRules().count == 3, "abandoned challenge remains in save");
    world->RecordBreach(); world->RecordBreach(); world->RecordBreach();
    Check(world->Retry() && world->Tasks().Active().size() == 1, "retry restores pre-wave accepted challenge");
    Check(world->AbandonCommission(0) && world->ChallengeRules().count == 1, "can abandon before retry starts");
    Check(world->StartAssault() && world->RemainingSpawns() == 117 && world->WaveChallenge() == Challenge::None,
        "abandoning the challenge replaces the locked triple roster");

    world->Reset(); document = world->Save(); BattleOffer(document, Challenge::NoBreach);
    Check(world->Load(document, error) && world->AcceptCommission(4) && world->StartAssault(), "flawless fixture");
    world->RecordBreach(); Check(world->Health() == 2 && world->Tasks().Active()[0].status == CommissionStatus::Expired, "flawless fails without extra penalty");
    Check(world->ChallengeRules().noBreach, "failed challenge persists until wave end");

    world->Reset(); document = world->Save(); document["schemaVersion"] = 8;
    document["state"]["completedWaves"] = 14; document["state"].erase("waveChallenge");
    auto& oldTasks = document["state"]["commissions"]; oldTasks.erase("traits"); oldTasks["refreshRemaining"] = 57;
    oldTasks["blueprints"] = std::array<bool, 3>{}; oldTasks["freeUses"] = std::array<int, 3>{};
    for (int i = 0; i < CommissionOfferCount; ++i) {
        auto& c = oldTasks["offers"][i];
        c["blueprint"] = 3;
        c["difficulty"] = i / 2; c["goal"] = 0; c["target"] = 10; c["remaining"] = std::array<int, 3>{300, 480, 720}[i / 2];
        for (const char* key : {"challenge", "targetWave", "timeLimit", "trait", "legacy"}) c.erase(key);
    }
    auto accepted = oldTasks["offers"][0]; accepted["status"] = 1; accepted["remaining"] = 137;
    oldTasks["offers"][0]["status"] = 4; oldTasks["active"].push_back(accepted);
    Check(world->Load(document, error), "v8 task board and active work migrate");
    Check(world->Tasks().Active()[0].remaining == 137 && world->Tasks().Active()[0].legacy
        && world->Tasks().Bonuses().damage == 1, "migration preserves remaining time without retroactive rewards");
    world->Tasks().OnWaveCompleted(15);
    Check(world->Tasks().Active()[0].id == accepted["id"] && !world->Tasks().Offers()[0].legacy, "next fifth-wave refresh replaces only offers");
    world->Tasks().Record(CommissionGoal::Produce, 10); world->RefundEnergy(50000);
    const double beforeReward = world->Energy();
    const int reward = world->Tasks().Active()[0].sunReward;
    Check(world->ClaimCommission(0) && world->Energy() == beforeReward + reward, "full reward credited above former sun cap");

    auto allOwned = world->Tasks().Save();
    for (int i = 0; i < TraitCount; ++i) allOwned["traits"][i] = TraitLimit(static_cast<Trait>(i));
    tasks.Load(allOwned, 15);
    for (int seed = 0; seed < 50; ++seed) {
        tasks.OnWaveCompleted(15);
        for (int i = 4; i < 6; ++i) if (tasks.Offers()[i].difficulty == 2) {
            Check(tasks.Accept(i, 16), "accept fully collected challenge"); tasks.OnWaveCompleted(16);
            Check(tasks.Active()[0].trait == Trait::Count, "full rarity never rerolls upward or exceeds cap");
            tasks.Claim(0); break;
        }
    }
    auto countSpecial = [](const auto& types) { int count = 0; for (int type : types) count += type != 0; return count; };
    // 权重只承诺分布，不承诺每个同种子样本都更强；同时覆盖过渡期和成熟池。
    for (int wave : {10, 20, 30, 31, 60}) for (int weight : {2, 3}) {
        int ordinaryCount = 0, eliteCount = 0;
        for (std::uint32_t seed = 1; seed <= 200; ++seed) {
            auto ordinarySeed = seed, eliteSeed = seed;
            const auto ordinary = RollAssaultTypes(wave, 105, ordinarySeed), elite = RollAssaultTypes(wave, 105, eliteSeed, weight);
            ordinaryCount += countSpecial(ordinary); eliteCount += countSpecial(elite);
            for (int i = 0; i < 105; i += 3) Check(elite[i] == 0, "elite gathering preserves ordinary slots");
        }
        Check(eliteCount > ordinaryCount, "elite gathering actually increases unlocked special composition");
    }

    auto normalFactory = std::make_unique<World>(), traitFactory = std::make_unique<World>();
    auto boosted = traitFactory->Save();
    boosted["state"]["commissions"]["traits"][static_cast<int>(Trait::Industry)] = 1;
    boosted["state"]["commissions"]["traits"][static_cast<int>(Trait::EternalDay)] = 1;
    Check(traitFactory->Load(boosted, error), "factory trait fixture restores");
    Near(traitFactory->SolarProduction(), normalFactory->SolarProduction() * 2, "eternal day affects actual solar rate");
    for (World* factory : {normalFactory.get(), traitFactory.get()}) {
        Check(factory->Build(1, Machine::Grower, 0) && factory->ConnectPower(StarterPowerBox, 1)
            && factory->Build(2, Machine::Feeder, 0) && factory->StartAssault(), "identical real factory lines run");
        Near(factory->Power().demand, factory == normalFactory.get() ? 12.0f : 12.0f / 2.6f, "industry and eternal day improve electrical efficiency");
        factory->Tick(30);
    }
    Check(traitFactory->Produced() >= normalFactory->Produced() * 1.5f && traitFactory->Produced() <= normalFactory->Produced() * 1.7f,
        "industry accelerates actual processing near1.6x without changing recipe cost");
}
