"""工坊火控、电表、同种并发补种和东扩的真实交互。只运行在 AutoTest 隔离基地。"""
import json
import sys
from math import isclose

from verify_workshop_automation import ROOT, Run

MARSHAL, FORKLIFT = 75, 73


def hold(t):
    """停在第一只自然生成之前，保留一份可重放的袭击。"""
    t.act("start")
    t.act("pause")
    t.save("started")
    t.load("started", [("/state/assaultTypes", [2, 2]), ("/state/formations", []), ("/state/remainingSpawns", 2),
                       ("/state/spawnClock", 5), ("/state/transportClock", 0)])
    t.op("set_weather", intensity="CLEAR", duration=100)
    t.act("view_front")
    t.check("paused", True)
    t.save("held")


def advance(t, seconds):
    t.act("pause")
    t.op("wait_seconds", value=seconds)
    t.act("pause")
    t.op("wait_frames", value=3)


def fire_control():
    t = Run("fire_control", wave=100)
    t.load("planning", [("/state/gridLevel", 6), ("/state/storedKwh", 8), ("/state/energy", 120000)])
    t.op("show_zombie_hp", on=False)
    t.act("view_factory")
    t.click("catalog")
    t.click("catalog_support")
    t.shot("weapons")
    t.click("machine_guide_45")
    t.check("guideTopic", 65)
    t.shot("priority_guide")
    # 用同样的两根线比较三种接收设备。退出回原页，真实接线、库存、教程进度均不变。
    t.save("before_demo")
    t.click("signal_demo")
    t.check("signalDemoOpen", True)
    t.check("signalDemo.receiver", "railgun")
    t.check("signalDemo.a", True)
    t.check("signalDemo.b", False)
    t.shot("rail_tf")
    t.click("demo_b")
    t.check("signalDemo.b", True)
    t.shot("rail_tt")
    t.click("demo_a")
    t.check("signalDemo.a", False)
    t.click("demo_box")
    t.check("signalDemo.receiver", "power_box")
    t.check("signalDemo.b", True)
    t.shot("box_ft")
    t.click("demo_feeder")
    t.check("signalDemo.receiver", "feeder")
    t.check("signalDemo.a", False)
    t.esc()
    t.check("signalDemoOpen", False)
    t.check("guideTopic", 65)
    t.save("after_demo")
    t.act("guide_close")
    t.click("machine_guide_46")
    t.shot("mortar_guide")
    t.act("guide_close")
    t.op("click", target="workshop_machine", type=45, hold_frames=4)
    t.op("wait_frames", value=4)
    t.cell(0, 4)
    t.check("cells.4.type", "railgun")
    t.esc()
    t.click("catalog")
    t.click("catalog_logic")
    t.point(687, 64)  # 电路图册下一页
    t.check("catalogPage", 1)
    t.shot("logic")
    t.click("machine_guide_47")
    t.check("guideTopic", 67)
    t.shot("xor_guide")
    t.act("guide_close")
    t.op("click", target="workshop_machine", type=47, hold_frames=4)
    t.op("wait_frames", value=4)
    t.cell(0, 7)
    t.check("cells.7.type", "xor")
    t.esc()

    # 叉车探头和铸帅探头先合流，再将铸帅接 B。两个信号同时为真时 OR 为真，XOR 为假。
    for slot, name in enumerate(("heavy_probe", "heavy_probe", "or", "railgun", "switch",
                                 "shock_mortar", "xor"), 1):
        if name not in ("railgun", "xor"):
            t.build(name, slot)
    t.act("config_open", 1)
    t.click("cfg_route0")
    t.click("cfg_enemy0")
    t.check("enemyPicker", True)
    t.shot("picker")
    t.click(f"enemy_pick_{FORKLIFT}")
    t.check("enemyPicker", False)
    t.check("cells.1.field.enemies.0", FORKLIFT)
    t.shot("probe")
    t.click("cfg_close")
    t.act("route0", 2, 2)
    t.act("enemy0", 2, MARSHAL)
    t.act("config_open", 4)
    t.op("wait_frames", value=4)
    t.check("configMachine", 4)
    t.click("cfg_route0")
    t.check("cells.4.route", 1)
    t.click("cfg_route1")
    t.check("cells.4.route2", 1)
    t.click("cfg_route1")
    t.check("cells.4.route2", 2)
    t.click("cfg_enemy0")
    t.click(f"enemy_pick_{FORKLIFT}")
    t.click("cfg_enemy1")
    t.esc()
    t.check("configOpen", True)
    t.click("cfg_plan1")
    t.check("cells.4.activePlan", 1)
    t.shot("profiles")
    t.click("cfg_demo")
    t.check("signalDemo.receiver", "railgun")
    t.check("signalDemo.a", True)
    t.check("signalDemo.b", False)
    t.click("demo_close")
    t.check("configMachine", 4)
    t.check("cells.4.activePlan", 1)
    t.click("cfg_close")
    for gate in (3, 7):
        t.act("wire_a", gate, 1)
        t.act("wire_b", gate, 2)
    t.act("wire_a", 4, 3)
    t.act("wire_b", 4, 2)
    t.act("route0", 6, 2)
    t.act("route1", 6, 4)
    t.act("wire_a", 6, 5)
    t.act("config_open", 6)
    t.click("cfg_setting3")
    t.check("cells.6.setting", 13)
    t.shot("mortar_config")
    t.click("cfg_close")
    t.act("setting", 6, 8)
    t.shot("factory")
    hold(t)
    t.spawn(1, 665, "ZOMBIE_ARMORED_FORKLIFT")
    t.spawn(2, 570, "ZOMBIE_NORMAL")
    t.spawn(2, 835, "ZOMBIE_LEGION_MARSHAL")
    advance(t, .30)
    t.check("cells.1.signal", True)
    t.check("cells.2.signal", True)
    t.check("cells.3.signal", False)
    t.check("cells.4.activeRoute", 2)
    t.check("storedKwh", 8)
    t.save("engaged")
    advance(t, .27)
    t.check("cells.7.signal", False)
    t.check("cells.3.signal", True)
    t.bounds("cells.4.clock", 33, 34)
    t.check("cells.6.clock", 0)
    t.shot("rail")
    t.dump("rail")
    t.click("grid")
    t.check("gridOpen", True)
    t.shot("front_meter")
    t.click("grid_close")
    t.save("rail_mid")
    t.act("view_factory")
    t.act("config_open", 4)
    t.check("artilleryCoverage", 1)
    t.shot("wired")
    t.click("cfg_activate")
    t.click("cfg_close")
    t.act("grid_open")
    t.shot("meter")
    t.click("grid_close")
    t.load("rail_mid")
    t.act("view_front")
    t.dump("rail_restored")
    t.bounds("storedKwh", 6.19, 6.21)
    advance(t, .55)
    t.check("artilleryEffects.WorkshopRailImpact.count", 0)
    t.bounds("storedKwh", 6.19, 6.21)
    # 同样的配置只出现叉车，B 为假切回方案 1，异或门应输出真。
    t.load("held")
    t.spawn(1, 725, "ZOMBIE_ARMORED_FORKLIFT")
    advance(t, .58)
    t.check("cells.7.signal", True)
    t.check("cells.4.activeRoute", 1)
    t.dump("fallback")
    # 两台打断常规铸帅军令，另两台应保留。旧信号或同拍过杀不能多扣一发。
    t.load("engaged")
    for slot in (21, 22, 23):
        t.build("railgun", slot, 2)
        t.act("enemy0", slot, MARSHAL)
        t.act("wire_a", slot, 3)
    advance(t, .28)
    t.dump("stack")
    t.shot("stack")

    # 全厂独立计数。关机仍占名额，图册和继续建造都要阻止超额，拆掉再建要接续余时。
    t.act("view_factory")
    t.build("shock_mortar", 24)
    t.build("shock_mortar", 25)
    t.act("configure", 23)
    t.dump("limited")
    t.act("build", 26, type="railgun", expectedSuccess=False)
    t.act("build", 27, type="shock_mortar", expectedSuccess=False)
    t.click("catalog")
    t.click("catalog_support")
    for kind in (45, 46):
        t.op("click", target="workshop_machine", type=kind, hold_frames=4)
        t.op("wait_frames", value=4)
        t.check("catalogOpen", True)
    t.shot("limits")
    t.click("catalog_close")
    t.dump("blocked")
    t.act("remove", 21)
    t.act("save")
    t.act("reload")
    t.build("railgun", 26)
    t.bounds("cells.26.clock", 33, 34)
    t.act("build", 27, type="railgun", expectedSuccess=False)
    t.dump("rebuilt")
    t.act("view_front")
    # 无炮时用同一份铸帅状态确认能发出军令。
    t.load("engaged", [("/state/cells/4/manual", False), ("/state/cells/6/manual", False)])
    advance(t, 4.25)
    t.dump("orders")
    t.shot("orders")

    # 中心路 3 只，邻路各 2 和 3 只。门槛前不扣电。远列与隔路的敌人保留。
    t.load("held")
    for row, x in [(2, 420), (0, 795), (4, 795), (1, 716), (1, 777), (2, 750),
                   (2, 820), (2, 797), (3, 814), (3, 855)]:
        t.spawn(row, x)
    advance(t, .30)
    t.check("cells.6.clock", 0)
    t.check("storedKwh", 8)
    t.dump("before_mortar")
    t.spawn(3, 738)
    t.act("view_factory")
    t.act("config_open", 6)
    t.check("artilleryCoverage", 8)
    t.shot("coverage")
    t.click("cfg_close")
    t.act("view_front")
    advance(t, .30)
    t.shot("mortar")
    t.dump("mortar")
    t.bounds("storedKwh", 6.74, 6.76)
    advance(t, .24)
    t.shot("afterglow")
    advance(t, 2.5)
    t.dump("settled")

    # 手动忽略人数门槛，空打、缺电和冷却中都不能支付或伤敌。
    t.load("held", [("/state/storedKwh", 1.24)])
    t.spawn(2, 790)
    t.manual(6)
    t.check("cells.6.clock", 0)
    t.check("storedKwh", 1.24)
    t.check("nativeZombiesByID.1.hp", 270)
    t.load("held")
    t.manual(6)
    t.check("storedKwh", 8)
    t.spawn(2, 790)
    t.manual(6)
    t.manual(6)
    t.check("cells.6.clock", 22)
    t.bounds("storedKwh", 6.74, 6.76)

    # 拥挤到单发破片耗尽时，较远的两只即使先生成、也在范围内，仍须让位于爆心目标。
    t.load("held")
    t.act("setting", 6, 100)
    t.spawn(1, 695)
    t.spawn(3, 865)
    for _ in range(100):
        t.spawn(2, 780)
    t.act("config_open", 6)
    t.check("artilleryCoverage", 100)
    t.click("cfg_close")
    t.act("view_front")
    advance(t, .32)
    t.dump("crowd")
    t.write()


