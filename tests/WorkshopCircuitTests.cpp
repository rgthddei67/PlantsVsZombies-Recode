#include "Game/Workshop/Workshop.h"
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
// 这些用例隔离物流/配方行为，生产机显式接入起始箱；断电与配电由专项测试覆盖。
bool Build(Workshop::World& world, int index, Workshop::Machine type, int direction) {
    return world.Build(index, type, direction) && (!Workshop::RatedPower(type)
        || world.ConnectPower(Workshop::StarterPowerBox, index));
}

using namespace Workshop;
void Check(bool ok, const char* reason) {
    if (!ok) { std::cerr << "FAILED workshop circuits: " << reason << '\n'; std::exit(1); }
}
std::unique_ptr<World> Fixture(int wave = 8) {
    auto world = std::make_unique<World>(); auto save = world->Save(); std::string error;
    save["state"]["completedWaves"] = wave; save["state"]["energy"] = 10000;
    Check(world->Load(save, error), "unlocked fixture"); return world;
}
void Load(World& world, const nlohmann::json& save) {
    std::string error;
    if (!world.Load(save, error)) { std::cerr << error << '\n'; Check(false, "fixture or snapshot reload"); }
}
void Step(World& world, float seconds) {
    for (int n = 0; n < static_cast<int>(seconds * 60); ++n) {
        world.Tick(1.0f / 60);
        if (world.NextSpawnRow() >= 0) world.CommitSpawn();
    }
}
}

