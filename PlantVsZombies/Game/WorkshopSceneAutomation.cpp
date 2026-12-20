#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "Board/Board.h"
#include "Plant/Plant.h"
#include "../GameApp.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
using namespace Workshop;
using M = Machine;
using P = PlantType;
const glm::vec4 kInk{58,52,35,255}, kGreen{47,101,62,255}, kRust{154,57,32,255}; // 配置正文、可运行与警告色
const glm::vec4 kWired{40,88,124,255}, kPaper{252,244,213,255}; // 电控角标与说明纸面
void Caption(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kInk) {
    GameAPP::GetInstance().DrawText(text,Vector(x,y),color,ResourceKeys::Fonts::FONT_FZCQ,size);
}
}

/** 一次展开可监测的兵种，常用分组和七名工坊精英放在最前面，避免逐个循环查找。 */
void WorkshopScene::OpenEnemyPicker(int plan) {
    if (mConfigMachine < 0 || mUIManager.GetTopActiveMessageBox() != mMachineConfig) return;
    const auto& c = World().Cells()[mConfigMachine];
    const int selected = c.field.enemies[plan];
    auto builder = GameMessageBox::Builder(Vector(550,300)).Panel(954,542);
    builder.Button("返回",Vector(904,46),Vector(94,32),15,[] {});
    constexpr int columns = 5; // 选兵面板每行按钮数
    const float step = 420.f / std::ceil(EnemyChoices.size() / static_cast<float>(columns));
    for (int i = 0; i < std::ssize(EnemyChoices); ++i) {
        const auto [id,name] = EnemyChoices[i];
        const Vector at(103 + (i%columns)*180.f,106 + (i/columns)*step + (i >= 10 ? 13.f : 0.f));
        builder.Button(name,at,Vector(170,step-6),16,[this,plan,id] {
            SubmitAction(plan ? "enemy1" : "enemy0",mConfigMachine,"",id);
        });
    }
    mEnemyPicker = builder.Show();
    for (int i = 0; i < std::ssize(EnemyChoices); ++i) {
        auto button = mEnemyPicker->GetButton(i+1);
        button->SetTextColor(EnemyChoices[i].id == selected ? glm::vec4(148,255,151,255)
            : i < 10 ? glm::vec4(255,221,126,255) : kPaper);
        button->SetHoverTextColor(glm::vec4(247,255,164,255));
    }
    mEnemyPicker->SetCustomDraw([this,plan,selected,step](Graphics* g) {
        g->FillRect(73,29,954,542,glm::vec4(234,224,182,255));
        g->DrawRect(73,29,954,542,kGreen);
        const auto& device = World().Cells()[mConfigMachine];
        const auto title = device.type == M::HeavyProbe ? "重型敌情器" : std::format("磁轨重炮 · 方案 {}",plan+1);
        Caption(std::format("{}   /   第 {} 路   /   当前目标  {}",title,(plan ? device.route2 : device.route)+1,EnemyName(selected)),105,51,21,kGreen);
        Caption("选择分组或指定兵种。所有重型包括工坊精英、巨人、冰车和投篮车。",105,82,14);
        g->FillRect(106,106+2*step+3,882,1,glm::vec4(158,143,89,255));
        for (int i = 0; i <= std::ssize(EnemyChoices); ++i) mEnemyPicker->GetButton(i)->Draw(g);
    });
}

