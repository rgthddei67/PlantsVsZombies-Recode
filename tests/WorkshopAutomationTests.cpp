#include "Game/Workshop/WorkshopGuide.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <source_location>

namespace {
using namespace Workshop;
using M = Machine;
void Check(bool ok, std::source_location at = std::source_location::current()) {
    if (!ok) { std::cerr << "Workshop automation failed at line " << at.line() << '\n'; std::exit(1); }
}

/** 原厂区和东区共用一块地图，物流、双格足迹、复制和回退不能靠相邻编号推算。 */
void TestEastWing() {
    World w;
    auto base = w.Save();
    base["schemaVersion"] = 21;
    auto& state = base["state"];
    state["columns"] = state["rows"] = 20;
    state["completedWaves"] = EastWingWave;
    state["energy"] = 200000;
    std::string error;
    Check(w.Load(base,error) && w.Cells()[40].type == M::PowerBox && w.Cells()[20].type == M::Solar);
    Check(w.StartAssault() && w.Expand() && w.Build(400,M::Belt,0));
    Check(w.Load(w.Save(),error));
    w.RecordBreach(); w.RecordBreach(); w.RecordBreach();
    Check(w.Retry() && w.Columns() == 20 && w.Cells()[400].type == M::Empty && w.Save()["state"]["cells"].size() == WingCells);
    const auto budget = w.Energy();
    while (w.Expand()) {}
    Check(w.Columns() == MaxColumns && w.FactoryRows() == MaxRows && budget-w.Energy() == EastWingCost*10);
    for (int i=0; i<CellCount; ++i) Check(FactoryIndex(FactoryRow(i),FactoryColumn(i)) == i);
    const int reactor = FactoryIndex(2,19), pump = FactoryIndex(3,20), box = FactoryIndex(3,18);
    Check(w.Build(reactor,M::Reactor,0) && w.FootprintOwner(FactoryIndex(2,20)) == reactor);
    Check(!w.Build(FactoryIndex(2,20),M::Belt,0) && !w.Build(FactoryIndex(2,39),M::Reactor,0));
    Check(w.Build(box,M::PowerBox,0) && w.Build(pump,M::WellPump,0) && w.ConnectPower(box,pump));
    Check(w.Build(FactoryIndex(2,21),M::Switch,0) && w.Connect(FactoryIndex(2,21),box,0));
    Check(w.ConnectPipe(reactor,0,pump));
    const auto copy = Layout::Read(w.CaptureLayout(FactoryIndex(2,18),FactoryIndex(3,21)).Save());
    for (int col : {3,18,31}) {
        Check(w.Paste(copy,FactoryIndex(6,col)));
        Check(w.Cells()[FactoryIndex(7,col)].inputs[0] == FactoryIndex(6,col+3));
        Check(w.Cells()[FactoryIndex(7,col+2)].powerSource == FactoryIndex(7,col));
        Check(w.ReactorAt(FactoryIndex(6,col+1)).pumps[0] == FactoryIndex(7,col+2));
    }
    const int west = FactoryIndex(0,19), east = FactoryIndex(0,20);
    Check(w.Build(west,M::Grower,0) && w.Build(east,M::Store,0) && w.ConnectPower(StarterPowerBox,west));
    Check(w.Build(CellCount-1,M::Switch,0) && !w.CanBuild(CellCount,M::Switch,0));
    const auto full = w.Save();
    Check(w.Load(full,error) && w.Save() == full && w.StartAssault());
    for (int i=0; i<200; ++i) w.Tick(FactoryStep);
    Check(w.Cells()[east].stock == 1);
    Check(w.Load(w.Save(),error) && w.Remove(FactoryIndex(2,20)) && w.Cells()[reactor].type == M::Empty);
}

/** 每台机按植物分开计时，拆机时卡片可能还在冷却，即使机身已就绪也要接续。 */
void TestReplanterCards() {
    World w;
    auto seed = w.Save();
    seed["state"]["completedWaves"] = 25;
    seed["state"]["energy"] = 50000;
    std::string error;
    Check(w.Load(seed,error) && w.Build(1,M::Replanter,0) && w.Build(2,M::Replanter,0) && w.StartAssault());
    w.StartPlantCooldown("wallnut", 26, 1);
    w.StartPlantCooldown("wallnut", 20);
    Check(w.PlantCooldown("wallnut",2) == 0 && w.PlantCooldown("pea",1) == 0);
    Check(w.CommitSupport(1) && w.SetRoute(1,4) && w.Tick(9) && w.Cells()[1].clock == 0);
    const auto layout = w.CaptureLayout(1,1);
    Check(w.Remove(1) && w.Load(w.Save(),error) && w.Tick(1) && w.Paste(layout,3));
    Check(w.PlantCooldown("wallnut",3) > 15.9f && w.PlantCooldown("wallnut",3) < 16.1f);
    Check(w.PlantCooldown("wallnut") < 10.1f && w.Paste(layout,4) && w.PlantCooldown("wallnut",4) == 0);
    auto previous = w.Save();
    previous["schemaVersion"] = 21;
    previous["state"]["cells"][3].erase("plantCooldowns");
    previous["state"]["removedSupport"]["replanter"] = {3.f};
    Check(w.Load(previous,error) && w.PlantCooldown("wallnut",2) == w.PlantCooldown("wallnut"));
    Check(w.Build(5,M::Replanter,0) && w.Cells()[5].clock == 3 && w.PlantCooldown("wallnut",5) == w.PlantCooldown("wallnut"));
    w.StartPlantCooldown("wallnut", 25, 2);
    Check(w.PlantCooldown("wallnut",2) == 25 && w.PlantCooldown("wallnut",3) < 11);
    const auto good = w.Save();
    auto bad = good;
    bad["state"]["cells"][3]["plantCooldowns"]["unknown"] = 2;
    Check(!w.Load(bad,error) && w.Save() == good);
    w.RecordBreach(); w.RecordBreach(); w.RecordBreach();
    Check(w.Retry() && w.PlantCooldown("wallnut",2) == 0 && w.PlantCooldown("wallnut") == 0);
}

/** 两方案各持有自己的路线和目标；逻辑门严格读取前一拍，图纸复制配置而不复制运行状态。 */
void TestFireControl() {
    World w;
    auto seed = w.Save();
    seed["state"]["completedWaves"] = 65;
    seed["state"]["energy"] = 120000;
    seed["state"]["gridLevel"] = 6;
    seed["state"]["storedKwh"] = 8;
    std::string error;
    Check(w.Load(seed,error));
    const int marshal = static_cast<int>(ZombieType::ZOMBIE_LEGION_MARSHAL);
    Check(w.Build(1,M::HeavyProbe,0) && w.Build(2,M::Switch,0) && w.Build(3,M::Xor,0)
        && w.Build(4,M::Railgun,0) && w.Build(5,M::ShockMortar,0));
    Check(w.SetEnemyTarget(1,0,marshal) && !w.SetEnemyTarget(1,1,marshal) && !w.SetEnemyTarget(4,0,999));
    Check(w.SetRoute(4,3,1) && w.SetEnemyTarget(4,0,AnyEnemy) && w.SetEnemyTarget(4,1,marshal));
    Check(w.SetSetting(5,16) && !w.SetSetting(5,MortarMaxTargets+1) && !w.SetEnemyTarget(5,0,marshal));
    Check(w.Connect(1,3,0) && w.Connect(2,3,1) && w.Connect(3,4,0) && w.Connect(1,4,1));
    Check(w.StartAssault() && w.Tick(.26f) && !w.Cells()[3].signal);
    Check(w.Tick(.26f) && w.Cells()[3].signal && w.ActivePlan(4) == 0);
    w.SampleProbe(1,true);
    Check(w.Tick(.26f) && w.Cells()[3].signal && w.ActivePlan(4) == 1 && w.ActiveRoute(4) == 3);
    Check(w.Tick(.26f) && !w.Cells()[3].signal && w.Configure(2));
    Check(w.Tick(.51f) && w.Cells()[3].signal && w.CommitSupport(4) && w.CommitSupport(5));
    Check(!w.CommitSupport(4) && w.SetEnemyTarget(4,0,EliteEnemies) && !w.CommitSupport(4));
    Check(w.Load(w.Save(),error) && w.Cells()[4].field.enemies[1] == marshal && w.Cells()[4].clock > 0);
    const auto layout = Layout::Read(w.CaptureLayout(1,5).Save());
    Check(w.Paste(layout,21) && w.Cells()[24].clock == 0 && w.Cells()[24].inputs[1] == 21
        && w.Cells()[24].field.enemies == w.Cells()[4].field.enemies && w.Cells()[25].setting == 16);
    const auto before = w.Save();
    auto bad = before;
    bad["state"]["cells"][4]["field"]["enemies"][0] = 999;
    Check(!w.Load(bad,error) && w.Save() == before);
    Check(w.Remove(4) && w.Build(6,M::Railgun,0) && w.Cells()[6].clock > 0);
}

/** 上限只统计当前在场台数。施工图整笔报价、停机、拆机换位和读档都不能刷新或绕过。 */
void TestArtilleryLimits() {
    for (const M type : {M::Railgun, M::ShockMortar}) {
        World w;
        auto seed = w.Save();
        seed["state"]["completedWaves"] = 65;
        seed["state"]["energy"] = 200000;
        seed["state"]["gridLevel"] = 6;
        seed["state"]["storedKwh"] = 8;
        std::string error;
        Check(w.Load(seed,error));
        const int limit = Describe(type).buildLimit;
        Check(limit == (type == M::Railgun ? 4 : 3));
        for (int i = 1; i < limit; ++i) Check(w.Build(i,type,0));
        const auto pair = w.CaptureLayout(1,2);
        const auto before = w.Save();
        Check(!w.LayoutQuote(pair).Ready() && !w.Paste(pair,21) && w.Save() == before);
        Check(w.Build(limit,type,0) && w.Configure(limit) && w.BuiltCount(type) == limit);
        Check(w.StartAssault() && w.CommitSupport(1) && w.CommitSupport(2));
        const auto full = w.Save();
        Check(!w.CanBuild(8,type,0) && !w.Build(8,type,0) && w.Save() == full);
        for (const char* part : {"state","checkpoint"}) {
            auto bad = full;
            bad[part]["cells"][8] = bad[part]["cells"][limit];
            Check(!w.Load(bad,error) && w.Save() == full);
        }
        Check(w.Remove(1) && w.Remove(2) && w.Load(w.Save(),error));
        Check(w.Paste(pair,21) && w.BuiltCount(type) == limit);
        for (int i : {21,22}) Check(w.Cells()[i].clock > 0 && !w.CommitSupport(i));
        Check(w.Load(w.Save(),error) && !w.Build(8,type,0));
    }
}

/** 同一拍装填旧缓存、接收退料时，先前的新弹仍须计入委托，后续回填只增加物理流量。 */
void TestReturnedStock() {
    auto world = std::make_unique<World>();
    auto& w = *world;
    auto seed = w.Save();
    seed["state"]["completedWaves"] = 12;
    seed["state"]["energy"] = 5000;
    seed["state"]["lanes"][0]["ammo"] = 3;
    seed["state"]["delivered"] = 3;
    std::string error;
    Check(w.Load(seed, error) && w.Build(1, M::Store, 0) && w.Build(2, M::Feeder, 0) && w.SetRoute(2, 1));
    auto previous = w.Save();
    previous["schemaVersion"] = 17;
    previous["state"]["supportCooldowns"] = {0,0,0,0,0};
    previous["state"]["cells"][2]["stock"] = 1;
    Check(w.Load(previous, error));
    const int offer = w.Tasks().Offers()[0].goal == CommissionGoal::Deliver ? 0 : 1;
    Check(w.Tasks().Offers()[offer].goal == CommissionGoal::Deliver && w.AcceptCommission(offer));
    Check(w.ReturnAmmo(0, Ammo::Pea, 1, true) == 3);
    const auto prep = w.Save();
    auto invalid = prep;
    invalid["state"]["cells"][1]["returnedStock"][0] = 4;
    Check(!w.Load(invalid, error) && w.Save() == prep);
    Check(w.Load(prep, error) && w.StartAssault());
    w.Tick(TransportPeriod + .01f);
    Check(w.Delivered() == 4 && w.Tasks().Active()[0].progress == 1 && w.Cells()[2].returnedStock[0] == 1);
    const auto midway = w.Save();
    Check(w.Load(midway, error) && w.Save() == midway);
    w.Tick(1);
    Check(w.Lanes()[1].ammo == 4 && w.Cells()[2].transferredItems[0] == 4);
    Check(w.Delivered() == 4 && w.Tasks().Active()[0].progress == 1 && w.Cells()[2].returnedStock[0] == 0);
    Check(w.Load(midway, error));
    w.RecordBreach(); w.RecordBreach(); w.RecordBreach();
    Check(w.Retry() && w.Cells()[1].returnedStock[0] == 3 && w.Cells()[2].returnedStock[0] == 0);
    Check(w.StartAssault() && w.Tick(2) && w.Delivered() == 4 && w.Tasks().Active()[0].progress == 1);

    // 混合仓对所有前线物料分别记账，包括维修包，残骸不能从前线退回。
    auto mixed = seed;
    auto& lane = mixed["state"]["lanes"][0];
    lane["ammo"] = lane["iceAmmo"] = 1;
    for (auto& amount : lane["extraAmmo"]) amount = 1;
    mixed["state"]["delivered"] = AmmoCount;
    Check(w.Load(mixed, error) && w.Build(1, M::Store, 0) && w.Build(2, M::Feeder, 0)
        && w.SetFilter(2, -1) && w.SetRoute(2, 1) && w.ReturnAmmo(0, Ammo::Scrap, 1, true) == 0);
    for (int a = 0; a < AmmoCount; ++a) {
        const auto item = static_cast<Ammo>(a);
        Check(w.ReturnAmmo(0, item, 1, true) == 1 && w.SetAmmoQuota(1, item, 1));
    }
    Check(w.Load(w.Save(), error) && w.StartAssault() && w.Tick((AmmoCount + 2) * TransportPeriod));
    Check(w.Delivered() == AmmoCount && w.Lanes()[0].TotalStock() == 0 && w.Lanes()[1].TotalStock() == AmmoCount);
    for (int a = 0; a < AmmoCount; ++a) Check(w.Lanes()[1].Inventory(static_cast<Ammo>(a)) == 1);

    // 退料经由运输带和冷凝机换了弹种，仍只配送一次。另一路未退过的新弹独立计入。
    Check(w.Load(seed, error) && w.Build(1, M::Store, 0) && w.Build(2, M::Belt, 0) && w.Build(3, M::Cooler, 0)
        && w.ConnectPower(StarterPowerBox, 3) && w.Build(4, M::Feeder, 0) && w.SetFilter(4, static_cast<int>(Ammo::Ice))
        && w.SetQuota(0, 0) && w.ReturnAmmo(0, Ammo::Pea, 1, true) == 3);
    Check(w.Build(21, M::Feeder, 0));
    auto cooling = w.Save();
    cooling["state"]["cells"][21]["stock"] = 1;
    Check(w.Load(cooling, error) && w.StartAssault() && w.Tick(1));
    Check(w.Delivered() == 4 && w.Lanes()[1].ammo == 1 && w.Cells()[3].returnedStock[0] > 0);
    Check(w.Load(w.Save(), error) && w.Tick(10) && w.Lanes()[0].iceAmmo == 3 && w.Delivered() == 4);

    // 清理旧货、拆除、齐射都会真正消耗库存，不能让标记留给后续新弹。
    Check(w.Load(midway, error) && w.SetFilter(2, 1) && w.ClearObsoleteCargo(2));
    Check(w.Cells()[2].returnedStock[0] == 0 && w.Remove(1) && w.Build(1, M::Store, 0) && w.Cells()[1].returnedStock[0] == 0);
    seed["state"]["lanes"][0]["extraAmmo"][1] = CannonVolleySize;
    Check(w.Load(seed, error) && w.Build(1, M::Store, 0) && w.Build(2, M::Cannon, 0));
    Check(w.ReturnAmmo(0, Ammo::Melon, 1, true) == CannonVolleySize && w.StartAssault() && w.Tick(CannonChargeSeconds + 1));
    Check(w.BeginCannonVolley(2, true) && w.Cells()[2].returnedStock[static_cast<int>(Ammo::Melon)] == 0 && w.Load(w.Save(), error));
}

/** 同路两台可错峰使用。换路、关停与读档不能清掉本机余时，图纸也不应复制余时。 */
void TestSupportCooldowns() {
    auto world = std::make_unique<World>();
    auto& w = *world;
    std::string error;
    auto seed = w.Save();
    seed["state"]["completedWaves"] = 25;
    seed["state"]["energy"] = 50000;
    Check(w.Load(seed,error) && w.Build(3,M::Battery,0) && w.ConnectPower(MainPowerSource,3) && w.BuyElectricity(1.5));
    seed = w.Save();
    for (const auto type : {M::Overdrive,M::FieldRepair,M::CryoStation,M::Replanter,M::Barrier}) {
        Check(w.Load(seed,error) && w.Build(1,type,0) && w.Build(2,type,0) && w.StartAssault());
        Check(!w.CommitSupport(-1) && !w.CommitSupport(3) && w.CommitSupport(1));
        const auto stored = w.StoredElectricity();
        Check(!w.CommitSupport(1) && w.StoredElectricity() == stored && w.Cells()[2].SupportRemaining() == 0);
        Check(w.Configure(1) && w.SetRoute(1,2) && w.SetFieldTarget(1,1,false));
        w.Tick(1);
        const float first = w.Cells()[1].SupportRemaining();
        Check(first > 0 && first < Support(type).cooldown && w.CommitSupport(2));
        Check(w.Cells()[1].SupportRemaining() == first && w.Cells()[2].SupportRemaining() == Support(type).cooldown);
        const auto active = w.Save();
        Check(w.Load(active,error) && w.Save() == active);
        Check(w.Paste(w.CaptureLayout(1,1),4) && w.Cells()[4].SupportRemaining() == 0);
        w.Tick(first + .1f);
        Check(w.Cells()[1].SupportRemaining() == 0 && w.Cells()[2].SupportRemaining() > 0);
        const auto left = w.Cells()[2].SupportRemaining();
        Check(w.Remove(2) && w.Build(2,type,0) && w.Cells()[2].SupportRemaining() == left && !w.CommitSupport(2));
        Check(w.Remove(2) && w.Tick(1.1f) && w.Build(5,type,0) && w.Cells()[5].SupportRemaining() == 0);
    }

    // 先拆刚启动的那台。换格、存读档、图纸粘贴都先取最短余时，额外购置的第三台仍就绪。
    Check(w.Load(seed,error) && w.Build(1,M::FieldRepair,0) && w.Build(2,M::FieldRepair,0) && w.StartAssault());
    const auto plan = w.CaptureLayout(1,1);
    Check(w.CommitSupport(2) && w.Tick(3) && w.CommitSupport(1));
    const float shorter = w.Cells()[2].clock;
    Check(w.ApplyBatch(1,2,Batch::Remove));
    const auto removed = w.Save();
    Check(w.Load(removed,error) && w.Save() == removed);
    Check(w.RebuildCooldown(M::FieldRepair) == shorter && w.RebuildCooldown(M::Barrier) == 0);
    Check(w.Build(1,M::Barrier,0) && w.Cells()[1].clock == 0);
    Check(w.Paste(plan,5) && w.Cells()[5].clock == shorter && !w.CommitSupport(5));
    Check(w.Build(6,M::FieldRepair,0) && w.Cells()[6].clock == Support(M::FieldRepair).cooldown);
    Check(w.Build(7,M::FieldRepair,0) && w.CommitSupport(7));
    auto bad = removed;
    bad["state"]["removedSupport"]["field_repair"] = {16};
    Check(!w.Load(bad,error));
    bad = removed;
    bad["checkpoint"]["removedSupport"]["battery"] = {1};
    Check(!w.Load(bad,error));
    Check(w.Load(removed,error));
    w.RecordBreach(); w.RecordBreach(); w.RecordBreach();
    Check(w.Retry() && w.Save()["state"]["removedSupport"].empty());

    auto previous = removed;
    previous["schemaVersion"] = 19;
    for (const auto* key : {"state","checkpoint"}) previous[key].erase("removedSupport");
    Check(w.Load(previous,error) && w.Save()["state"]["removedSupport"].empty());

    // 旧档里没有启动者身份，基地和波前检查点应分别继承当时的同类余时。
    Check(w.Load(seed,error) && w.Build(1,M::FieldRepair,0) && w.Build(2,M::FieldRepair,0)
        && w.Build(4,M::Replanter,0) && w.StartAssault());
    auto legacy = w.Save();
    legacy["schemaVersion"] = 18;
    legacy["state"]["supportCooldowns"] = {0,4,0,2,0};
    legacy["checkpoint"]["supportCooldowns"] = {0,7,0,0,0};
    Check(w.Load(legacy,error) && !w.Save()["state"].contains("supportCooldowns"));
    Check(w.Cells()[1].SupportRemaining() == 4 && w.Cells()[2].SupportRemaining() == 4 && w.Cells()[4].SupportRemaining() == 2);
    w.Tick(4.1f);
    Check(w.CommitSupport(1) && w.Cells()[2].SupportRemaining() == 0);
    w.RecordBreach(); w.RecordBreach(); w.RecordBreach();
    Check(w.Retry() && !w.Tick(1) && w.Cells()[1].SupportRemaining() == 7 && w.Cells()[2].SupportRemaining() == 7);
    const auto restored = w.Save();
    Check(w.Remove(1) && !w.Tick(2) && w.StartAssault() && w.Tick(2) && w.Load(w.Save(),error));
    Check(w.Build(5,M::FieldRepair,0) && w.Cells()[5].clock > 4.9f && w.Cells()[5].clock < 5.1f);
    w.RecordBreach(); w.RecordBreach(); w.RecordBreach();
    Check(w.Retry() && w.Build(6,M::FieldRepair,0) && w.Cells()[6].clock == 7);
    Check(w.Load(restored,error));
    legacy["checkpoint"]["supportCooldowns"][0] = Support(M::Overdrive).cooldown+1;
    Check(!w.Load(legacy,error) && w.Save() == restored);
}
}

