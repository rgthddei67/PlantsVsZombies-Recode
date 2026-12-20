#include "Game/Workshop/WorkshopCommander.h"
#include "Game/Workshop/WorkshopGuide.h"
#include "WorkshopTestHelpers.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
using namespace Workshop;
using Z = ZombieType;

void Check(bool value, const char* message) {
    if (!value) { std::cerr << "FAILED workshop commander: " << message << '\n'; std::exit(1); }
}

/** 按旧流程重建同一份随机名单，只允许指挥官在已抽好的合法名额之间调换。 */
void CheckDrafts() {
    int changed = 0, plans = 0;
    std::uint64_t micros = 0;
    std::array<int, static_cast<int>(Z::NUM_ZOMBIE_TYPES)> paired{};
    for (auto d : {Difficulty::Hard, Difficulty::Normal, Difficulty::Easy}) {
        const int unlock = CommanderUnlockWave(d);
        Check(GuideTopics(unlock, unlock - 1, d) == std::vector{CommanderGuide}, "difficulty-specific guide");
        for (int wave : {unlock, unlock + 1, 62, 64, 66, 68, 72, 85, 100, 142, 150, 160, 172, 240}) {
            const AssaultPlan plan{wave, d, false, d == Difficulty::Easy};
            for (auto task : {Challenge::None, ChallengeAtWave(Challenge::FlawlessBlitz, wave)}) {
                const int total = plan.Count(task, false);
                for (std::uint32_t seed = 1; seed <= 16; ++seed) {
                    auto random = seed;
                    auto roster = RollAssaultTypes(wave, total, random, DescribeChallenge(task).eliteWeight, plan.CountScale(task));
                    plan.Arrange(roster, plan.CountScale(task));
                    plan.PlanElites(total, task, seed).Apply(roster);
                    auto deployed = roster;
                    const auto start = std::chrono::steady_clock::now();
                    const auto orders = ArrangeFormations(plan, deployed, {}, seed, task);
                    micros += std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
                    ++plans;
                    if (wave <= unlock) {
                        Check(orders.empty() && deployed == roster, "locked waves are unchanged");
                        continue;
                    }
                    auto reroll = roster;
                    Check(ArrangeFormations(plan, reroll, {}, seed, task) == orders && reroll == deployed, "deterministic draft");
                    if (wave <= unlock + 20) Check(orders.size() <= 1, "introductory budget");
                    if (task == Challenge::None) Check(orders.size() <= (d == Difficulty::Easy ? 1 : 2), "uncontracted budget");
                    if (!orders.empty()) ++changed;
                    Check(orders.size() <= MaxFormations, "per-wave tactical budget");
                    std::vector<int> used;
                    for (const auto [lead, support] : orders) {
                        Check(deployed[lead] == roster[lead] && deployed[support] != roster[support], "lead stays and ally arrives");
                        ++paired[deployed[support]];
                        for (int i : {lead, support}) {
                            Check(std::ranges::find(used, i) == used.end(), "distinct members");
                            used.push_back(i);
                        }
                        const int distance = std::abs(plan.SpawnRow(lead, total) - plan.SpawnRow(support, total));
                        Check(distance <= 1, "neighboring support");
                        if (roster[lead] == static_cast<int>(Z::ZOMBIE_OVERDRIVE_FOREMAN)) {
                            const auto type = static_cast<Z>(deployed[support]);
                            if (type == Z::ZOMBIE_FOOTBALL || type == Z::ZOMBIE_PINK_FOOTBALL
                                || type == Z::ZOMBIE_GARGANTUAR || type == Z::ZOMBIE_REDEYE_GARGANTUAR
                                || type == Z::ZOMBIE_CATAPULT || type == Z::ZOMBIE_ELITE_CATAPULT)
                                Check(distance == 0 && plan.Arrival(support, total) < plan.Arrival(lead, total) + ToolLead + ToolWarning,
                                    "crew in lane before horn");
                        }
                    }
                    int differences = 0;
                    for (int i = 0; i < total; ++i) if (deployed[i] != roster[i]) {
                        ++differences;
                        Check(i > 4 && i % 3 && !FindElite(static_cast<Z>(deployed[i])) && !FindElite(static_cast<Z>(roster[i])),
                            "reserved, debut and elite slots stay fixed");
                    }
                    Check(differences == orders.size() * 2, "only advertised swaps");
                    std::ranges::sort(roster);
                    std::ranges::sort(deployed);
                    Check(deployed == roster, "unchanged roster composition");
                }
            }
        }
    }
    Check(changed > 0 && std::ranges::count_if(paired, [](int n) {return n > 0;}) >= 4, "varied cooperation");
    std::cout << "Workshop tactics: " << changed << "/" << plans << " waves adjusted, " << micros / plans << " us/plan;";
    for (int i = 0; i < std::ssize(paired); ++i) if (paired[i]) std::cout << " " << i << "=" << paired[i];
    std::cout << '\n';
}

/** 同一批兵，重炮和投掷火力分别使护卫和荷伞更值得前移。 */
void CheckIntel() {
    const AssaultPlan plan{172, Difficulty::Normal, false, false};
    std::vector<int> original(989, static_cast<int>(Z::ZOMBIE_NORMAL));
    original[145] = static_cast<int>(Z::ZOMBIE_LEGION_MARSHAL);
    original[173] = static_cast<int>(Z::ZOMBIE_PRESSURE_GUARD);
    original[206] = static_cast<int>(Z::ZOMBIE_LOTUS_PARASOL);
    auto draft = [&](DefenseRecord defense) {
        auto roster = original;
        const auto orders = ArrangeFormations(plan, roster, defense, 42, Challenge::None);
        Check(orders.size() == 1 && orders[0][0] == 145, "assign a marshal escort");
        const int mate = orders[0][1];
        Check(plan.Arrival(mate, 989) <= plan.Arrival(145, 989), "shield arrives before first volley");
        return static_cast<Z>(roster[mate]);
    };
    DefenseRecord guns, melons;
    guns.rail[2] = 4;
    melons.shots[2] = melons.lobbed[2] = 100;
    Check(draft(guns) == Z::ZOMBIE_PRESSURE_GUARD && draft(melons) == Z::ZOMBIE_LOTUS_PARASOL, "respond to observed weapons");
    auto before = original;
    Check(ArrangeFormations({172, Difficulty::Normal, true, false}, before, guns, 42, Challenge::None).empty()
        && before == original, "legacy schedules are immutable");
}