/** 并排展示两套方案和当前真实覆盖数，避免把 A 许可误读为一定开火。 */
void WorkshopScene::DrawArtilleryConfig(Graphics* g) {
    const auto& c = World().Cells()[mConfigMachine];
    const auto& spec = Support(c.type);
    const bool mortar = c.type == M::ShockMortar;
    const auto active = World().ActivePlan(mConfigMachine);
    for (int p = 0; p < 2; ++p) {
        const float x = 127 + p*432.f;
        const bool current = p == active;
        g->FillRect(x,166,410,99,current ? glm::vec4(217,235,185,255) : kPaper);
        g->DrawRect(x,166,410,99,current ? kGreen : glm::vec4(177,155,94,255));
        const auto rule = c.inputs[1] < 0 ? "手动" : p ? "B 为真" : "B 为假";
        Caption(std::format("方案 {}  ·  {}{}",p+1,rule,current ? "  ·  生效" : ""),x+16,181,17,current ? kGreen : kInk);
        if (mortar) {
            const int r = p ? c.route2 : c.route;
            Caption(std::format("覆盖第 {} 至 {} 路",std::max(1,r),std::min(Rows,r+2)),x+196,225,16,kWired);
        }
    }
    if (mortar) Caption(std::format("自动开火至少覆盖  {}  只",c.setting),144,278,18,kGreen);
    else Caption("只打当前方案指定的目标。多个同类目标中，先打最靠近房屋的一个。",144,278,16);
    Caption(std::format("基础伤害 {}{}    耗电 {:.2f} kWh    单台冷却 {:.0f} 秒    储电 {:.2f} kWh",
        mortar ? MortarDamage : RailgunDamage,mortar ? " / 只" : "",spec.kwh,spec.cooldown,World().StoredElectricity()),144,319,17);
    // 储电按次扣除。以单台一冷却一发折算，方便玩家同总站的产线余量比较。
    Caption(std::format("连续开火平均约 {:.0f} kW / 台",spec.kwh * 3600 / spec.cooldown),699,321,15,kWired);
    const auto hits = mBoard->WorkshopArtilleryCoverage(mConfigMachine);
    const auto notice = World().State() == Phase::Planning ? std::string("等待开波")
        : c.clock > 0 ? std::format("冷却还剩 {:.1f} 秒",c.clock)
        : !World().CanDischarge(spec.kwh) ? "储电不足" : hits == 0 ? "当前无目标"
        : mortar && hits < c.setting ? "低于自动门槛" : "可以开火";
    Caption(std::format("当前可命中 {} 只    ·    {}",hits,notice),144,358,19,hits > 0 ? kGreen : kRust);
    Caption(std::format("全厂在场 {} / {} 台",World().BuiltCount(c.type),Describe(c.type).buildLimit),699,360,15,kWired);
    Caption(c.inputs[0] < 0 ? "未接 A 口 · 仅手动" : !c.manual ? "自动开火已关闭"
        : World().PoweredSignal(mConfigMachine) ? "A 为真 · 允许自动开火" : "A 为假 · 暂停自动开火",410,411,16,kGreen);
    Caption("A 口管自动开火。B 口管选哪套方案，假选 1，真选 2。未接 B 时手动选择。",143,458,15);
    Caption(mortar ? std::format("手动可忽略门槛。左右各一格半，每发最多命中离爆心最近的 {} 只。",MortarMaxTargets) :
        "建议用两个指定兵种的探头接或门控制 A，高优先级的探头再直连 B。",143,486,15,kWired);
}

/** 更换单格、层或整路品种。切回单格时保留上次选中的列。 */
void WorkshopScene::ChangeFieldTarget(int kind, int direction) {
    const auto& c = World().Cells()[mConfigMachine];
    auto t = c.field;
    if (kind == 0) t.column = (t.column + direction + FrontColumns) % FrontColumns;
    else if (kind == 1) t.shell = !t.shell;
    else {
        std::vector<int> species{-1};
        for (const auto& def : Plants) if (PlantUnlocked(World(),def)) species.push_back(static_cast<int>(def.type));
        const auto it = std::find(species.begin(),species.end(),t.species);
        t.species = it == species.end() || it+1 == species.end() ? -1 : *(it+1);
        t.shell = t.species == static_cast<int>(P::PLANT_PUMPKINSHELL);
    }
    if (World().SetFieldTarget(mConfigMachine,t.column,t.shell,t.species)) { SaveBase(); mConfigNotice.clear(); }
}

void WorkshopScene::BeginFieldBinding() {
    const int machine = mConfigMachine;
    CloseMachineConfig(); CancelTool(); SetFrontView(true);
    mBindingMachine = machine; mFrontTool = FrontTool::Bind;
}