def replant_parallel():
    t = Run("parallel_planting")
    for index, row in [(1, 1), (3, 3)]:
        t.plant("wallnut", row, 5)
        t.build("vacancy", index)
        t.build("replanter", index+1)
        t.bind(index, row, 5)
        t.bind(index+1, row, 5)
        t.act("wire_a", index+1, index)
    t.save("bound")
    t.load("bound", [("/battle/plants", [])])
    hold(t)
    t.plant("wallnut", 0, 5)
    t.plant("wallnut", 2, 5, False)
    advance(t, .36)
    t.check("nativePlantsByCell.1_5.hp", 4000)
    t.check("nativePlantsByCell.3_5.hp", 4000)
    t.bounds("storedKwh", .59, .61)
    t.dump("planted")
    t.save("together")
    t.act("view_factory")
    t.act("config_open", 2)
    t.shot("timers")
    t.click("cfg_close")
    t.load("together", [("/battle/plants", []), ("/state/cells/2/clock", 0), ("/state/cells/4/clock", 0),
                        ("/state/plantCooldowns/wallnut", 0), ("/state/cells/4/plantCooldowns/wallnut", .1)])
    advance(t, .52)
    t.bounds("storedKwh", .39, .41)
    t.dump("one_ready")
    t.plant("wallnut", 2, 4)
    t.save("parallel")
    t.load("parallel")
    t.dump("roundtrip")
    t.write()


