#include "Game/Workshop/Workshop.h"
#include "WorkshopTestHelpers.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <source_location>

namespace {
using namespace Workshop;
void Check(bool ok, const char* reason) {
    if (!ok) { std::cerr << "FAILED workshop power: " << reason << '\n'; std::exit(1); }
}
void Load(World& world, const nlohmann::json& save, const std::source_location at = std::source_location::current()) {
    std::string error;
    if (!world.Load(save, error)) { std::cerr << "line " << at.line() << ": " << error << '\n'; Check(false, "load fixture"); }
}
/** 将当前夹具中的委托写回 v10～13 真实使用的六格库存及无奖励编号。 */
void UseLegacyBlueprintLayout(nlohmann::json& document) {
    for (const char* key : {"state", "checkpoint"}) if (document[key].is_object()) {
        auto& tasks = document[key].at("commissions");
        for (const char* inventory : {"blueprints", "freeUses"}) {
            auto& values = tasks.at(inventory);
            values.erase(values.begin() + 6, values.end());
        }
        for (const char* group : {"offers", "active"}) for (auto& task : tasks.at(group))
            if (task["blueprint"] == BlueprintCount) task["blueprint"] = 6;
    }
}
std::unique_ptr<World> Fixture(int completed = 8, int grid = 1) {
    auto w = std::make_unique<World>(); auto save = w->Save();
    save["state"]["completedWaves"] = completed; save["state"]["gridLevel"] = grid; save["state"]["energy"] = 10000;
    Load(*w, save); return w;
}
[[maybe_unused]] void Schedule(World& w) {
    for (int frame = 0; frame < 12000 && w.RemainingSpawns(); ++frame) {
        w.Tick(1.0f / 60);
        if (w.NextSpawnRow() >= 0) w.CommitSpawn();
    }
    w.CompleteAssault();
}

/** 大量并网机组没有总功率上限。净耗要计入支援，且不能把满电后的弃电算作回充。 */
void CheckMeter() {
    auto w = Fixture(146);
    auto seed = w->Save();
    auto& s = seed["state"];
    s["energy"] = 300000;
    s["columns"] = s["rows"] = 20;
    Load(*w,seed);
    for (int i = 0; i < 21; ++i) {
        const int slot = FactoryIndex(4+i/10,2*(i%10));
        Check(w->Build(slot,Machine::Reactor,0) && w->ConnectPower(MainPowerSource,slot), "build grid");
        if (i < 19) Check(w->SetMachineRunning(slot,true), "schedule reactor");
    }
    Check(w->Build(2,Machine::Overdrive,0) && w->Build(3,Machine::FieldRepair,0) && w->StartAssault(), "start meter");
    Check(w->Power().reactors == 21 && w->Power().online == 19 && w->Power().generation == 19*96, "uncapped generation");
    w->Tick(.4f);
    Check(w->WaveSpill() > .2 && std::abs(w->RecentBalance()) < 1e-6, "spill does not add charge");
    Check(w->CommitSupport(2) && w->CommitSupport(3) && !w->CommitSupport(2), "two pulses once");
    Check(w->Power().demand == 0 && std::abs(w->Meter().peakPulse - .65) < 1e-6
        && std::abs(w->RecentBalance() + .65) < 1e-6, "apparent surplus, actual drain");
    auto active = w->Save();
    Load(*w,active);
    Check(w->Save() == active && w->Meter().direct.at(Machine::Overdrive) == .35, "meter restore");
    w->Tick(13);
    Check(std::abs(w->RecentBalance()) < 1e-6 && std::abs(w->Meter().DirectKwh() - .65) < 1e-6, "window expires, wave totals persist");
    Check(std::abs(w->WaveBalance() - (w->StoredElectricity()-1)) < 1e-6, "charge conserved");
    active["schemaVersion"] = 21;
    for (const char* key : {"state","checkpoint"}) active[key].erase("powerMeter");
    Load(*w,active);
    Check(w->Meter().partial && w->Meter().DirectKwh() == 0 && w->RecentBalance() == 0, "old totals cannot imply historical breakdown");
    w->RecordBreach(); w->RecordBreach(); w->RecordBreach();
    Check(w->Retry() && w->WaveConsumption() == 0 && w->Meter().peakPulse == 0, "meter retry");
}

struct SupplyResult { int requested = 0, supplied = 0, focusMissed = 0; };
/** 覆盖真实开波/收波和检查点入口，精确比较原始水温和库存。 */
void CheckReactorHandoff() {
    auto w = Fixture(20);
    Check(w->Build(5, Machine::Reactor, 0) && w->Build(3, Machine::WellPump, 0), "build station and well");
    Check(w->ConnectPower(MainPowerSource, 5) && w->ConnectPower(StarterPowerBox, 3) && w->SetMachineRunning(5,true), "wire station and pump");
    Check(w->ConnectPipe(5,0,3) && w->ConnectPipe(5,1,3) && w->ReactorKits() == 4, "shared starting emergency kits and two hoses");
    Check(w->StartAssault() && w->SetReactorMode(5,1), "start real overload");
    auto forced = w->Save();
    auto& fixture = forced["state"]["cells"][5]["reactor"];
    fixture["baseFaultIn"] = .05; fixture["water"] = 48.375; fixture["temperature"] = 77.125;
    Load(*w,forced); w->Tick(.2f);
    const int pipe = w->ReactorAt(5).waveFault;
    Check(pipe >= 0 && w->ReactorAt(5).loose[pipe], "a connected hose broke");
    auto end = w->Save();
    end["state"]["spawned"] = end["state"]["assaultTypes"].size(); end["state"]["remainingSpawns"] = 0;
    Load(*w,end);
    const auto water = w->ReactorAt(5).water, temperature = w->ReactorAt(5).temperature;
    w->CompleteAssault(); w->Tick(120);
    Check(w->State()==Phase::Planning && w->ReactorAt(5).loose[pipe] && w->ServicePipe(5,pipe)
        && !w->ServicePipe(5,pipe) && w->ReactorKits()==4, "planning reconnects damaged hose for free, once");
    const auto prep = w->Save(); Load(*w,prep);
    Check(w->StartAssault() && w->ReactorAt(5).water==water && w->ReactorAt(5).temperature==temperature,
        "water and temperature survive settlement, planning wait, service, save/load and start exactly");
    w->Build(7,Machine::Switch,0); w->Connect(7,5,0);
    auto active = w->Save(); auto& reactor = active["state"]["cells"][5]["reactor"];
    reactor["baseFaultIn"]=.9; reactor["grace"]=0; reactor["faultBudget"]=1;
    Load(*w,active); w->Tick(2);
    Check(w->ReactorKits()==3 && w->ReactorAt(5).repairing>=0, "existing switch permits exactly one paid repair");
    const auto midway = w->Save(); Load(*w,midway); w->Tick(5);
    Check(w->ReactorKits()==3 && w->ReactorAt(5).repairing<0 && !w->ReactorAt(5).loose[0] && !w->ReactorAt(5).loose[1], "paid repair resumes once");
    w->RecordBreach(); w->RecordBreach(); w->RecordBreach();
    const auto old = ExpectedWorkshopRetry(prep, midway);
    Check(w->Retry() && w->Save()==old, "retry restores exact pre-assault reactor and kits");
    auto corrupt=old; corrupt["state"]["cells"][5]["reactor"]["pumps"][0]=5;
    std::string error; Check(!w->Load(corrupt,error) && w->Save()==old, "invalid water source rejects atomically");
    w->Tasks().OnWaveCompleted(20);
    Check(w->Tasks().Offers()[2].reactorKits==2 && w->AcceptCommission(2), "medium supply offer advertises its kits");
    const auto task=w->Tasks().Active()[0]; w->Tasks().Record(task.goal, task.target);
    Check(w->ClaimCommission(0) && w->ReactorKits()==6 && !w->ClaimCommission(0), "kits only credited once on claim");
    Check(w->StartAssault(), "commission reserve survives start");
    auto stable = w->Save(); auto& twin = stable["state"]["cells"][5]["reactor"];
    twin["baseFaultIn"]=-1; twin["faultBudget"]=10; twin["water"]=100; twin["temperature"]=42;
    Load(*w,stable); w->SetReactorMode(5,1); w->Tick(22);
    Check(w->ReactorAt(5).power>159 && w->ReactorAt(5).water==100 && w->ReactorAt(5).temperature<60
        && w->ReactorAt(5).faultBudget<10, "two powered hoses sustain boost but do not remove overload risk");
    Load(*w,stable); w->Tick(22);
    Check(w->ReactorAt(5).faultBudget==10 && w->ReactorAt(5).temperature!=42, "normal mode drifts without overload faults");
    auto legacy = stable; legacy["schemaVersion"]=11;
    UseLegacyBlueprintLayout(legacy);
    for (const auto* name : {"state","checkpoint"}) {
        legacy[name].erase("reactorKits"); legacy[name].erase("reactorRandom");
        legacy[name]["cells"][5].erase("reactor");
        legacy[name]["cells"][3] = legacy[name]["cells"][8];
    }
    Load(*w,legacy); w->Tick(35);
    Check(w->ReactorAt(5).water==100 && w->ReactorAt(5).power==96 && !w->SetReactorMode(5,1),
        "legacy paid assault retains rated power until a chance to install plumbing");
}
/** 覆盖事故源拆除、旧档中的震区与已许可热机，以及停机冷却后的完整重启。 */
void CheckReactorRecovery() {
    auto w = Fixture(17);
    constexpr int reactor = 5, well = 3, grower = 25;
    Check(w->Build(reactor, Machine::Reactor, 0) && w->Build(well, Machine::WellPump, 0)
        && w->Build(grower, Machine::Grower, 0), "build cooling and nearby production");
    Check(w->ConnectPower(MainPowerSource, reactor) && w->ConnectPower(StarterPowerBox, well)
        && w->ConnectPower(StarterPowerBox, grower) && w->ConnectPipe(reactor, 0, well), "connect cooling");
    Check(w->SetMachineRunning(well, false) && w->SetMachineRunning(reactor, true) && w->StartAssault(), "dry startup");
    // 从满水冷机自然运行到事故发生的第一拍。
    for (int step = 0; step < 3000 && !w->ReactorAt(reactor).wreck; ++step) w->Tick(FactoryStep);
    Check(w->ReactorAt(reactor).wreck && w->ReactorShockRemaining(reactor) > 3.9f && !w->Enabled(grower), "blast stops nearby processing");
    auto accident = w->Save();
    accident["state"]["spawned"] = accident["state"]["assaultTypes"].size();
    accident["state"]["remainingSpawns"] = 0;
    auto legacy = accident;
    legacy["schemaVersion"] = 12;
    UseLegacyBlueprintLayout(legacy);
    for (const char* key : {"state", "checkpoint"}) {
        legacy[key].erase("powerMeter");
        auto& origin = legacy[key]["cells"][reactor];
        origin["reactor"]["shockLeft"] = origin.value("reactorShockLeft", 0.f);
        origin.erase("reactorShockLeft");
    }
    Load(*w, legacy);
    auto migrated = accident;
    PowerMeter legacyMeter;
    legacyMeter.partial = true;
    legacyMeter.balances.front() = w->WaveBalance();
    migrated["state"]["powerMeter"] = legacyMeter.Save();
    migrated["state"]["oldSchedule"] = migrated["checkpoint"]["oldSchedule"] = true;
    Check(w->Save() == migrated, "v12 migrates active and checkpoint shock timers and retains their original schedule");
    Check(w->Remove(reactor + 1) && !w->Enabled(grower), "removing wreck by its right tile keeps stun");
    w->Tick(2);
    const auto cleared = w->Save(); Load(*w, cleared);
    Check(!w->Enabled(grower) && w->ReactorShockRemaining(reactor) > 1.9f, "shock survives save with no reactor");
    w->Tick(2.1f);
    Check(w->Enabled(grower) && w->ReactorShockRemaining(reactor) == 0, "shock expires without its source");

    Load(*w, accident);
    w->CompleteAssault();
    Check(w->RestoreReactor(reactor) && !w->SetMachineRunning(reactor, true)
        && !w->Enabled(grower), "repair preserves heat and remaining shock");
    if (w->ReactorAt(reactor).loose[0]) Check(w->ServicePipe(reactor, 0), "reconnect cooling during planning");
    Check(w->SetMachineRunning(well, true), "restore well power");
    auto hot = w->Save();
    hot["state"]["cells"][reactor]["manual"] = true; // 旧版允许过热机组预先勾选开机
    hot["state"]["cells"][reactor]["reactor"]["loose"][0] = true;
    Load(*w, hot);
    Check(w->BlockedReactorStart() == reactor && !w->StartAssault(true) && w->Save() == hot, "blocked start changes no pipes, fees or checkpoint");
    Check(w->SetMachineRunning(reactor, false) && w->LooseReactorPipes().size() == 1
        && w->ReactorStartTotal() == 0 && w->StartAssault(true) && !w->ReactorAt(reactor).loose[0], "offline cooling can reconnect before a free start");
    w->Tick(30);
    Check(w->ReactorAt(reactor).water == 100 && !w->ReactorAt(reactor).NeedsCooldownBeforeStart(), "powered well refills cooling reactor");
    auto finish = w->Save();
    finish["state"]["spawned"] = finish["state"]["assaultTypes"].size(); finish["state"]["remainingSpawns"] = 0;
    Load(*w, finish); w->CompleteAssault();
    Check(w->SetMachineRunning(reactor, true), "cooled reactor accepts permission");
    const auto energy = w->Energy();
    Check(w->StartAssault() && w->Energy() == energy - ReactorStartCost, "safe restart charges once");
    w->Tick(5);
    Check(!w->ReactorAt(reactor).wreck && w->ReactorAt(reactor).power == 96, "reactor runs after repair and cooling");
}
/** 同预算、同布局、满库存连续十波的供需压力代理；不把供弹成功率冒充原生战斗胜率。 */
SupplyResult CompareDispatch(int mode, int grid = 5, float focusDemand = 1.35f) {
    auto w = Fixture(22, grid);
    // 生产结构对应后期豌豆 + 冰瓜两套供弹。三案购买同样传感器/门，只改变接线。
    for (int row = 0; row < Rows; ++row) {
        const int i = FactoryIndex(row, 0);
        for (auto [offset, type] : {std::pair{2, Machine::Grower}, {3, Machine::Feeder}, {5, Machine::MelonGrower}, {6, Machine::Cooler}, {7, Machine::Feeder},
            {8, Machine::StockSensor}, {9, Machine::Not}, {10, Machine::StockSensor}, {11, Machine::Not},
            {12, Machine::EnemySensor}, {13, Machine::And}, {14, Machine::StockSensor}, {15, Machine::Not}, {16, Machine::Or}}) {
            auto doc = w->Save(); doc["state"]["columns"] = 20; Load(*w, doc);
            w->RefundEnergy(10000); Check(w->Build(i + offset, type, 0), "comparison build");
            if (RatedPower(type)) { w->Upgrade(i + offset); if (type != Machine::Grower) w->Upgrade(i + offset); }
        }
        for (int box : {i + 17, i + 18}) {
            Check(w->Build(box, Machine::PowerBox, 0) && w->ConnectPower(MainPowerSource, box), "comparison branch");
        }
        w->ConnectPower(i + 17, i + 2); w->ConnectPower(i + 18, i + 5); w->ConnectPower(i + 18, i + 6);
        w->SetFilter(i + 3, 0); w->SetFilter(i + 7, 4); w->SetPlan(i + 6, 1);
        w->SetAmmoQuota(row, Ammo::IceMelon, 60);
        w->SetFilter(i + 8, 0); w->SetSetting(i + 8, 10);
        w->SetFilter(i + 10, 4); w->SetSetting(i + 10, 60);
        const int alternate = (row + 2) % Rows;
        w->SetFilter(i + 14, 4); w->SetSetting(i + 14, 60); w->SetRoute(i + 14, alternate);
        w->SetSetting(i + 12, 3); w->SetRoute(i + 12, alternate);
        w->SetRoute(i + 7, alternate, 1); w->SetFilter(i + 7, 4, 1);
        if (mode) {
            w->Connect(i + 8, i + 9, 0); w->Connect(i + 9, i + 17, 0);
            w->Connect(i + 10, i + 11, 0);
            int control = i + 11;
            if (mode == 2) {
                w->Connect(i + 14, i + 15, 0);
                w->Connect(i + 12, i + 13, 0); w->Connect(i + 15, i + 13, 1);
                w->Connect(i + 13, i + 7, 1); // 备用路线受攻击且未满时，装填口转供备用路线。
                w->Connect(i + 13, i + 16, 0); w->Connect(i + 11, i + 16, 1); control = i + 16;
            }
            w->Connect(control, i + 18, 0);
        }
    }
    // 以真实光伏提供定额出力；两种调度方案共用相同设备与初始空电池。
    int pv = 0;
    for (int i = 0; i < CellCount && pv < grid * 2; ++i) {
        if (w->Cells()[i].type != Machine::Empty) continue;
        w->RefundEnergy(5000);
        if (w->Build(i, Machine::Photovoltaic, 0)) { w->ConnectPower(MainPowerSource, i); ++pv; }
    }
    auto save = w->Save(); save["state"]["energy"] = 50000; save["state"]["storedKwh"] = 0.;
    for (auto& lane : save["state"]["lanes"]) { lane["ammo"] = 20; lane["extraAmmo"][2] = 60; }
    Load(*w, save);
    SupplyResult result; std::array<float, Rows> pea{}, ice{};
    for (int wave = 0; wave < 10; ++wave) {
        Check(w->StartAssault(), "continuous comparison start");
        for (int frame = 0; frame < 80 * 60; ++frame) {
            const int focus = w->FocusRoute(w->AssaultStage());
            std::array<int, Rows> enemies{}; enemies.fill(1); enemies[focus] = 6;
            w->ObserveFrontline(enemies, {});
            w->Tick(1.0f / 60);
            if (w->NextSpawnRow() >= 0) w->CommitSpawn();
            for (int row = 0; row < Rows; ++row) {
                pea[row] += .25f / 60; ice[row] += (row == focus ? focusDemand : .12f) / 60;
                if (pea[row] >= 1) { pea[row] -= 1; w->ReserveAmmo(row, Ammo::Pea); }
                if (ice[row] >= 1) {
                    ice[row] -= 1; ++result.requested;
                    if (w->ReserveAmmo(row, Ammo::IceMelon)) ++result.supplied;
                    else if (row == focus) ++result.focusMissed;
                }
            }
        }
        w->CompleteAssault(); Check(w->State() == Phase::Planning, "continuous comparison clear");
        const auto planning = w->Save(); w->Tick(100); Check(w->Save() == planning, "no between-wave stockpiling");
    }
    return result;
}
}