/** 目标、阈值与触发成本在同一张卡上展示。无需重开对话框即可看到实时信号。 */
void WorkshopScene::DrawFieldConfig(Graphics* g) {
    const auto& c = World().Cells()[mConfigMachine];
    const auto type = c.type;
    if (IsArtillery(type)) { DrawArtilleryConfig(g); return; }
    const auto& t = c.field;
    const std::string key = std::string("guide.")+Describe(type).key;
    const auto* plant = FindPlant(static_cast<P>(t.species));
    const auto position = std::format("第 {} 路  ·  第 {} 列  ·  {}",c.route+1,t.column+1,t.shell ? "外层南瓜" : "内层植物");
    const auto charge = std::format("电池  {:.2f} / {:.2f} kWh",World().StoredElectricity(),World().StorageCapacity());
    g->FillRect(127,166,845,197,kPaper);
    if (IsProbe(type)) {
        Caption(std::string("信号输出  ") + SignalName(c.signal),140,131,17,c.signal ? kGreen : kInk);
        if (type == M::ChargeProbe) {
            Caption(charge,148,194,23,kGreen);
            Caption("检测全厂电池总量，电量回升到门槛就停止报警。",148,250,17);
        } else if (type == M::HealthProbe) {
            Caption(plant ? std::string("只要本路有一株")+plant->name+"低于门槛就报警。" : "此格空缺不报警，缺株请用防线检测器。",437,252,15);
        } else {
            Caption(type == M::Vacancy ? position : type == M::Proximity ? "警戒列从房屋向右数。敌人进入警戒列就报警。"
                : type == M::FireWatch ? std::format("有敌时，连续停火 {:.1f} 秒。弹药不够打一轮也会报警。",World().QuietSeconds(c.route))
                : std::format("本路出现「{}」即报警。可接 A 许可开火，或接 B 切换火控方案。",EnemyName(t.enemies[0])),148,252,17);
        }
        if (type == M::HealthProbe || type == M::ChargeProbe)
            Caption(std::format("{}低于  {}%  报警",type == M::HealthProbe ? "生命" : "储电",c.setting),148,303,21,kGreen);
        else if (type == M::FireWatch) Caption(std::format("停火达到  {} 秒  报警",c.setting),148,303,21,kGreen);
        else Caption(std::format("第 {} 路当前有 {} 名敌人",c.route+1,World().EnemyCounts()[c.route]),148,306,19,kGreen);
        Caption("接线示例",141,381,20,kGreen);
        const auto& step = Workshop::Text(key+".step3");
        Caption(step.starts_with("3. ") ? step.substr(3) : step,141,418,16);
        Caption(Workshop::Text(key+".example"),141,458,16);
    } else {
        const bool support = IsSupport(type);
        const auto cost = support ? Support(type).kwh : ControlKwh;
        const auto cooldown = support ? Support(type).cooldown : ControlCooldown;
        float remaining = c.SupportRemaining();
        if (type == M::Replanter || type == M::Controller) {
            const bool bound = type == M::Controller ? t.bound : plant != nullptr;
            Caption(bound ? position : "尚未指定目标",146,193,20,bound ? kGreen : kRust);
            if (type == M::Controller && bound) {
                auto* target = t.shell ? mBoard->GetPumpkinAt(c.route,t.column) : mBoard->GetNormalPlantAt(c.route,t.column);
                if (target && target->GetRetrofit() == Retrofit::Wired) {
                    remaining = target->ControlCooldownLeft();
                    Caption(std::string("电控  ·  ")+FindPlant(target->mPlantType)->name,499,196,16,kGreen);
                } else Caption("请重新指定电控植物",499,196,16,kRust);
            }
            if (plant) Caption(std::string(plant->name)+(t.disarmed ? "  ·  已铲除，停用" : t.pending ? "  ·  逐级恢复中" : "  ·  已记住"),
                495,196,15,t.disarmed ? kRust : kGreen);
        }
        Caption(std::format("单次耗电  {:.2f} kWh",cost),147,249,19,kGreen);
        Caption(std::format("{}冷却  {:.0f} 秒",support ? "每台独立" : "每株独立",cooldown),424,249,19);
        Caption(charge,712,251,16,World().StoredElectricity() >= cost ? kInk : kRust);
        Caption(remaining > 0 ? std::format("冷却还剩 {:.1f} 秒",remaining) : World().State() == Phase::Planning ? "等待袭击" : "冷却就绪",147,305,21,kGreen);
        const auto& tip = Workshop::Text(key+".tip");
        const auto font = ResourceKeys::Fonts::FONT_FZCQ;
        const float size = g->MeasureTextWidth(tip,font,15);
        g->DrawText(tip,font,15,kInk,363,309,std::min(1.f,585.f/std::max(1.f,size)));
        std::string cards;
        if (type == M::Replanter) for (const auto& def : Plants) {
            const float left = World().PlantCooldown(def.key,mConfigMachine);
            if (left > 0) cards += std::format("   {} {:.1f}秒",def.name,left);
        }
        Caption(cards.empty() ? "A 口为真时持续请求启动。未接线也能手动启动。" : "本机种植冷却"+cards,143,370,16);
        Caption(c.inputs[0] < 0 ? "未接 A 口 · 仅手动" : !c.manual ? "自动启动已关闭"
            : World().PoweredSignal(mConfigMachine) ? "A 为真 · 请求启动" : "A 为假 · 等待触发",390,410,16,kGreen);
        Caption(Workshop::Text(key+".example"),143,463,16);
    }
}

