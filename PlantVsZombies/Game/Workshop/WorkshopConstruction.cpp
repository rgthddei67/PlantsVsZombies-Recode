#include "WorkshopRoster.h"
#include <algorithm>
#include <format>
#include <memory>
#include <stdexcept>

namespace Workshop {
bool CanSwitchMachine(Machine type) {
    using M = Machine;
    return type != M::Empty && (!IsLogic(type) || type == M::Switch)
        && (!IsPowerFacility(type) || type == M::Reactor);
}
namespace {
using M = Machine;
int LastLevel(const Cell& c, int waves, Batch action) {
    int level = c.level;
    if (!CanUpgradeMachine(c.type)) return level;
    while (level < MaxUpgradeLevel && waves >= UpgradeWaves[level]) {
        ++level;
        if (action == Batch::Upgrade) break;
    }
    return level;
}
/** 只挑选可复制的配置；新建对象自己的实付金额、冷却、计量起点等绝不随源格覆盖。 */
void CopySettings(Cell& to, const Cell& from) {
    to.route = from.route; to.route2 = from.route2;
    to.filter = from.filter; to.filter2 = from.filter2;
    to.plan = from.plan; to.recipe = from.plan && from.type == M::Cooler ? 1 : 0;
    to.manual = from.manual; to.strictSplit = from.strictSplit;
    to.counterMode = from.counterMode; to.counterOutput = from.counterOutput;
    to.setting = from.setting; to.upperSetting = from.upperSetting;
    to.field = {from.field.column, from.field.shell, from.field.species};
    to.field.enemies = from.field.enemies;
    to.field.bound = from.field.bound;
    to.field.disarmed = from.field.disarmed;
}
bool ValidLayout(const Layout& layout) {
    if (layout.width < 1 || layout.width > MaxColumns || layout.height < 1 || layout.height > MaxRows
        || layout.parts.empty() || layout.parts.size() > CellCount) return false;
    std::array<bool, CellCount> used{};
    std::array<M, CellCount> owners{};
    for (const auto& part : layout.parts) {
        const auto& c = part.config;
        const int i = part.offset;
        if (i < 0 || i >= CellCount || FactoryRow(i) >= layout.height || FactoryColumn(i) >= layout.width
            || used[i] || c.type <= M::Empty || c.type >= M::Count || c.direction < 0 || c.direction > 3
            || c.level < 1 || c.level > MaxUpgradeLevel || (c.level != 1 && !CanUpgradeMachine(c.type))
            || c.route2 < 0 || c.route2 >= Rows || c.filter < -1 || c.filter >= ItemCount
            || c.filter2 < -1 || c.filter2 >= ItemCount || !ValidField(c)
            || c.plan < 0 || c.plan > 1 || (c.plan && !HasSelectionInput(c.type))
            || c.setting < 1 || c.setting > (IsTimedLogic(c.type) ? 120 : 1000000)
            || c.upperSetting < 1 || c.upperSetting > 1000000
            || (c.type == M::StockRegulator && c.setting >= c.upperSetting)
            || (c.strictSplit && c.type != M::Splitter)
            || (c.type != M::Counter && (c.counterMode != CounterMode::Signal || c.counterOutput != CounterOutput::Hold))) return false;
        if (c.type == M::Feeder && (c.filter == AmmoCount || c.filter2 == AmmoCount)) return false;
        if (c.type == M::Cannon) for (int f : {c.filter, c.filter2})
            if (f != static_cast<int>(Ammo::Melon) && f != static_cast<int>(Ammo::IceMelon)) return false;
        used[i] = true; owners[i] = c.type;
        if (c.type == M::Reactor) {
            if (FactoryColumn(i) + 1 >= layout.width || used[RightCell(i)]) return false;
            used[RightCell(i)] = true;
        }
    }
    auto owner = [&](int i) { return i >= 0 && i < CellCount ? owners[i] : M::Empty; };
    for (const auto& p : layout.parts) {
        const auto& c = p.config;
        if (c.powerSource == MainPowerSource) {
            if (c.type != M::PowerBox && !IsPowerFacility(c.type)) return false;
        } else if (c.powerSource != -1 && (owner(c.powerSource) != M::PowerBox || RatedPower(c.type) <= 0)) return false;
        for (int port = 0; port < 2; ++port) {
            if (c.inputs[port] != -1 && !SignalCompatible(owner(c.inputs[port]),c,port)) return false;
            if (p.pumps[port] != -1 && (c.type != M::Reactor || owner(p.pumps[port]) != M::WellPump)) return false;
        }
    }
    return true;
}
}

nlohmann::json Layout::Save() const {
    auto list = nlohmann::json::array();
    for (const auto& [offset, c, pumps] : parts) {
        list.push_back({{"at",offset},{"machine",Describe(c.type).key},{"level",c.level},{"direction",c.direction},
            {"power",c.powerSource},{"inputs",c.inputs},{"pumps",pumps},{"routes",{c.route,c.route2}},
            {"filters",{c.filter,c.filter2}},{"manual",c.manual},{"plan",c.plan},{"strict",c.strictSplit},
            {"setting",c.setting},{"upper",c.upperSetting},{"counter",static_cast<int>(c.counterMode)},
            {"output",static_cast<int>(c.counterOutput)},{"column",c.field.column},{"shell",c.field.shell},{"species",c.field.species},
            {"bound",c.field.bound},{"disarmed",c.field.disarmed}});
        if (c.type == M::HeavyProbe || c.type == M::Railgun) list.back()["enemies"] = c.field.enemies;
    }
    return {{"width",width},{"height",height},{"parts",std::move(list)}};
}

/** 玩家偏好中独立校验每个槽位，拒绝越界、重叠、跨区域引用和不认识的设备。 */
Layout Layout::Read(const nlohmann::json& data) {
    Layout layout;
    try {
        const auto& list = data.at("parts");
        if (!list.is_array() || list.size() > CellCount) return {};
        auto number = [](const nlohmann::json& n) {
            if (!n.is_number_integer() || n < AnyEnemy || n > 1000000) throw std::invalid_argument("施工图数值错误");
            return n.get<int>();
        };
        auto pair = [&](const nlohmann::json& a) {
            if (!a.is_array() || a.size() != 2) throw std::invalid_argument("施工图端口错误");
            return std::array{number(a.at(0)),number(a.at(1))};
        };
        layout.width = number(data.at("width")); layout.height = number(data.at("height"));
        for (const auto& j : list) {
            auto& p = layout.parts.emplace_back(); auto& c = p.config;
            p.offset = number(j.at("at")); c.type = FindMachine(j.at("machine").get<std::string>());
            c.level = number(j.at("level")); c.direction = number(j.at("direction")); c.powerSource = number(j.at("power"));
            c.inputs = pair(j.at("inputs")); p.pumps = pair(j.at("pumps"));
            const auto routes = pair(j.at("routes")), filters = pair(j.at("filters"));
            c.route = routes[0]; c.route2 = routes[1]; c.filter = filters[0]; c.filter2 = filters[1];
            c.manual = j.at("manual").get<bool>(); c.strictSplit = j.at("strict").get<bool>();
            c.plan = number(j.at("plan")); c.setting = number(j.at("setting")); c.upperSetting = number(j.at("upper"));
            c.counterMode = static_cast<CounterMode>(number(j.at("counter")));
            c.counterOutput = static_cast<CounterOutput>(number(j.at("output")));
            if (c.counterMode < CounterMode::Signal || c.counterMode > CounterMode::Transferred
                || c.counterOutput < CounterOutput::Hold || c.counterOutput > CounterOutput::Toggle) return {};
            c.field = {number(j.at("column")),j.at("shell").get<bool>(),number(j.at("species"))};
            if (j.contains("enemies")) c.field.enemies = pair(j.at("enemies"));
            c.field.bound = j.at("bound").get<bool>(); c.field.disarmed = j.at("disarmed").get<bool>();
        }
    } catch (const std::exception&) { return {}; }
    return ValidLayout(layout) ? layout : Layout{};
}

nlohmann::json ReadLayoutLibrary(const nlohmann::json& document) {
    auto result = nlohmann::json::array();
    auto it = document.find("workshopLayouts");
    if (it != document.end() && it->is_array()) for (const auto& entry : *it) {
        if (result.size() == LayoutSlots) break;
        const auto layout = Layout::Read(entry);
        result.push_back(layout.parts.empty() ? nlohmann::json(nullptr) : layout.Save());
    }
    return result;
}

std::vector<int> World::SelectedMachines(int first, int last) const {
    std::vector<int> indices;
    if (!Valid(first) || !Valid(last)) return indices;
    for (int r = std::min(FactoryRow(first), FactoryRow(last)); r <= std::max(FactoryRow(first), FactoryRow(last)); ++r)
        for (int c = std::min(FactoryColumn(first), FactoryColumn(last)); c <= std::max(FactoryColumn(first), FactoryColumn(last)); ++c) {
            const int id = FootprintOwner(FactoryIndex(r, c));
            if (mCells[id].type != M::Empty && (indices.empty() || indices.back() != id)) indices.push_back(id);
        }
    return indices;
}

Layout World::CaptureLayout(int first, int last) const {
    const auto cells = SelectedMachines(first, last);
    if (cells.empty()) return {};
    int x = std::min(FactoryColumn(first),FactoryColumn(last)), right = std::max(FactoryColumn(first),FactoryColumn(last));
    const int y = std::min(FactoryRow(first),FactoryRow(last));
    for (int i : cells) {
        x = std::min(x,FactoryColumn(i));
        right = std::max(right,FactoryColumn(i) + (mCells[i].type == M::Reactor));
    }
    // 按屏幕行列框选后的编号跨区不再单调。只保留框内的机器引用。
    std::array<int, CellCount> offsets;
    offsets.fill(-1);
    for (int id : cells) offsets[id] = FactoryIndex(FactoryRow(id) - y, FactoryColumn(id) - x);
    auto relative = [&](int id) { return id < 0 ? -1 : offsets[id]; };
    Layout layout{right - x + 1, std::abs(FactoryRow(first) - FactoryRow(last)) + 1, {}};
    for (int i : cells) {
        auto& part = layout.parts.emplace_back();
        const auto& from = mCells[i]; auto& c = part.config;
        part.offset = relative(i); c.type = from.type; c.level = from.level; c.direction = from.direction;
        CopySettings(c,from);
        c.powerSource = from.powerSource == MainPowerSource ? MainPowerSource : relative(from.powerSource);
        for (int port = 0; port < 2; ++port) {
            c.inputs[port] = relative(from.inputs[port]);
            if (c.type == M::Reactor) part.pumps[port] = relative(ReactorAt(i).pumps[port]);
        }
    }
    return layout;
}

Quote World::BatchQuote(int first, int last, Batch action, int box) const {
    Quote q;
    if (mPhase == Phase::Dead) { q.error = "基地已失守"; return q; }
    if (action == Batch::Connect && (!Valid(box) || mCells[box].type != M::PowerBox)) {
        q.error = "先选择一个配电箱"; return q;
    }
    double storage = StorageCapacity();
    for (int i : SelectedMachines(first,last)) {
        const auto& c = mCells[i];
        if (action == Batch::Upgrade || action == Batch::Maximize) {
            const int to = LastLevel(c,mCompletedWaves,action);
            if (to == c.level) { ++q.skipped; continue; }
            for (int lv = c.level; lv < to; ++lv) q.cost += UpgradeCost(Describe(c.type).cost,lv);
        } else if (action == Batch::Remove) {
            q.cost -= RemoveRefund(i); q.cargo += c.TotalStock() + c.volleyRemaining;
            if (c.type == M::Battery && c.powerSource == MainPowerSource) storage -= BatteryStorage;
        } else if (action == Batch::Connect) {
            if (!CanConnectPower(box,i) || c.powerSource == box) { ++q.skipped; continue; }
        } else {
            if (!CanSwitchMachine(c.type) || c.manual == (action == Batch::Start)) { ++q.skipped; continue; }
            if (c.type == M::Reactor && (mPhase != Phase::Planning || (action == Batch::Start
                && (ReactorAt(i).wreck || ReactorAt(i).NeedsCooldownBeforeStart())))) { ++q.skipped; continue; }
        }
        ++q.count;
    }
    if (storage + 1e-8 < mStoredKwh) q.error = "拆除后电池装不下余电";
    else if (q.cost > mEnergy) q.error = std::format("还差 {} 阳光", q.cost - static_cast<int>(mEnergy));
    else if (!q.count) q.error = "选区里没有适用的机器";
    return q;
}

bool World::ApplyBatch(int first, int last, Batch action, int box) {
    if (!BatchQuote(first,last,action,box).Ready()) return false;
    auto next = std::make_unique<World>(*this);
    for (int i : SelectedMachines(first,last)) {
        const auto& c = mCells[i];
        if (action == Batch::Upgrade || action == Batch::Maximize) {
            for (int lv = c.level; lv < LastLevel(c,mCompletedWaves,action); ++lv)
                if (!next->Upgrade(i)) return false;
        } else if (action == Batch::Remove) {
            if (!next->Remove(i)) return false;
        } else if (action == Batch::Connect) {
            if (CanConnectPower(box,i) && !next->ConnectPower(box,i)) return false;
        } else if (CanSwitchMachine(c.type)) {
            const bool on = action == Batch::Start;
            if (c.type == M::Reactor) next->SetMachineRunning(i,on);
            else next->mCells[i].manual = on;
        }
    }
    *this = std::move(*next);
    return true;
}

Quote World::LayoutQuote(const Layout& layout) const {
    Quote q;
    if (!ValidLayout(layout) || mPhase == Phase::Dead) { q.error = "没有可用的施工图"; return q; }
    bool freeGrower = mCommissions.FreeUses(Blueprint::PressureGrower) > 0;
    std::array<int, static_cast<size_t>(M::Count)> additions{};
    for (const auto& p : layout.parts) {
        const auto& c = p.config;
        const auto& def = Describe(c.type);
        if (!Unlocked(c.type)) {
            q.error = mCompletedWaves < def.unlockWave ? std::format("{}需要守住第 {} 波",def.name,def.unlockWave)
                : std::format("还缺{}蓝图",def.name);
        } else if (mCompletedWaves < UpgradeWaves[c.level - 1]) q.error = std::format("等级需要守住第 {} 波",UpgradeWaves[c.level - 1]);
        else if (c.type == M::Reactor && mPhase != Phase::Planning) q.error = "核电站请在准备期施工";
        else if (c.type == M::Cooler && mCompletedWaves < 8 && (c.plan || c.inputs[1] >= 0)) q.error = "冰瓜配方需要守住第 8 波";
        else if ((c.filter >= 0 && !ItemUnlocked(c.filter)) || (c.filter2 >= 0 && !ItemUnlocked(c.filter2)))
            q.error = "方案中的物料尚未解锁";
        if (c.field.species >= 0) {
            const auto* plant = FindPlant(static_cast<PlantType>(c.field.species));
            if (plant && !PlantUnlocked(*this,*plant)) q.error = std::format("尚未解锁{}",plant->name);
        }
        ++additions[static_cast<size_t>(c.type)];
        if (freeGrower && c.type == M::PressureGrower) freeGrower = false;
        else q.cost += def.cost;
        for (int level = 1; level < c.level; ++level) q.cost += UpgradeCost(def.cost,level);
        for (int pump : p.pumps) if (pump >= 0) q.cost += ReactorPipeCost;
        ++q.count;
    }
    // 预览整张图累计需求，避免同一张图中的每台炮分别通过单建检查。
    for (size_t i = 0; i < additions.size() && q.error.empty(); ++i)
        if (additions[i]) q.error = BuildLimitReason(static_cast<M>(i), additions[i]);
    if (q.error.empty() && (layout.width > mColumns || layout.height > mRows)) q.error = "厂区太小，请先扩建";
    if (q.error.empty() && q.cost > mEnergy) q.error = std::format("还差 {} 阳光", q.cost - static_cast<int>(mEnergy));
    return q;
}

/** 施工图沿用厂区的分区编号，落地时以左上角为原点重新计算格位。 */
static int PasteIndex(int origin, int offset) {
    return FactoryIndex(FactoryRow(origin) + FactoryRow(offset), FactoryColumn(origin) + FactoryColumn(offset));
}

Quote World::PasteQuote(const Layout& layout, int origin) const {
    auto q = LayoutQuote(layout);
    if (!q.Ready()) return q;
    if (!Valid(origin) || FactoryColumn(origin) + layout.width > mColumns || FactoryRow(origin) + layout.height > mRows) {
        q.error = "请把整张图放进厂区";
        return q;
    }
    for (const auto& p : layout.parts) {
        const int i = PasteIndex(origin, p.offset);
        if (FootprintOwner(i) != i || mCells[i].type != M::Empty || (p.config.type == M::Reactor && mCells[RightCell(i)].type != M::Empty)) {
            q.error = std::format("第 {} 行第 {} 列已占用",FactoryRow(i) + 1,FactoryColumn(i) + 1);
            break;
        }
    }
    return q;
}

bool World::Paste(const Layout& layout, int origin) {
    if (!PasteQuote(layout,origin).Ready()) return false;
    auto next = std::make_unique<World>(*this);
    // 先建齐全部主体再接线，支持环路、反向接线与双管共井。任一步失败均丢弃副本。
    for (const auto& p : layout.parts) {
        const auto& c = p.config;
        const int i = PasteIndex(origin, p.offset);
        if (!next->Build(i,c.type,c.direction)) return false;
        for (int level = 1; level < c.level; ++level) if (!next->Upgrade(i)) return false;
        CopySettings(next->mCells[i],c);
    }
    for (const auto& p : layout.parts) {
        const auto& c = p.config;
        const int i = PasteIndex(origin, p.offset);
        if (c.powerSource != -1 && !next->ConnectPower(c.powerSource == MainPowerSource ? MainPowerSource : PasteIndex(origin, c.powerSource),i)) return false;
        for (int port = 0; port < 2; ++port) {
            if (c.inputs[port] >= 0 && !next->Connect(PasteIndex(origin, c.inputs[port]),i,port)) return false;
            if (p.pumps[port] >= 0 && !next->ConnectPipe(i,port,PasteIndex(origin, p.pumps[port]))) return false;
        }
    }
    *this = std::move(*next);
    return true;
}

int World::ReturnAmmo(int row, Ammo item, int store, bool commit) {
    if (mPhase != Phase::Planning || row < 0 || row >= Rows || item < Ammo::Pea || item >= Ammo::Scrap
        || !Valid(store) || mCells[store].type != M::Store || !Accepts(mCells[store],item)) return 0;
    auto& c = mCells[store];
    const int amount = std::min(mLanes[row].Inventory(item), Capacity(c.type,c.level) - c.TotalStock());
    if (commit && amount > 0) {
        mLanes[row].Inventory(item) -= amount;
        c.AddStock(item, amount, amount);
    }
    return amount;
}
}