def east_wing():
    t = Run("east_wing", wave=146)
    t.load("planning", [("/schemaVersion", 21), ("/state/columns", 20), ("/state/rows", 20)])
    t.check("cells.40.type", "power_box")
    t.act("view_factory")
    for _ in range(10):
        t.click("expand")
    t.check("columns", 40)
    t.check("rows", 20)
    t.act("expand", expectedSuccess=False)
    t.build("reactor", 19)
    t.build("well_pump", 401)
    t.act("wire_power", 401, 40)
    t.act("reactor_pipe1", 19, 401)
    t.build("switch", 799)
    t.build("shock_mortar", 380)
    t.act("wire_a", 380, 799)
    t.act("fit")
    t.cell(0, 20)
    t.check("selected", 19)
    t.shot("seam")
    t.cell(19, 39)
    t.check("selected", 799)
    t.check("selectedVisible", True)
    t.shot("east")
    t.cell(19, 0)
    t.check("selected", 380)
    t.act("save")
    t.act("reload")
    t.check("cells.380.inputs.0", 799)
    t.check("cells.19.reactor.pumps.0", 401)
    t.check("cells.401.powerSource", 40)
    t.shot("full")
    t.write()


def fire_peas():
    t = Run("fire_peas", wave=25, blueprints=(1, 2))
    t.op("show_zombie_hp", on=False)
    t.act("guide", 109)
    t.check("guideTopic", 109)
    t.shot("torch_guide")
    t.act("guide_close")
    for tag, heavy, flame, damage in [("normal", False, True, 60), ("heavy", True, True, 180),
                                      ("plain", True, False, 60)]:
        t.load("planning")
        t.plant("pea", 2, 2)
        if heavy:
            t.plant("heavy_gatling", 2, 2)
        if flame:
            t.plant("blaze_torch", 2, 3)
        hold(t)
        t.load("held", [("/state/lanes/2/ammo", 4 if heavy else 1)])
        t.op("spawn_zombie", type="ZOMBIE_GARGANTUAR", row=2, x=850, stationary=True, frozen=True)
        t.check("nativeZombiesByID.1.hp", 2980)
        t.check("nativeZombiesByID.1.chilled", True)
        t.act("pause")
        t.op("wait_value", path="workshop.nativeZombiesByID.1.hp", equals=2980-damage, timeout=6)
        t.act("pause")
        t.op("wait_frames", value=4)
        t.check("nativeZombiesByID.1.chilled", True)
        t.bounds("nativeZombiesByID.1.frozenSeconds", .01, 6)
        t.check("hasPeaHitParticles", not flame)
        t.bounds("fireImpactQuads", int(flame), 50 if flame else 0)
        t.dump(tag)
        t.shot(tag)
        t.act("pause")
    t.write()


