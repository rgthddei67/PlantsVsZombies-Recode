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
}

void TestWorkshopAutomation() {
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
    Check(w.Cells()[62].TotalStock() == 0);
    Check(w.Build(64,M::Proximity,0) && w.Build(65,M::Overdrive,0) && w.Connect(64,65,0));
    Check(!w.Connect(65,64,0) && !w.Connect(2,64,0));
    Check(!w.CommitSupport(M::Overdrive,0) && w.StartAssault());
    w.SampleProbe(64,true); w.Tick(.26f);
    Check(w.PoweredSignal(65) && w.CommitSupport(M::Overdrive,1));
    const auto stored = w.StoredElectricity();
    Check(!w.CommitSupport(M::Overdrive,2) && w.StoredElectricity() == stored);
    Check(w.OverdriveRemaining(1) == Support(M::Overdrive).duration && w.OverdriveRemaining(2) == 0);
    const auto active = w.Save();
    Check(w.Load(active,error) && w.Save() == active);
    auto invalid = active; invalid["state"]["cells"][64]["field"]["column"] = FrontColumns;
    Check(!w.Load(invalid,error) && w.Save() == active);
    auto legacy = seed; legacy["schemaVersion"] = 16;
    for (const auto* key : {"overdrive","quiet","barrier","supportCooldowns"}) legacy["state"].erase(key);
    Check(w.Load(legacy,error) && w.Save() == seed);
    // 跨基地的图纸不授予机器或植物蓝图，也不继承免费次数、生产进度或外部布线。
    auto oldBase = seed;
    oldBase["state"]["commissions"]["blueprints"][static_cast<int>(Blueprint::PressureGrower)] = true;
    oldBase["state"]["commissions"]["blueprints"][static_cast<int>(Blueprint::Pumpkin)] = true;
    Check(w.Load(oldBase,error));
    Check(w.Build(1,M::PressureGrower,2) && w.Build(2,M::PressureGrower,0) && w.Build(3,M::Replanter,0));
    Check(w.SetFieldTarget(3,1,true,static_cast<int>(PlantType::PLANT_PUMPKINSHELL)));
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
    Check(w.Paste(replant,3) && w.Cells()[3].field.shell && w.Cells()[3].field.column == 1 && w.Cells()[3].inputs[0] == -1);
    Check(w.Tasks().FreeUses(Blueprint::PressureGrower) == 0);
    auto invalidRequest = w.Save();
    invalidRequest["state"]["cells"][3]["field"]["pending"] = true;
    invalidRequest["state"]["cells"][3]["field"]["disarmed"] = true;
    Check(!w.Load(invalidRequest,error));
    auto wrongTime = w.Save();
    wrongTime["state"]["supportCooldowns"][0] = Support(M::Overdrive).cooldown+1;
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