void TestWorkshopAutomation() {
    TestEastWing();
    TestReplanterCards();
    TestFireControl();
    TestArtilleryLimits();
    TestReturnedStock();
    TestSupportCooldowns();
    auto ptr = std::make_unique<World>(); auto& w = *ptr;
    auto seed = w.Save(); std::string error;
    seed["state"]["completedWaves"] = 25;
    seed["state"]["energy"] = 125000;
    Check(w.Load(seed,error));
    auto q = w.BatchQuote(0,20,Batch::Maximize);
    Check(q.count == 2 && q.cost == 300 && w.ApplyBatch(20,0,Batch::Maximize));
    Check(w.Cells()[0].level == 3 && w.Cells()[20].level == 3);
    Check(!w.ApplyBatch(0,20,Batch::Upgrade));
    Check(w.ApplyBatch(0,20,Batch::Stop) && !w.Enabled(0));
    Check(w.ApplyBatch(0,20,Batch::Start) && w.Enabled(0));
    Check(w.Build(1,M::Grower,1) && w.Build(2,M::Switch,0) && w.Build(3,M::PowerBox,0));
    Check(w.ConnectPower(MainPowerSource,3) && w.Connect(2,3,0));
    Check(w.ApplyBatch(1,3,Batch::Connect,3) && w.Cells()[1].powerSource == 3);
    Check(w.ApplyBatch(1,3,Batch::Upgrade) && w.Cells()[1].level == 2);
    const auto plan = w.CaptureLayout(1,3);
    const auto serialized = plan.Save();
    auto library = ReadLayoutLibrary({{"workshopLayouts",{serialized,42}}});
    Check(library.at(0) == serialized && library.at(1).is_null());
    const auto restored = Layout::Read(library[0]);
    Check(w.PasteQuote(restored,21).cost == 180 && w.Paste(restored,21));
    Check(w.Cells()[21].level == 2 && w.Cells()[21].direction == 1 && w.Cells()[21].powerSource == 23
        && w.Cells()[23].inputs[0] == 22 && w.Cells()[23].powerSource == MainPowerSource);
    const auto before = w.Save();
    Check(!w.Paste(plan,21) && !w.Paste(plan,9) && before == w.Save());
    auto bad = serialized; bad["parts"][0]["power"] = 39;
    Check(Layout::Read(bad).parts.empty());
    auto wrongLine = serialized;
    wrongLine["parts"][2]["inputs"][0] = 0; // 育豆机不是电平信号源
    Check(Layout::Read(wrongLine).parts.empty());
    wrongLine = serialized;
    wrongLine["parts"][0]["power"] = 1; // 开关不能替代配电箱
    Check(Layout::Read(wrongLine).parts.empty());
    auto poor = before; poor["state"]["energy"] = 10;
    Check(w.Load(poor,error));
    Check(!w.Paste(plan,61) && !w.ApplyBatch(1,23,Batch::Maximize) && w.Save() == poor);
    w.Reset();
    Check(!w.Paste(plan,61));
    Check(w.Load(before,error));
    Check(w.Build(41,M::Reactor,0) && w.Build(43,M::WellPump,0) && w.ConnectPipe(41,0,43));
    const auto nuclear = w.CaptureLayout(42,43);
    Check(nuclear.parts.size() == 2 && nuclear.width == 3 && w.Paste(nuclear,61));
    Check(w.ReactorAt(61).pumps[0] == 63 && w.BatchQuote(61,62,Batch::Remove).count == 1);
    Check(w.ApplyBatch(62,63,Batch::Remove) && w.Cells()[61].type == M::Empty);
    Check(w.Build(61,M::Store,0));
    auto cargo = w.Save();
    cargo["state"]["lanes"][2]["extraAmmo"][1] = 19;
    cargo["state"]["cells"][61]["stock"] = 50;
    Check(w.Load(cargo,error) && w.ReturnAmmo(2,Ammo::Melon,61,false) == 10);
    Check(w.ReturnAmmo(2,Ammo::Melon,61,true) == 10 && w.Lanes()[2].Inventory(Ammo::Melon) == 9);
    Check(w.ReturnAmmo(2,Ammo::Melon,61,true) == 0 && w.Paste(w.CaptureLayout(61,61),62));
    Check(w.Cells()[62].TotalStock() == 0 && w.Cells()[62].returnedStock == std::array<int, AmmoCount>{});
    Check(w.Build(64,M::Proximity,0) && w.Build(65,M::Overdrive,0) && w.Connect(64,65,0));
    Check(!w.Connect(65,64,0) && !w.Connect(2,64,0));
    Check(w.SetRoute(65,1) && !w.CommitSupport(65) && w.StartAssault());
    w.SampleProbe(64,true); w.Tick(.26f);
    Check(w.PoweredSignal(65) && w.CommitSupport(65));
    const auto stored = w.StoredElectricity();
    Check(w.SetRoute(65,2) && !w.CommitSupport(65) && w.StoredElectricity() == stored);
    Check(w.OverdriveRemaining(1) == Support(M::Overdrive).duration && w.OverdriveRemaining(2) == 0);
    const auto active = w.Save();
    Check(w.Load(active,error) && w.Save() == active);
    auto invalid = active; invalid["state"]["cells"][64]["field"]["column"] = FrontColumns;
    Check(!w.Load(invalid,error) && w.Save() == active);
    auto legacy = seed; legacy["schemaVersion"] = 16;
    for (const auto* key : {"overdrive","quiet","barrier"}) legacy["state"].erase(key);
    Check(w.Load(legacy,error) && w.Save() == seed);
    // 跨基地的图纸不授予机器或植物蓝图，也不继承免费次数、生产进度或外部布线。
    auto oldBase = seed;
    oldBase["state"]["commissions"]["blueprints"][static_cast<int>(Blueprint::PressureGrower)] = true;
    oldBase["state"]["commissions"]["blueprints"][static_cast<int>(Blueprint::Pumpkin)] = true;
    Check(w.Load(oldBase,error));
    Check(w.Build(1,M::PressureGrower,2) && w.Build(2,M::PressureGrower,0) && w.Build(3,M::Replanter,0));
    Check(w.SetFieldTarget(3,8,true,static_cast<int>(PlantType::PLANT_PUMPKINSHELL)));
    Check(w.ConnectPower(40,1) && w.Build(4,M::Switch,0) && w.Connect(4,3,0));
    auto archive = w.Save();
    archive["state"]["cells"][1]["clock"] = .2;
    archive["state"]["cells"][1]["stock"] = 2;
    Check(w.Load(archive,error));
    const auto machines = Layout::Read(w.CaptureLayout(1,2).Save());
    const auto replant = Layout::Read(w.CaptureLayout(3,3).Save());
    Check(!machines.parts.empty() && !replant.parts.empty());
    Check(w.Load(seed,error));
    Check(!w.Paste(machines,1) && !w.Paste(replant,3) && w.Save() == seed);
    auto fresh = oldBase;
    fresh["state"]["commissions"]["freeUses"][static_cast<int>(Blueprint::PressureGrower)] = 1;
    Check(w.Load(fresh,error));
    const int price = Describe(M::PressureGrower).cost;
    Check(w.PasteQuote(machines,1).cost == price && w.Paste(machines,1));
    Check(w.Cells()[1].paidCost == 0 && w.Cells()[2].paidCost == price && w.Cells()[1].powerSource == -1);
    Check(w.Cells()[1].TotalStock() == 0 && w.Cells()[1].clock == 0 && w.PasteQuote(machines,5).cost == 2*price);
    Check(w.Paste(replant,3) && w.Cells()[3].field.shell && w.Cells()[3].field.column == 8 && w.Cells()[3].inputs[0] == -1);
    Check(w.Tasks().FreeUses(Blueprint::PressureGrower) == 0);
    auto invalidRequest = w.Save();
    invalidRequest["state"]["cells"][3]["field"]["pending"] = true;
    invalidRequest["state"]["cells"][3]["field"]["disarmed"] = true;
    Check(!w.Load(invalidRequest,error));
    auto wrongTime = w.Save();
    wrongTime["state"]["cells"][3]["clock"] = Support(M::Replanter).cooldown+1;
    Check(!w.Load(wrongTime,error));
    // 图纸可独立丢弃无效槽位，但不改变其他槽位编号，也不读取额外的运行状态。
    auto badPlan = replant.Save();
    badPlan["parts"][0]["species"] = -2;
    auto slots = ReadLayoutLibrary({{"workshopLayouts",{badPlan,nullptr,machines.Save()}}});
    Check(slots[0].is_null() && slots[1].is_null() && slots[2]==machines.Save());
    Check(w.Build(6,M::HealthProbe,0) && w.Build(7,M::FireWatch,0) && w.Build(8,M::ChargeProbe,0));
    Check(!w.SetSetting(6,101) && !w.SetSetting(7,31) && !w.SetSetting(8,0));
    Check(w.SetSetting(6,100) && w.SetSetting(7,30) && w.SetSetting(8,1));
    Check(!w.Tick(.1f) && w.StartAssault());
    Check(!w.Tick(.01f) && w.Tick(TransportPeriod));
    const auto checkPoint = w.Save();
    Check(w.Load(checkPoint,error) && w.Save() == checkPoint);
    for (int i = static_cast<int>(M::Proximity); i < static_cast<int>(M::Count); ++i) {
        const auto type = static_cast<M>(i);
        Check(TopicMachine(MachineTopic(type)) == type && GuideKey(MachineTopic(type)) == std::string("machine:") + Describe(type).key);
    }
}