def verify():
    def read(group, name):
        path = ROOT / "out" / ("smoke_workshop_" + group) / (name + ".json")
        return json.loads(path.read_text(encoding="utf-8"))

    def state(name, group="fire_control"):
        return read(group, name)["workshop"]

    def hits(w):
        return {int(k): z["hp"] for k, z in w["nativeZombiesByID"].items()}

    for group in ("fire_control", "parallel_planting", "east_wing", "fire_peas"):
        assert read(group, "status")["status"] == "passed", group

    assert read("fire_control", "before_demo") == read("fire_control", "after_demo")
    rail, restored = state("rail"), state("rail_restored")
    assert hits(rail) == hits(restored) == {1: 16000, 2: 270, 3: 14400}
    assert rail["cells"][4]["activePlan"] == 1
    assert rail["powerMeter"] == restored["powerMeter"]
    assert rail["defense"] == restored["defense"]
    assert rail["defense"]["rail"] == [0, 0, 1, 0, 0]
    assert state("fallback")["defense"]["rail"] == [0, 1, 0, 0, 0]
    assert rail["powerMeter"]["direct"] == {"railgun": 1.8}
    assert rail["cells"][4]["clock"] == restored["cells"][4]["clock"]
    effect = rail["artilleryEffects"]["WorkshopRailImpact"]
    assert effect["count"] == 1 and effect["quads"] >= 10 and effect["height"] > 300, effect
    assert hits(state("fallback")) == {1: 6400}
    stack = state("stack")
    marshal = stack["nativeZombiesByID"]["3"]
    assert 0 <= marshal["hp"] <= 4800 and not marshal["banner"] and marshal["order"] == 3
    assert all(stack["cells"][i]["clock"] > 33 for i in (4, 21))
    assert all(stack["cells"][i]["clock"] == 0 for i in (22, 23))
    assert stack["powerMeter"]["direct"] == {"railgun": 3.6}
    assert stack["defense"]["rail"] == [0, 0, 2, 0, 0]
    assert stack["powerMeter"]["peakPulse"] == 3.6 and stack["power"]["recentBalance"] == -3.6
    limited, blocked, rebuilt = (state(name) for name in ("limited", "blocked", "rebuilt"))
    assert limited["energy"] == blocked["energy"] == rebuilt["energy"]
    assert limited["cells"] == blocked["cells"]
    assert rebuilt["cells"][26]["clock"] == limited["cells"][21]["clock"]
    for kind, cap in (("railgun", 4), ("shock_mortar", 3)):
        assert sum(c["type"] == kind for c in rebuilt["cells"]) == cap
    orders = state("orders")
    assert not orders["powerMeter"]["direct"] and not any(orders["defense"]["rail"])
    assert orders["nativeZombiesByID"]["3"]["orders"] > 0 and len(orders["nativeZombies"]) > 3

    before, blast, settled = (state(name) for name in ("before_mortar", "mortar", "settled"))
    assert hits(before) == dict.fromkeys(range(1, 11), 270)
    assert not any(before["defense"]["mortar"])
    assert blast["defense"]["mortar"] == settled["defense"]["mortar"] == [0, 0, 1, 0, 0]
    outside = {1: 270, 2: 270, 3: 270}
    assert hits(blast) == outside | dict.fromkeys(range(4, 12), 0)
    assert hits(settled) == outside and settled["powerMeter"]["direct"] == {"shock_mortar": 1.25}
    effect = blast["artilleryEffects"]["WorkshopMortarBurst"]
    assert effect["count"] == 3 and effect["quads"] >= 30 and effect["width"] > 110, effect
    assert settled["artilleryEffects"]["WorkshopMortarBurst"]["count"] == 0
    assert hits(state("crowd")) == {1: 270, 2: 270} | dict.fromkeys(range(3, 103), 0)

    planted, one, restored = (state(name, "parallel_planting") for name in ("planted", "one_ready", "roundtrip"))
    assert set(planted["nativePlantsByCell"]) == {"0_5", "1_5", "3_5"}
    assert 24 < planted["plantCooldowns"]["wallnut"] <= 25
    assert planted["powerMeter"]["direct"] == {"replanter": .4}
    assert set(one["nativePlantsByCell"]) == {"3_5"} and not one["plantCooldowns"]
    assert set(restored["nativePlantsByCell"]) == {"3_5", "2_4"}
    assert isclose(restored["powerMeter"]["direct"]["replanter"], .6)
    for i in (2, 4):
        assert 24 < planted["cells"][i]["plantCooldowns"]["wallnut"] <= 25
        assert one["cells"][i]["plantCooldowns"] == restored["cells"][i]["plantCooldowns"]

    latest = read("east_wing", "workshop")
    cells = latest["state"]["cells"]
    assert latest["schemaVersion"] == 23 and len(cells) == 800
    assert cells[19]["reactor"]["pumps"] == [401, -1] and cells[401]["powerSource"] == 40
    assert cells[380]["inputs"] == [799, -1] and cells[799]["type"] == "switch"
    for tag in ("normal", "heavy", "plain"):
        w = state(tag, "fire_peas")
        z = w["nativeZombiesByID"]["1"]
        assert z["chilled"] and z["frozenSeconds"] > 0
        assert (w["fireImpactQuads"] > 0) == (tag != "plain")
        assert w["hasPeaHitParticles"] == (tag == "plain")
    print("工坊验证通过，已核对接线演示隔离、电路优先级、命中和扣电、补种并发、厂区东扩与火豆冰冻。")


if __name__ == "__main__":
    if "--generate" in sys.argv:
        fire_control()
        replant_parallel()
        east_wing()
        fire_peas()
    else:
        verify()