void TestWorkshopPower() {
    {
        auto fractional = Fixture(0);
        auto state = fractional->Save();
        state["state"]["storedKwh"] = 0;
        for (double sun : {12.1, 7.19}) {
            state["state"]["energy"] = sun;
            Load(*fractional, state);
            const double quoted = fractional->Purchasable(1.0);
            Check(fractional->BuyElectricity(1.0) && fractional->StoredElectricity() == quoted
                && fractional->Energy() == 0, "balance-limited purchase spends the exact fractional balance");
        }
    }
    Check(UpgradeCost(75, 1) == 75 && UpgradeCost(150, 2) == 300 && GridCosts[1] == 225 && GridCosts[5] == 1500, "only grid upgrades cost 1.5 times; machines and plants unchanged");
    auto w = Fixture(2);
    Check(!w->BuyElectricity(.25) && w->Build(26, Machine::Battery, 0) && w->ConnectPower(MainPowerSource, 26)
        && w->StorageCapacity() == 2.5 && w->BuyElectricity(.25) && w->Energy() == 9385, "empty expansion and exact quarter-kWh purchase");
    Check(w->StoredElectricity() == 1.25 && !w->CanConnectPower(-1, 26), "charged battery cannot be disconnected and lose bought power");
    Check(w->ElectricityPrice() == 60 && Fixture(7)->ElectricityPrice() == 60 && Fixture(8)->ElectricityPrice() == 90
        && Fixture(9)->ElectricityPrice() == 120 && Fixture(16)->ElectricityPrice() == 330 && Fixture(17)->ElectricityPrice() == 360 && Fixture(25)->ElectricityPrice() == 360, "wave price boundaries");
    for (int i = 2; i < 10; ++i) Check(w->Build(i, Machine::Grower, 1) && w->ConnectPower(StarterPowerBox, i), "overload machines");
    Check(std::abs(w->Power().speed - 1) < .001f, "exact capacity runs full speed");
    w->Build(22, Machine::Grower, 1); w->ConnectPower(StarterPowerBox, 22);
    Check(w->Power().speed == 1 && w->Power().demand == 108, "stored energy supplies any simultaneous load");
    const auto planning = w->Save(); w->Tick(60); Check(w->Save() == planning, "preparation fully freezes power and progress");
    w->StartAssault(); w->Tick(.5f);
    Check(!w->BuyElectricity(.25) && std::abs(w->StoredElectricity() - 1.235) < 1e-6, "meter actual consumption and lock purchases during assault");
    Check(std::abs(w->Cells()[2].clock - .5f) < .002f && w->Cells()[2].clock == w->Cells()[22].clock, "fair proportional processing independent of cell order");
    w->SetMachineRunning(22, false); const float clock = w->Cells()[22].clock;
    w->Tick(.5f); Check(w->MachinePower(22) == 0 && w->Power().speed == 1 && w->Cells()[22].clock == clock, "manual shutoff releases power and preserves work");
    auto replay = Fixture(); Load(*replay, w->Save()); w->Tick(.25f); replay->Tick(.25f); Check(w->Save() == replay->Save(), "mid-process resume deterministic");
    auto bad = w->Save(); bad["state"]["gridLevel"] = 6; std::string error;
    const auto intact = w->Save(); Check(!w->Load(bad, error) && w->Save() == intact, "invalid future tier rejected atomically");
    w = Fixture(); w->Build(2, Machine::Cooler, 0); w->ConnectPower(StarterPowerBox, 2);
    Check(std::abs(w->MachinePower(2) - 3.6f) < .001f, "starved cooler has standby load");
    w->Build(4, Machine::Grower, 0); w->ConnectPower(StarterPowerBox, 4); auto full = w->Save(); full["state"]["cells"][4]["stock"] = 5; Load(*w, full);
    Check(std::abs(w->MachinePower(4) - 1.8f) < .001f, "blocked machine retains standby draw");
    w->Build(6, Machine::Switch, 0); w->Configure(6); Check(!w->Connect(6, 4, 0), "processors no longer accept A"); w->Connect(6, StarterPowerBox, 0); w->StartAssault(); w->Tick(.5f);
    Check(w->MachinePower(4) == 0, "A closed releases standby load");
    for (const auto type : {Machine::Grower, Machine::Cooler, Machine::SporeGrower, Machine::MelonGrower, Machine::Recycler, Machine::RepairAssembler})
        Check(RatedPower(type, 3) * ProductionPeriod(type, 3) < RatedPower(type, 1) * ProductionPeriod(type, 1), "upgrades improve energy per item");
    for (const auto type : {Machine::Solar, Machine::Belt, Machine::Store, Machine::And, Machine::Cannon}) Check(RatedPower(type) == 0, "logistics controls and cannon remain outside grid");

    // 两个同级支路先公平分配，再提升其中一条优先级；绝不凭格位抢电。
    w = Fixture();
    auto depleted = w->Save(); depleted["state"]["storedKwh"] = 0.; Load(*w, depleted);
    auto efficient = depleted;
    efficient["state"]["commissions"]["traits"][static_cast<int>(Trait::EternalDay)] = 1;
    Load(*w, efficient);
    Check(w->Build(25, Machine::Windmill, 0) && w->ConnectPower(MainPowerSource, 25), "6 kW wind generation");
    const auto preview = w->PowerAfterBuild(Machine::Grower);
    Check(w->Build(2, Machine::Grower, 0) && w->ConnectPower(StarterPowerBox, 2), "connect previewed grower");
    Check(preview.demand == 6 && preview.speed == 1 && preview.supplied == w->Power().supplied
        && preview.demand == w->Power().demand && preview.speed == w->MachineSpeed(2), "preview and dispatch apply the same efficiency");
    Load(*w, depleted);
    for (int index : {25,26,27}) { Check(w->Build(index, Machine::Photovoltaic, 0) && w->ConnectPower(MainPowerSource, index), "PV generator connected"); }
    Check(w->Build(41, Machine::PowerBox, 0) && w->ConnectPower(MainPowerSource, 41), "second branch");
    Check(!w->ConnectPower(StarterPowerBox, 41) && !w->ConnectPower(MainPowerSource, 2), "no chained boxes or direct machine mains");
    for (int i = 2; i < 10; ++i) {
        Check(w->Build(i, Machine::Grower, 1), "priority processors");
        Check(w->MachinePower(i) == 0, "unwired processor draws nothing");
        w->ConnectPower(i < 5 ? StarterPowerBox : 41, i);
    }
    Check(std::abs(w->MachineSpeed(2) - .5625f) < .001f && w->MachineSpeed(2) == w->MachineSpeed(8), "12 over 16 squared shared fairly");
    w->SetPlan(StarterPowerBox, 1);
    Check(w->MachineSpeed(2) == 1 && std::abs(w->MachineSpeed(8) - .36f) < .001f, "priority gets 6 watts, normal shares remaining 6 of 10");
    const auto priorityPreview = w->PowerAfterBuild(Machine::Grower);
    Check(w->Build(22, Machine::Grower, 0) && w->ConnectPower(41, 22)
        && std::abs(priorityPreview.speed - w->Power().speed) < .0001f, "normal-branch preview preserves priority dispatch");
    w->Remove(22);
    w->SetMachineRunning(StarterPowerBox, false);
    Check(w->MachineSpeed(2) == 0 && w->MachineSpeed(8) == 1, "off branch frees all allocation");
    w->Remove(41); Check(w->Cells()[8].powerSource == -1 && w->MachineSpeed(8) == 0, "removing box disconnects its machines");
    // 维修包完整生产配送，准备期停机，修复原子扣除正确路线的包和阳光。
    w = Fixture(10, 4); w->Build(2, Machine::RepairAssembler, 0); w->Build(3, Machine::Feeder, 0);
    w->ConnectPower(StarterPowerBox, 2); w->SetFilter(3, static_cast<int>(Ammo::RepairKit)); w->SetRoute(3, 2);
    w->EnsureAmmoQuota(2, Ammo::RepairKit);
    auto repair = w->Save(); repair["state"]["cells"][2]["extraStock"][4] = 2; Load(*w, repair);
    w->Tick(10); Check(w->Save() == repair, "preparation freezes repair materials");
    w->StartAssault();
    for (int frame = 0; frame < 540; ++frame) { w->Tick(1.0f / 60); if (w->NextSpawnRow() >= 0) w->CommitSpawn(); }
    Check(w->Lanes()[2].Inventory(Ammo::RepairKit) == 2 && w->Cells()[2].Inventory(Ammo::Scrap) == 0, "scrap becomes kits and reaches the configured lane");
    const auto resources = w->Save();
    Check(!w->SpendRepair(1, 100) && w->Save() == resources, "wrong lane repair cannot charge sun");
    const double sun = w->Energy();
    Check(w->SpendRepair(2, 100) && w->Energy() == sun - 100 && w->Lanes()[2].Inventory(Ammo::RepairKit) == 1, "repair atomically spends one kit and sun");
    Load(*replay, w->Save()); Check(replay->Save() == w->Save(), "kit and power wires persist exactly");
    repair = w->Save(); repair["state"]["energy"] = 99; Load(*w, repair);
    Check(!w->SpendRepair(2, 100) && w->Save() == repair, "insufficient sun preserves kit");
    w = Fixture(8, 4); w->StartAssault();
    int focused = 0, total = 0; std::array<int, 3> stages{};
    while (w->RemainingSpawns()) {
        w->Tick(1.0f / 60); const int row = w->NextSpawnRow();
        if (row < 0) continue;
        const int stage = w->AssaultStage(); ++stages[stage]; ++total; focused += row == w->FocusRoute(stage);
        if (total == 4) { Load(*replay, w->Save()); Check(replay->NextSpawnRow() == row, "saved schedule matches preannouncement"); }
        w->CommitSpawn();
    }
    Check(total == 21 && focused > total / 2 && focused < total && stages[0] && stages[1] && stages[2], "focused waves retain total and secondary route harassment");
    // 旧档的主状态与检查点成对迁移。重试不重新收费，旧袭击结算后正式消耗储电。
    auto old = Fixture(17, 4); old->StartAssault();
    auto v10 = old->Save(); v10["schemaVersion"] = 10;
    UseLegacyBlueprintLayout(v10);
    for (const char* key : {"state", "checkpoint"}) for (const char* field : {"storedKwh","usedKwh","generatedKwh","spilledKwh","tailRemaining"}) v10[key].erase(field);
    Load(*old, v10); Check(old->LegacyAssault() && old->StoredElectricity() == 5.5, "paid grid levels migrate to storage");
    const auto migrated = old->Save(); Load(*old, migrated);
    old->RecordBreach(); old->RecordBreach(); old->RecordBreach();
    Check(old->Retry() && old->StoredElectricity() == 5.5 && old->StartAssault(), "migrated checkpoint survives round trip and retry");
    Schedule(*old); Check(!old->LegacyAssault(), "migration grace ends after one assault");
    auto plant = Fixture(17);
    Check(!plant->Build(9, Machine::Reactor, 0) && plant->Build(5, Machine::Reactor, 0) && !plant->Build(6, Machine::Battery, 0), "two-cell nuclear footprint");
    plant->ConnectPower(MainPowerSource, 5); plant->SetMachineRunning(5, true);
    const auto beforeNuclear = plant->Save(); const double initialSun = plant->Energy();
    Check(plant->StartAssault() && plant->Energy() == initialSun - ReactorStartCost && !plant->SetMachineRunning(5, false), "nuclear fee atomic and locked");
    plant->Tick(2); const auto active = plant->Save(); Load(*plant, active);
    Check(plant->Save() == active && plant->WaveGeneration() > 0 && plant->WaveSpill() > 0, "nuclear charge ledger round trip");
    plant->RecordBreach(); plant->RecordBreach(); plant->RecordBreach();
    const auto retryNuclear = ExpectedWorkshopRetry(beforeNuclear, active);
    Check(plant->Retry() && plant->Save() == retryNuclear, "nuclear retry restores unpaid startup");
    auto corrupt = retryNuclear; corrupt["state"]["storedKwh"] = 100000; Check(!plant->Load(corrupt, error) && plant->Save() == retryNuclear, "invalid battery load atomic");
    const auto brute = CompareDispatch(0), basic = CompareDispatch(1), smart = CompareDispatch(2);
    CheckMeter();
    CheckReactorHandoff();
    CheckReactorRecovery();
    std::cout << "Power supply comparison (10 full-stock-start continuous waves): requested=" << brute.requested
        << " supplied(all/basic/smart)=" << brute.supplied << '/' << basic.supplied << '/' << smart.supplied
        << " focusMissed=" << brute.focusMissed << '/' << basic.focusMissed << '/' << smart.focusMissed << '\n';
    Check(brute.requested == basic.requested && basic.requested == smart.requested, "same deterministic demand across budgets");
    Check(smart.focusMissed < brute.focusMissed && smart.supplied > brute.supplied, "dispatch benefits survive full stocks and continuous waves");
    for (int grid : {4, 6}) {
        const auto all = CompareDispatch(0, grid), dispatch = CompareDispatch(2, grid);
        std::cout << "Grid capacity=" << GridCapacities[grid - 1] << " supplied(all/dispatch)=" << all.supplied << '/' << dispatch.supplied
            << " focusMissed=" << all.focusMissed << '/' << dispatch.focusMissed << '\n';
    }
}