/** 第一名铸帅已经天然得盾，调给后段截料工的护卫也能顺带护住四秒后的第二名铸帅。 */
void CheckDoubleMarshal() {
    const AssaultPlan plan{172, Difficulty::Normal, false, false};
    std::vector<int> roster(989, static_cast<int>(Z::ZOMBIE_NORMAL));
    roster[145] = roster[515] = static_cast<int>(Z::ZOMBIE_LEGION_MARSHAL);
    roster[475] = static_cast<int>(Z::ZOMBIE_LINE_CUTTER);
    roster[143] = roster[343] = static_cast<int>(Z::ZOMBIE_PRESSURE_GUARD);
    const auto original = roster;
    Check(ArrangeFormations(plan, roster, {}, 42, Challenge::None).empty() && roster == original,
        "no second marshal escort via vanguard");
    roster[313] = static_cast<int>(Z::ZOMBIE_CRYSTAL_DRUMMER);
    Check(ArrangeFormations(plan, roster, {}, 42, Challenge::None).empty(), "no indirect drummer escort via vanguard");
    roster[143] = static_cast<int>(Z::ZOMBIE_NORMAL);
    Check(ArrangeFormations(plan, roster, {}, 42, Challenge::None).size() == 1, "one exposed marshal group can still get support");
}

/** 旧档不推断过去的火力，不对战中或重试部队重排。防守记录和已下达的指令一起跨存档。 */
void CheckPersistence() {
    auto world = std::make_unique<World>();
    auto prep = world->Save();
    prep["state"]["completedWaves"] = 171;
    prep["state"]["spawnRandom"] = 369;
    prep["state"]["defense"]["rail"][2] = 4;
    prep["state"]["lanes"][3]["ammo"] = 5;
    std::string error;
    Check(world->Load(prep, error), "load previous defense");
    const auto preview = world->AssaultForecast(172, Challenge::None);
    Check(preview.contains("指挥官调度") && world->Save() == prep, "preview has no side effects");
    const auto task = ChallengeAtWave(Challenge::FlawlessBlitz, 172);
    Check(world->AssaultForecast(172, task) != preview && world->Save() == prep, "inspecting another contract is free");
    Check(world->StartAssault() && world->AssaultForecast(172, Challenge::None) == preview, "unaccepted offer cannot leak into start");
    Check(world->FormationForecast(173, task).contains("本波结束后"), "future orders wait for actual observations");
    Check(!world->ReserveAmmo(3, Ammo::Pea, 9) && world->ReserveAmmo(3, Ammo::Pea, 3), "charge only actual shots");
    const auto live = world->Save();
    Check(live["state"]["defense"]["rail"][2] == 0 && live["state"]["defense"]["shots"][3] == 3,
        "fresh observations begin after deployment");
    Check(world->Load(live, error) && world->AssaultForecast(172, Challenge::None) == preview, "resume committed orders");
    auto bad = live;
    bad["state"]["formations"][0][0] = -1;
    Check(!world->Load(bad, error) && world->Save() == live, "reject invalid member atomically");
    bad = live;
    bad["checkpoint"]["defense"]["cold"][1] = 7;
    Check(!world->Load(bad, error) && world->Save() == live, "reject invalid checkpoint report");
    for (int i = 0; i < 3; ++i) world->RecordBreach();
    Check(world->Retry() && world->Save() == ExpectedWorkshopRetry(prep, live), "retry rolls back observations only");
    const auto retry = world->Save();
    Check(world->AssaultForecast(172, Challenge::None) == preview, "retry shows the same orders");
    auto easy = prep;
    easy["state"]["difficulty"] = static_cast<int>(Difficulty::Easy);
    Check(world->Load(easy, error), "load optional siege base");
    const auto regular = world->AssaultForecast(172, Challenge::None);
    Check(world->SetOptionalSiege(true) && world->AssaultForecast(172, Challenge::None) != regular
        && world->SetOptionalSiege(false) && world->Save() == easy && world->StartAssault()
        && world->AssaultForecast(172, Challenge::None) == regular, "siege toggle does not consume or retain another preview");
    for (auto old : {live, retry}) {
        old["schemaVersion"] = 22;
        for (const char* key : {"state", "checkpoint"}) if (auto& state = old[key]; state.is_object()) {
            state.erase("defense"); state.erase("formations");
            if (state.contains("retryRoster")) state["retryRoster"].erase("formations");
        }
        Check(world->Load(old, error), "load v22 committed wave");
        if (world->State() == Phase::Planning) Check(world->StartAssault(), "launch v22 locked retry");
        const auto saved = world->Save();
        Check(saved["state"]["assaultTypes"] == live["state"]["assaultTypes"] && saved["state"]["formations"].empty()
            && !world->AssaultForecast(172, Challenge::None).contains("指挥官调度"), "never invent orders for old rosters");
    }
}
}

void TestWorkshopCommander() {
    CheckDrafts();
    CheckIntel();
    CheckDoubleMarshal();
    CheckPersistence();
}