void TestWorkshopCircuits() {
    // 电路使用同拍输入快照；准备期冻结，带状态的延时/脉冲和上下限控制跨读档续接。
    {
        auto world = Fixture(10), restored = Fixture(10); auto& w = *world;
        Check(w.Build(2, Machine::Switch, 0) && w.Build(3, Machine::DelayRelay, 0)
            && w.Build(4, Machine::Pulse, 0) && w.Build(5, Machine::Store, 0)
            && w.Build(6, Machine::StockRegulator, 0), "advanced circuit build");
        Check(w.SetSetting(3, 1) && w.SetSetting(4, 1) && w.Connect(2, 3, 0) && w.Connect(2, 4, 0)
            && w.Connect(5, 6, 0) && w.SetFilter(6, 0) && !w.Connect(2, 4, 1), "real ports and inventory source");
        const auto planning = w.Save(); Step(w, 2);
        Check(w.Save() == planning, "new circuit clocks freeze during planning");
        Check(w.StartAssault(), "advanced circuit start"); Step(w, .75f);
        Check(!w.Cells()[3].signal && w.Cells()[4].signal, "pulse starts immediately while delay waits");
        Load(*restored, w.Save()); Step(w, 1); Step(*restored, 1);
        Check(w.Save() == restored->Save() && w.Cells()[3].signal && !w.Cells()[4].signal,
            "mid-pulse save resumes and steady high does not retrigger");
        Check(w.Configure(2), "lower input"); Step(w, .75f);
        Check(!w.Cells()[3].signal && w.Cells()[3].clock == 0, "delay resets when input falls");
        Check(w.Configure(2), "new rising edge"); Step(w, .75f);
        Check(w.Cells()[4].signal, "later edge triggers a fresh pulse");
        Check(w.Connect(2, 4, 0), "reconnect live-high source"); Step(w, .75f);
        Check(!w.Cells()[4].signal, "rewiring cancels pulse without inventing an input edge");
        auto save = w.Save();
        auto stock = [&](int amount) {
            save = w.Save(); save["state"]["cells"][5]["stock"] = amount; Load(w, save); Step(w, .5f);
        };
        stock(9); Check(w.Cells()[6].signal, "below lower threshold starts replenishment");
        stock(25); Check(w.Cells()[6].signal, "middle band retains on");
        stock(40); Check(!w.Cells()[6].signal, "upper threshold stops replenishment");
        stock(25); Check(!w.Cells()[6].signal, "middle band retains off after reload");
        const auto before = w.Save();
        Check(!w.SetUpperSetting(6, 10) && !w.SetSetting(6, 40) && w.Save() == before,
            "crossed thresholds are rejected atomically");
        w.RecordKill(123); const int scrap = w.WaveScrap(); Load(w, w.Save()); w.RecordKill(123);
        Check(w.WaveScrap() == scrap, "revived stable ID cannot award scrap again after reload");
    }
    // 同一装填口既是计量来源，又由计数器选择路线，连续出货不能漏计或多送一份。
    auto batch = Fixture(); auto& b = *batch;
    Check(Build(b, 2, Machine::Store, 0) && Build(b, 3, Machine::Feeder, 0)
        && Build(b, 4, Machine::Counter, 0), "batch line");
    Check(b.SetRoute(3, 0, 0) && b.SetRoute(3, 1, 1) && b.SetCounterMode(4, CounterMode::Transferred)
        && b.SetCounterOutput(4, CounterOutput::Toggle) && b.SetSetting(4, 10)
        && b.Connect(3, 4, 0) && b.Connect(4, 3, 1), "closed-loop batch routing");
    auto save = b.Save(); save["state"]["cells"][2]["stock"] = 20; Load(b, save);
    Check(b.StartAssault(), "batch start"); Step(b, 7);
    Check(b.Lanes()[0].ammo == 10 && b.Lanes()[1].ammo == 10 && b.Cells()[4].count == 0
        && !b.Cells()[4].signal && b.Cells()[3].transferredItems[0] == 20, "exact 10 / 10 repeated batch");
    auto replay = Fixture(); Load(*replay, b.Save()); Step(*replay, 1); Step(b, 1);
    Check(replay->Save() == b.Save(), "batch reload does not replay old output");
    Check(b.SetCounterMode(4, CounterMode::Produced) && b.Cells()[4].inputs[0] == -1
        && !b.Connect(3, 4, 0), "incompatible source removed on counting mode change");

    // 蓝图生产机沿用产出计量；切换计量方式和读档均不能断线或补计历史产量。
    auto pressure = Fixture(6); auto& p = *pressure;
    save = p.Save(); save["state"]["commissions"]["blueprints"][static_cast<int>(Blueprint::PressureGrower)] = true;
    Load(p, save);
    Check(Build(p, 2, Machine::PressureGrower, 0) && Build(p, 3, Machine::Store, 0)
        && Build(p, 4, Machine::Counter, 0) && p.SetCounterMode(4, CounterMode::Produced)
        && p.SetSetting(4, 3) && p.Connect(2, 4, 0), "pressure grower production counter connects");
    Check(p.StartAssault(), "pressure counter start"); Step(p, 3);
    Check(p.Cells()[2].producedItems[0] == 3 && p.Cells()[4].count == 3 && p.Cells()[4].signal,
        "pressure output reaches the real counter threshold");
    Check(p.SetCounterMode(4, CounterMode::Transferred) && p.SetCounterMode(4, CounterMode::Produced)
        && p.Cells()[4].inputs[0] == 2 && p.Cells()[4].count == 0, "pressure counting mode changes retain source and reset baseline");
    Load(*replay, p.Save()); Step(p, 1); Step(*replay, 1);
    Check(p.Cells()[4].count == 1 && p.Save() == replay->Save(), "pressure counter reload counts only new production");

    auto split = Fixture(); auto& s = *split;
    Check(Build(s, 2, Machine::Splitter, 0) && Build(s, 3, Machine::Store, 0)
        && Build(s, 22, Machine::Store, 0) && Build(s, 4, Machine::Switch, 0)
        && Build(s, 5, Machine::Switch, 0) && s.SetStrictSplit(2, true)
        && s.Connect(4, 2, 1) && s.Connect(5, 2, 0), "strict routing controls");
    save = s.Save(); save["state"]["cells"][2]["stock"] = 3; save["state"]["cells"][22]["stock"] = 60;
    Load(s, save); Check(s.StartAssault(), "strict start"); Step(s, 1);
    Check(s.Cells()[2].stock == 3 && s.Cells()[3].stock == 0, "blocked selected exit does not fall back");
    Check(s.Configure(4), "choose forward"); Step(s, 1);
    Check(s.Cells()[3].stock == 3 && s.Cells()[22].stock == 60, "B low selects forward only");
    Check(s.Configure(5), "disable output"); Step(s, .5f);
    save = s.Save(); save["state"]["cells"][2]["stock"] = 1; Load(s, save); Step(s, 1);
    Check(s.Cells()[2].stock == 1, "A low really stops splitter output");

    auto cooler = Fixture(); auto& c = *cooler;
    Check(Build(c, 2, Machine::Cooler, 0) && Build(c, 4, Machine::Switch, 0)
        && c.Configure(4) && c.Connect(4, 2, 1) && Build(c, 5, Machine::Counter, 0)
        && c.SetCounterMode(5, CounterMode::Produced) && c.Connect(2, 5, 0), "recipe selection and production counting");
    save = c.Save(); save["state"]["cells"][2]["stock"] = 2; save["state"]["cells"][2]["extraStock"][1] = 2;
    Load(c, save); Check(c.StartAssault(), "cooler start"); Step(c, 1);
    Check(c.Cells()[2].processing && c.Cells()[2].recipe == 0 && c.Configure(4), "switch during processing");
    Step(c, .5f); Check(c.ActivePlan(2) == 1 && c.Cells()[2].recipe == 0, "finish old unit before changing recipe");
    Step(c, 4); Check(c.Cells()[2].iceStock == 1 && c.Cells()[2].Inventory(Ammo::IceMelon) == 1
        && c.Cells()[2].stock == 1 && c.Cells()[2].Inventory(Ammo::Melon) == 1 && c.Cells()[5].count == 2,
        "both recipes conserve all stocks and count finished units");
    Load(*replay, c.Save()); Step(c, 3); Step(*replay, 3);
    Check(c.Save() == replay->Save(), "in-process recipe and observation survive reload");
    Check(c.SetFilter(5, static_cast<int>(Ammo::IceMelon)), "filter baseline reset"); Step(c, 1);
    Check(c.Cells()[5].count == 0, "new filter does not retro-count old production");

    // 库存器 + 非门/与门 + 记忆器让一台冷凝机自动补两类库存，到量后停机。
    auto shared = Fixture(); auto& q = *shared;
    Check(Build(q, 2, Machine::Cooler, 0), "shared cooler");
    for (int i : {4, 5}) Check(Build(q, i, Machine::StockSensor, 0) && q.Connect(2, i, 0) && q.SetSetting(i, 2), "quota sensor");
    Check(q.SetFilter(4, 1) && q.SetFilter(5, 4) && Build(q, 6, Machine::Latch, 0)
        && q.Connect(4, 6, 0) && q.Connect(5, 6, 1) && q.Connect(6, 2, 1)
        && Build(q, 7, Machine::And, 0) && q.Connect(4, 7, 0) && q.Connect(5, 7, 1)
        && Build(q, 8, Machine::Not, 0) && q.Connect(7, 8, 0) && q.Connect(8, StarterPowerBox, 0), "dual stock feedback");
    save = q.Save(); save["state"]["cells"][2]["stock"] = 5; save["state"]["cells"][2]["extraStock"][1] = 5;
    Load(q, save); Check(q.StartAssault(), "feedback start"); Step(q, 25);
    Check(q.Cells()[2].iceStock >= 2 && q.Cells()[2].Inventory(Ammo::IceMelon) >= 2 && !q.Enabled(StarterPowerBox), "both quotas met and shared production stops");
    const auto outputCount = q.Cells()[2].producedItems; Step(q, 10);
    Check(q.Cells()[2].producedItems == outputCount, "feedback remains stopped without consuming extras");

    auto cannon = Fixture(); auto& n = *cannon;
    for (int i = 2; i <= 7; ++i) Check(Build(n, i, Machine::Cannon, 0), "unlimited affordable cannons");
    Check(n.SetRoute(2, 0, 0) && n.SetRoute(2, 3, 1) && n.SetFilter(2, 4, 1), "dual cannon profiles");
    save = n.Save(); save["state"]["cells"][2]["extraStock"] = {0, 6, 6, 0, 0}; Load(n, save);
    const auto planning = n.Save(); Step(n, 100);
    Check(n.Save() == planning && !n.BeginCannonVolley(2), "new cannon cannot charge or fire during preparation");
    Check(n.StartAssault(), "cannon start"); Step(n, 11.9f); Check(!n.BeginCannonVolley(2), "twelve seconds required");
    Step(n, .2f); Check(n.BeginCannonVolley(2) && n.Cells()[2].Inventory(Ammo::Melon) == 3
        && n.Cells()[2].volleyRemaining == 3 && !n.BeginCannonVolley(2), "reserve exactly three once");
    Check(n.Save()["state"]["defense"]["shots"][0] == 0, "queued cannon rounds are not observed fire");
    n.CommitCannonShot(2); Check(n.SetPlan(2, 1), "switch during volley");
    Check(n.Save()["state"]["defense"]["lobbed"][0] == 1, "first cannon shot is visible to the commander");
    Load(*replay, n.Save()); Step(n, .4f); Step(*replay, .4f);
    while (n.CannonShotReady(2)) n.CommitCannonShot(2);
    while (replay->CannonShotReady(2)) replay->CommitCannonShot(2);
    Check(n.Save() == replay->Save() && n.Cells()[2].transferredItems[3] == 3 && n.Cells()[2].transferredItems[4] == 0
        && n.Cells()[2].volleyRoute == 0, "mid-volley load preserves remaining shots and locked profile");
    Step(n, 12); Check(n.BeginCannonVolley(2) && n.Cells()[2].volleyRoute == 3 && n.Cells()[2].volleyAmmo == Ammo::IceMelon,
        "next volley uses second profile");
    while (n.RemainingSpawns() > 0) Step(n, .1f);
    n.CompleteAssault(); Check(n.State() == Phase::Assault, "early wave completion waits for reserved volley");
    Load(*replay, n.Save()); Step(*replay, TailDuration + 1); replay->CompleteAssault();
    Check(replay->State() == Phase::Planning && replay->Cells()[2].volleyRemaining > 0, "timed carry preserves committed volley");
    Load(*replay, replay->Save());
    Check(replay->StartAssault(), "resume carried cannon volley");
    while (replay->CannonShotReady(2)) replay->CommitCannonShot(2);
    const auto carried = replay->Save()["state"]["defense"];
    Check(carried["shots"][0] == 0 && carried["cold"][3] == 3, "count carried shots only in the wave that fires them");
    while (n.CannonShotReady(2)) n.CommitCannonShot(2);
    n.CompleteAssault(); Check(n.State() == Phase::Planning, "wave completes once volley emitted");
    const auto report = n.Save()["state"]["defense"];
    Check(report["shots"] == nlohmann::json::array({3,0,0,3,0}) && report["lobbed"] == report["shots"]
        && report["cold"] == nlohmann::json::array({0,0,0,3,0}), "both cannon profiles use the locked ammo and route");
    auto locked = Fixture(6); Check(locked->Build(2, Machine::Cannon, 0) && !locked->SetFilter(2, 4, 1), "ice cannon profile locked until eight");

    auto controls = Fixture(); auto& l = *controls;
    Check(Build(l, 3, Machine::Switch, 0) && Build(l, 4, Machine::Counter, 0)
        && l.RemoveRefund(3) == 5 && l.RemoveRefund(4) == 15, "controls retain reduced prices");
    const auto original = l.Save(); save = original; save["state"]["cells"][3]["paidCost"] = -1; std::string error;
    Check(!l.Load(save, error) && l.Save() == original, "invalid new state rejected transactionally");

    auto usability = Fixture(); auto& u = *usability;
    u.StartPlantCooldown("pea", 7.5f);
    Check(u.PlantCooldown("pea") == 0, "preparation has no planting cooldown");
    Check(u.StartAssault(), "cooldown assault"); u.StartPlantCooldown("pea", 7.5f); Step(u, 2);
    Check(u.PlantCooldown("pea") > 5.4f && u.PlantCooldown("snowpea") == 0, "species independent cooldown uses game time");
    Load(*replay, u.Save()); Check(replay->Save() == u.Save(), "cooldown survives save without refresh");
    Step(u, 6); Check(u.PlantCooldown("pea") == 0, "planting cooldown expires");
    u.StartPlantCooldown("wallnut", 25); u.RecordBreach(); u.RecordBreach(); u.RecordBreach();
    Check(u.Retry() && u.PlantCooldown("wallnut") == 0, "retry returns to ready planning cards");
    Check(Build(u, 2, Machine::Belt, 0) && Build(u, 3, Machine::Cooler, 0) && Build(u, 4, Machine::Feeder, 0), "material hint line");
    save = u.Save(); save["state"]["cells"][2]["extraStock"][1] = 1; Load(u, save);
    const auto beforeWarning = u.Save();
    Check(u.MaterialWarning(3).find("西瓜") != std::string::npos && u.Save() == beforeWarning, "actual melon versus pea recipe warns without mutation");
    Check(u.SetPlan(3, 1) && u.MaterialWarning(3).empty(), "recipe correction resolves warning");
    save = u.Save(); save["state"]["cells"][3]["extraStock"][2] = 1; Load(u, save);
    Check(u.MaterialWarning(4).find("冰瓜") != std::string::npos, "feeder warns about incoming incompatible ammunition");
    Check(u.SetFilter(4, 4) && u.MaterialWarning(4).empty(), "feeder correction resolves warning");

}
