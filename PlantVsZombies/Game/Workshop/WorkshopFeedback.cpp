#include "Workshop.h"
#include "WorkshopRoster.h"
#include <cmath>
#include <format>
#include <functional>

namespace Workshop {
const char* SignalName(bool signal) { return signal ? "开（高）" : "关（低）"; }
std::string PortLabel(const Cell& cell, int port) {
    if (IsProbe(cell.type)) return port == 0 ? "无 A 口" : "无 B 口";
    if (IsArtillery(cell.type)) return port == 0 ? "A 开火许可" : "B 火控方案";
    if (IsSupport(cell.type) || cell.type == Machine::Controller) return port == 0 ? "A 启动" : "无 B 口";
    if (cell.type == Machine::Reactor) return port == 0 ? "A 抢修许可" : "B 降至常规";
    if (port == 1) {
        if (cell.type == Machine::Cooler) return "B 配方";
        if (cell.type == Machine::PowerBox) return "B 优先级";
        if (HasSelectionInput(cell.type)) return "B 方案";
        if (cell.type == Machine::Counter || cell.type == Machine::Latch) return "B 清零";
        return "B 条件";
    }
    if (cell.type == Machine::PowerBox) return "A 支路通断";
    if (RatedPower(cell.type) > 0) return "无 A 口";
    if (IsStockSensor(cell.type)) return "A 看库存";
    if (cell.type == Machine::EnemySensor || cell.type == Machine::Switch) return "A 未使用";
    if (cell.type == Machine::Counter) return cell.counterMode == CounterMode::Signal ? "A 信号" : "A 计量";
    if (cell.type == Machine::Latch) return "A 开启";
    if (cell.type == Machine::Cannon) return "A 开火";
    if (IsLogic(cell.type) && cell.type != Machine::Timer) return "A 条件";
    return "A 启停";
}

std::vector<std::string> World::Explain(int index) const {
    if (!Valid(index) || mCells[index].type == Machine::Empty) return {};
    const auto& c = mCells[index];
    const bool circuits = Unlocked(Machine::Switch);
    std::vector<std::string> result;
    result.push_back(mPhase == Phase::Planning ? (circuits ? "准备期全厂停机；线上的开/关保留上次结果，开波后重新计算。" : "准备期全厂停机；布局与库存保留，开始袭击后生产。")
        : mPhase == Phase::Dead ? "基地失守，所有经营计时已停止。" : circuits ? "高信号=开，低信号=关；表示条件成立与否，不表示电力大小。" : "袭击中工厂持续运行；加工会消耗阳光与电力。");
    // 有限展开，环路保留为有名元件，不把反馈电路递归展开到无限长。
    std::function<std::string(int, int)> rule = [&](int at, int depth) -> std::string {
        if (!Valid(at)) return "未连接";
        const auto& node = mCells[at];
        if (depth == 0) return std::format("{}({},{})", Describe(node.type).name, FactoryRow(at) + 1, FactoryColumn(at) + 1);
        if (node.type == Machine::EnemySensor) return node.setting == 1 ? std::format("第{}路有僵尸", node.route + 1) : std::format("第{}路敌数≥{}", node.route + 1, node.setting);
        if (node.type == Machine::StockSensor) return std::format("{}{}库存≥{}", node.inputs[0] < 0 ? std::format("第{}路", node.route + 1) : "指定机器的", AmmoName(node.filter), node.setting);
        if (node.type == Machine::ChargeProbe) return std::format("全厂余电低于{}%",node.setting);
        if (node.type == Machine::Proximity) return std::format("第{}路有敌人越过第{}列警戒线",node.route+1,node.field.column+1);
        if (node.type == Machine::HeavyProbe) return std::format("第{}路出现{}",node.route+1,EnemyName(node.field.enemies[0]));
        if (node.type == Machine::FireWatch) return std::format("第{}路有敌且缺弹或停火达{}秒",node.route+1,node.setting);
        if (node.type == Machine::HealthProbe || node.type == Machine::Vacancy) {
            const auto* plant = FindPlant(static_cast<PlantType>(node.field.species));
            return std::format("第{}路{}{}",node.route+1,plant ? std::string(plant->name)
                : std::format("第{}列{}",node.field.column+1,node.field.shell ? "外壳" : "内层"),
                node.type == Machine::Vacancy ? "空缺" : std::format("血量低于{}%",node.setting));
        }
        if (node.type == Machine::Not) {
            if (Valid(node.inputs[0]) && mCells[node.inputs[0]].type == Machine::EnemySensor) {
                const auto& enemy = mCells[node.inputs[0]];
                return enemy.setting == 1 ? std::format("第{}路没有僵尸", enemy.route + 1) : std::format("第{}路敌数<{}", enemy.route + 1, enemy.setting);
            }
            return "条件不成立（" + rule(node.inputs[0], depth - 1) + "）";
        }
        if (node.type == Machine::And || node.type == Machine::Or || node.type == Machine::Xor)
            return "（" + rule(node.inputs[0], depth - 1) + (node.type == Machine::And ? " 且 " : node.type == Machine::Xor ? " != " : " 或 ")
                + rule(node.inputs[1], depth - 1) + "）";
        return Describe(node.type).name;
    };
    for (int port = 0; circuits && port < 2; ++port) {
        const int source = c.inputs[port];
        if (IsProbe(c.type) || (port == 1 && !HasSignalInput(c.type, 1))) continue;
        if (source < 0) {
            if (c.type == Machine::Reactor || IsSupport(c.type) || c.type == Machine::Controller) { result.push_back(PortLabel(c, port) + "：未连接，手动控制。"); continue; }
            result.push_back(PortLabel(c, port) + "：未接线。" + (port == 1 && HasSelectionInput(c.type) ? "使用手动选择的方案。"
                : port == 0 && !IsLogic(c.type) ? "默认允许运行。" : ""));
        } else {
            const bool measuring = port == 0 && (IsStockSensor(c.type) || (c.type == Machine::Counter && c.counterMode != CounterMode::Signal));
            result.push_back(PortLabel(c, port) + " ← " + rule(source, 3) + (measuring ? "（读取数量）" : std::string("；当前信号：") + SignalName(mCells[source].signal)));
        }
    }
    if (IsProbe(c.type)) result.push_back("触发条件：" + rule(index,1));
    if (IsSupport(c.type) || c.type == Machine::Controller)
        result.push_back(std::format("自动请求{}，每次耗电 {:.2f} kWh。当前储电 {:.2f} kWh。",c.manual ? "开启" : "关闭",
            IsSupport(c.type) ? Support(c.type).kwh : ControlKwh, mStoredKwh));
    if (c.type == Machine::EnemySensor) result.push_back(std::format("监视第{}路：当前{}只，门槛{}只。达到门槛才开；不能直接比较两路谁更多。", c.route + 1, mEnemyCounts[c.route], c.setting));
    if (IsStockSensor(c.type)) {
        const auto& lane = mLanes[c.route];
        const int count = c.inputs[0] >= 0 ? (c.filter < 0 ? mCells[c.inputs[0]].TotalStock() : mCells[c.inputs[0]].Inventory(static_cast<Ammo>(c.filter)))
            : c.filter < 0 ? lane.TotalStock() : c.filter < AmmoCount ? lane.Inventory(static_cast<Ammo>(c.filter)) : 0;
        result.push_back(c.type == Machine::StockRegulator
            ? std::format("检测{}库存：当前{}；低于{}开，达到{}关，中间保持上次输出。", AmmoName(c.filter), count, c.setting, c.upperSetting)
            : std::format("检测{}库存：当前{}，门槛{}；达到门槛输出开（高）。", AmmoName(c.filter), count, c.setting));
        if (c.inputs[0] < 0 && c.filter >= 0 && c.filter < AmmoCount && (c.type == Machine::StockRegulator ? c.upperSetting : c.setting) > lane.Quota(static_cast<Ammo>(c.filter)))
            result.push_back("提醒：门槛高于这个弹种的配额，正常补货无法补到门槛；检查弹仓配额。");
    }
    if (IsLogic(c.type)) result.push_back(std::string("当前输出：") + SignalName(c.signal) + "；每拍传播一级，开波后可能需数拍才稳定。");
    if (c.type == Machine::DelayRelay || c.type == Machine::Pulse) {
        result.push_back(Describe(c.type).Description());
        result.push_back(std::format("设定{}秒，当前计时{:.2f}秒；准备/暂停冻结，读档续接，不补触发。", c.setting, c.clock));
    }
    if (HasSelectionInput(c.type)) {
        if (circuits) result.push_back(std::format("B 关（低）→方案1；B 开（高）→方案2。当前方案{}。", ActivePlan(index) + 1));
        if (c.type == Machine::Feeder) result.push_back(std::format("当前送第{}路的{}弹药；不会因另一方案缺弹而自行切换。", ActiveRoute(index) + 1, AmmoName(ActiveFilter(index))));
    }
    if (RatedPower(c.type, c.level) > 0) result.push_back(std::format("加工电源{}，本机需求{:.1f}电力。", c.manual ? "开" : "关", MachinePower(index))
        + "自动启停请控制所接配电箱；本机手动关闭为0用电。");
    if (RatedPower(c.type) > 0) {
        result.push_back(c.powerSource < 0 ? "未接配电箱：按P，先点配电箱再点本机。"
            : std::format("连接配电箱({},{})；实际加工速度{:.0f}%。", FactoryRow(c.powerSource) + 1, FactoryColumn(c.powerSource) + 1, MachineSpeed(index) * 100));
    }
    if (c.type == Machine::PowerBox) {
        const auto b = Distribution().branches[index];
        result.push_back(b.connected ? "总站已接入。" : "未接总站：点总站按钮，再点本配电箱。");
        result.push_back(std::format("{}支路：需求{:.1f}，分到{:.1f}，加工速度{:.0f}%。", b.priority ? "优先" : "普通", b.demand, b.allocated, b.speed * 100));
        if (b.demand > 0) result.push_back(std::format("供电率{:.0f}%；这与加工速度不同，产速为供电率的平方。", b.allocated / b.demand * 100));
        result.push_back("优先层先分配，同层按需求比例分配；产速为供电比的平方。");
    }
    if (const auto warning = MaterialWarning(index); !warning.empty()) result.push_back(warning);
    if (c.type == Machine::Feeder) {
        const auto& lane = mLanes[ActiveRoute(index)];
        if (lane.TotalStock() >= MagazineCapacity) result.push_back("目标路线的总弹仓已满，等待植物消耗后再送。");
        else for (int a = 0; a < AmmoCount; ++a) {
            if ((ActiveFilter(index) >= 0 && ActiveFilter(index) != a) || (ActiveFilter(index) < 0 && c.Inventory(static_cast<Ammo>(a)) == 0)) continue;
            const auto item = static_cast<Ammo>(a);
            if (lane.Inventory(item) >= lane.Quota(item)) result.push_back(std::format("第{}路{}配额已满：{}/{}。总仓剩余空间预留给其他弹种，可点弹仓调整配额。", ActiveRoute(index) + 1, AmmoName(a), lane.Inventory(item), lane.Quota(item)));
        }
    }
    result.push_back("状态：" + Status(index));
    if (HasDirectionalOutput(c.type)) result.push_back(InspectOutput(index).message);
    return result;
}

float World::PlantCooldown(const std::string& key, int replanter) const {
    if (mPhase == Phase::Planning) return 0;
    const auto* timers = &mPlantCooldowns;
    if (replanter != -1) {
        const auto it = mReplantCooldowns.find(replanter);
        if (it == mReplantCooldowns.end()) return 0;
        timers = &it->second;
    }
    const auto found = timers->find(key);
    return found == timers->end() ? 0 : found->second;
}
void World::StartPlantCooldown(const std::string& key, float seconds, int replanter) {
    if (mPhase != Phase::Assault || !std::isfinite(seconds) || seconds <= 0 || seconds > 600
        || !FindPlant(std::string_view(key))) return;
    if (replanter == -1) mPlantCooldowns[key] = seconds;
    else if (Valid(replanter) && mCells[replanter].type == Machine::Replanter)
        mReplantCooldowns[replanter][key] = seconds;
}

/** 只检查接到本格的真实库存；混料缓存不删除，冷凝机可保留下一配方原料。 */
std::string World::MaterialWarning(int i) const {
    if (!Valid(i)) return {};
    const auto& c = mCells[i];
    if (c.type != Machine::Cooler && c.type != Machine::Feeder && c.type != Machine::Store
        && c.type != Machine::Cannon && c.type != Machine::Recycler && c.type != Machine::RepairAssembler) return {};
    const int expected = c.type == Machine::Cooler ? static_cast<int>(ActivePlan(i) ? Ammo::Melon : Ammo::Pea)
        : (c.type == Machine::Recycler || c.type == Machine::RepairAssembler) ? static_cast<int>(Ammo::Scrap) : ActiveFilter(i);
    auto name = [](int item) -> std::string { return item == 0 ? "普通豌豆" : item == 1 ? "寒冰豌豆" : AmmoName(item); };
    // 已缓存的成品不是来料；冷凝时只对比两种原料。B 接管后的备料属于正常调度。
    if (expected >= 0 && c.inputs[1] < 0 && c.Inventory(static_cast<Ammo>(expected)) == 0) {
        for (int a = 0; a < ItemCount; ++a) {
            if (a == expected || c.Inventory(static_cast<Ammo>(a)) == 0) continue;
            if (c.type == Machine::RepairAssembler && a == static_cast<int>(Ammo::RepairKit)) continue;
            if (c.type == Machine::Cooler && a != 0 && a != static_cast<int>(Ammo::Melon)) continue;
            if (c.type == Machine::Cannon) continue;
            return "库存待切换：现有" + name(a) + "，当前方案使用" + name(expected);
        }
    }
    for (int direction = 0; direction < 4; ++direction) {
        const int source = Neighbor(i, direction);
        if (source < 0) continue;
        const auto& upstream = mCells[source];
        if (!HasDirectionalOutput(upstream.type)) continue;
        for (int port = 0; port < (upstream.type == Machine::Splitter ? 2 : 1); ++port) {
            if (Neighbor(source, (upstream.direction + port) % 4) != i) continue;
            if (upstream.type == Machine::Splitter && upstream.strictSplit && port != ActivePlan(source)) continue;
            for (int a = 0; a < ItemCount; ++a) {
                const auto item = static_cast<Ammo>(a);
                if (upstream.Inventory(item) == 0) continue;
                if (upstream.type == Machine::RepairAssembler && item != Ammo::RepairKit) continue;
                if (upstream.type == Machine::Cooler && item != Ammo::Ice && item != Ammo::IceMelon) continue;
                if (upstream.type == Machine::Splitter && !upstream.strictSplit && upstream.filter >= 0
                    && (upstream.filter == a) != (port == 1)) continue;
                if (!Accepts(c, item)) return "来料不匹配：上游送来" + name(a) + "，本机接收" + (expected >= 0 ? name(expected) : "瓜弹");
                if (c.type == Machine::Cooler && expected != a && c.inputs[1] < 0)
                    return "配方不匹配：送来" + name(a) + "，当前加工" + name(expected) + "；可点击方案切换";
            }
        }
    }
    return {};
}
}