/** 表盘主体沿用工厂素材。传感器看上方指示灯，执行设备看下方铭牌与待机状态。 */
void WorkshopScene::DrawDevice(Graphics* g, const Workshop::Cell& c, float x, float y, bool details) {
    constexpr std::array names{"越线","血量","重型","空位","停火","电量","超频","抢修","冷冻","补种","护盾","电控","磁轨","榴炮"};
    static_assert(names.size() == static_cast<int>(M::ShockMortar)-static_cast<int>(M::Proximity)+1);
    const auto type = c.type;
    const int i = static_cast<int>(type)-static_cast<int>(M::Proximity);
    const bool probe = IsProbe(type);
    const auto rim = probe ? glm::vec4(104,193,176,255) : glm::vec4(237,182,87,255);
    g->FillRect(x+8,y+6,35,28,glm::vec4(31,47,40,255));
    g->DrawRect(x+8,y+6,35,28,rim);
    if (IsArtillery(type)) {
        const bool rail = type == M::Railgun;
        const auto steel = glm::vec4(61,79,87,255), edge = glm::vec4(187,205,192,255);
        const auto lamp = rail ? glm::vec4(80,236,245,255) : glm::vec4(255,169,66,255);
        const auto dark = glm::vec4(22,32,40,255);
        g->PushTransform();
        g->Translate(x+18,y+24);
        g->Rotate(rail ? -26.f : -47.f);
        if (rail) {
            for (const float dy : {-6.f,1.f}) {
                g->FillRect(0,dy,24,5,dark);
                g->FillRect(1,dy+1,22,3,steel);
                g->FillRect(1,dy+1,22,1,edge);
                for (int n=0; n<3; ++n) g->FillRect(7+n*5.f,dy+2,3,2,lamp);
            }
            g->FillRect(4,-1,21,2,details && c.clock > 0 ? steel : lamp);
        } else {
            g->FillRect(0,-7,18,14,dark);
            g->FillRect(0,-5,15,10,steel);
            g->FillRect(3,-5,10,3,edge);
            g->FillRect(13,-8,6,16,dark);
            g->FillRect(14,-7,3,14,lamp);
            g->FillRect(5,-6,3,12,lamp);
        }
        g->PopTransform();
        g->FillRect(x+10,y+26,29,5,dark);
        for (int n=0; n<3; ++n) {
            g->FillCircle(x+16+n*9.f,y+27,4.5f,steel);
            g->FillCircle(x+16+n*9.f,y+27,2.f,edge);
        }
        g->FillCircle(x+18,y+22,7,dark);
        g->FillCircle(x+18,y+22,5,lamp);
        g->FillCircle(x+18,y+22,2.5f,steel);
        g->FillCircle(x+16,y+20,1.5f,kPaper);
    }
    else if (type == M::FieldRepair || type == M::HealthProbe) DrawItemIcon(g,Ammo::RepairKit,x+15,y+10,23);
    else if (type == M::CryoStation) DrawItemIcon(g,Ammo::IceMelon,x+14,y+8,24);
    else if (type == M::ChargeProbe || type == M::Controller) DrawMachineImage(g,M::Battery,x+14,y+8,.45f);
    else {
        const auto picture = type == M::Proximity ? P::PLANT_TALLNUT : type == M::HeavyProbe ? P::PLANT_ICESTORAGENUT
            : type == M::Vacancy ? P::PLANT_WALLNUT : type == M::FireWatch ? P::PLANT_TORCHWOOD
            : type == M::Barrier ? P::PLANT_PUMPKINSHELL : type == M::Overdrive ? P::PLANT_GATLINGPEA : P::PLANT_PEASHOOTER;
        DrawPlantPicture(g,picture,x+13,y+8,25,24);
    }
    g->FillCircle(x+42,y+9,4,glm::vec4(29,43,35,255));
    g->FillCircle(x+42,y+9,2.6f,!details || (probe ? c.signal : c.manual) ? glm::vec4(180,254,119,255) : glm::vec4(128,130,107,255));
    g->FillRect(x+8,y+34,35,13,probe ? kGreen : kRust);
    Caption(names[i],x+14,y+33,12,kPaper);
    if (details && c.SupportRemaining() > 0) {
        g->FillRect(x+9,y+30,33,3,glm::vec4(29,43,35,255));
        g->FillRect(x+9,y+30,33*c.SupportRemaining()/Support(type).cooldown,3,rim);
    }
}

/** 角标避开植株主体；同格的常规植物与外壳分别占据左右角。 */
void WorkshopScene::DrawFieldIndicators(Graphics* g) {
    for (int row=0; row<Rows; ++row) {
        const auto center = mBoard->GetCellCenterPosition(row,0);
        const float boost = World().OverdriveRemaining(row), shield = World().BarrierRemaining(row);
        if (boost > 0 || shield > 0) {
            const float x = center.x+FrontColumns*80.f-41, y = center.y-45;
            if (boost > 0) {
                g->FillRect(x,y,85,21,kRust);
                Caption(std::format("超频 {:.1f}s",boost),x+6,y+2,14,kPaper);
            }
            if (shield > 0) {
                g->FillRect(x,y+23,85,21,kWired);
                Caption(std::format("防护 {:.1f}s",shield),x+6,y+25,14,kPaper);
            }
        }
    }
    if (World().CompletedWaves() < RetrofitWave) return;
    for (const auto id : mBoard->mEntityRegistry.GetAllPlantIDs()) {
        const auto* p = mBoard->mEntityRegistry.GetPlant(id);
        if (!p || !p->IsActive() || p->mPlantHealth <= 0 || p->GetRetrofit() == Retrofit::None) continue;
        const auto center = mBoard->GetCellCenterPosition(p->mRow,p->mColumn);
        const float x = center.x+(p->mPlantType == P::PLANT_PUMPKINSHELL ? 28 : -28), y = center.y+(p->mPlantType == P::PLANT_ICESTORAGENUT ? 11 : 35);
        const bool wired = p->GetRetrofit() == Retrofit::Wired;
        const auto tint = p->ControlRemaining() > 0 ? kRust : wired ? kWired : kGreen;
        g->FillCircle(x,y,10,kPaper); g->FillCircle(x,y,9,tint);
        Caption(wired ? "电" : "改",x-6,y-8,12,kPaper);
        if (wired && p->ControlCooldownLeft() > 0) {
            g->FillRect(x-9,y+9,18,3,kInk);
            g->FillRect(x-9,y+9,18*(1-p->ControlCooldownLeft()/ControlCooldown),3,kPaper);
        }
    }
}
