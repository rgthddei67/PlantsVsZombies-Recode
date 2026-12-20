"""用真实按钮和隔离快照验证工坊区域施工、玩家图纸、前线电路与改装。"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "build/clang-release/autotest"


class Run:
    def __init__(self, feature, wave=25, blueprints=()):
        self.name = "smoke_workshop_" + feature
        self.commands = []
        self.op("wait_frames", value=80)
        self.op("click", target="main_menu_workshop", hold_frames=5)
        self.op("wait_value", path="scene", equals="WorkshopScene", timeout=6)
        self.check("resourcesReady", True)
        self.save("starter")
        stage = [("/state/completedWaves", wave), ("/guideSeenWave", wave),
                 ("/state/energy", 74659), ("/battle/plants", [])]
        self.load("starter", stage + [(f"/state/commissions/blueprints/{b}", True) for b in blueprints])
        self.act("practice_close")
        self.close_guides()
        self.save("planning")

    def op(self, cmd, **values):
        self.commands.append(dict(op=cmd, **values))

    def act(self, action, index=-1, value=0, **values):
        self.op("workshop", action=action, index=index, value=value, **values)

    def plant(self, key, row, col, success=True):
        self.act("plant", row, col, type=key, expectedSuccess=success)

    def build(self, machine, index, row=0):
        self.act("build", index, type=machine)
        if row:
            self.act("route0", index, row)

    def check(self, path, value, wait=False):
        self.op("wait_value" if wait else "assert_state", path="workshop." + path, equals=value)

    def bounds(self, path, minimum, maximum):
        self.op("assert_state", path="workshop." + path, atLeast=minimum, atMost=maximum)

    def click(self, control):
        self.op("click", target="workshop_control", control=control, hold_frames=4)
        self.op("wait_frames", value=4)

    def cell(self, row, col):
        self.op("click", target="workshop_cell", row=row, column=col, hold_frames=4)
        self.op("wait_frames", value=4)

    def point(self, x, y):
        self.op("click", x=x, y=y, hold_frames=4)
        self.op("wait_frames", value=4)

    def front(self, row, col, shell=False):
        self.point(282+80*col+(33 if shell else 0), 138+100*row)

    def bind(self, machine, row, col, shell=False):
        self.act("view_factory")
        self.act("config_open", machine)
        self.click("cfg_bind")
        self.check("bindingMachine", machine)
        self.front(row, col, shell)
        self.check("configMachine", machine)
        self.check(f"cells.{machine}.field.column", col)
        self.check(f"cells.{machine}.field.shell", shell)
        self.click("cfg_close")

    def manual(self, machine, capture=""):
        self.act("view_factory")
        self.act("config_open", machine)
        self.click("cfg_activate")
        if capture:
            self.shot(capture)
        self.click("cfg_close")

    def mod(self, row, col, branch, shell=False, capture=""):
        self.act("view_front")
        self.front(row, col, shell)
        self.click("retrofit")
        self.click("desk_"+branch)
        self.check(("nativePumpkinsByCell" if shell else "nativePlantsByCell")
                   + f".{row}_{col}.retrofit", 1 if branch == "passive" else 2)
        if capture:
            self.shot(capture)
        self.click("desk_close")

    def spawn(self, row, x=900, kind="ZOMBIE_NORMAL"):
        self.op("spawn_zombie", type=kind, row=row, x=x, stationary=True)

    def save(self, name):
        self.op("workshop_snapshot", action="save", name=name)

    def load(self, name, changes=()):
        self.op("workshop_snapshot", action="load", name=name,
                patch=[dict(op="replace" if path.rsplit("/", 1)[-1].isdigit() else "add", path=path, value=value)
                       for path, value in changes])
        self.op("wait_frames", value=4)

    def dump(self, name):
        self.op("dump_state", name=name+".json")

    def shot(self, name):
        self.op("screenshot", name=name+".png")

    def close_guides(self):
        for _ in range(10):
            self.act("guide_close")
            self.op("wait_frames", value=3)
        self.check("modalOpen", False)

    def esc(self):
        self.op("key", name="escape")
        self.op("wait_frames", value=4)

    def write(self):
        self.op("quit")
        path = ROOT / "generated" / (self.name + ".json")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(dict(name=self.name, commands=self.commands), indent=2), encoding="utf-8")


def construction():
    t = Run("construction", wave=64)
    t.act("view_factory")
    t.build("solar", 1)
    t.shot("factory")
    t.click("construction")
    t.check("deskOpen", True)
    t.check("quote.count", 3)
    t.check("quote.cost", 450)
    t.shot("all")
    t.check("effectivePaused", True)
    t.dump("desk_speaking")
    t.op("wait_frames", value=6)
    t.dump("desk_later")
    t.shot("speaking")
    t.check("deskDaveTrack", "anim_idle", True)
    t.dump("desk_idle")
    t.shot("idle")
    t.click("desk_single")
    t.check("quote.cost", 150)
    t.click("desk_upgrade")
    t.check("cells.1.level", 2)
    t.check("quote.cost", 300)
    t.click("desk_unfinished")
    t.check("unfinished.visible", [0, 1, 20])
    t.check("effectivePaused", True)
    t.esc()
    t.check("quote.cost", 300)
    t.click("desk_max")
    t.click("desk_upgrade")
    t.check("energy", 74159)
    t.check("cells.0.level", 3)
    t.check("quote.count", 0)
    t.shot("done")
    t.click("desk_unfinished")
    t.check("unfinished.visible", [])
    t.shot("maxed")
    t.click("desk_back")
    t.click("desk_region")
    t.cell(0, 0)
    t.cell(0, 1)
    t.check("areaFirst", 0)
    t.check("areaLast", 1)
    t.click("desk_region")
    t.op("touch", events=[dict(action="down", x=76, y=216)])
    t.op("touch", events=[dict(action="move", x=156, y=296)])
    t.op("wait_frames", value=3)
    t.shot("drag")
    t.op("touch", events=[dict(action="up", x=156, y=296)])
    t.op("wait_frames", value=4)
    t.check("areaFirst", 0)
    t.check("areaLast", 21)
    t.click("desk_region")
    t.cell(0, 0)
    t.cell(0, 1)
    t.click("desk_off")
    t.check("cells.0.manual", False)
    t.check("cells.20.manual", True)
    t.click("desk_on")
    t.click("desk_store")
    t.click("desk_slot_2")
    t.check("layoutSlots.2.width", 2)
    t.click("desk_store")
    t.op("fail_next_player_save")
    t.click("desk_slot_0")
    t.check("deskNotice", "玩家存档写入失败，原方案已保留。")
    t.click("desk_back")
    t.op("workshop_layout_history", action="save")
    t.click("desk_library")
    t.shot("library")
    t.click("desk_slot_2")
    t.op("move_mouse", x=396, y=296, hold_frames=4)
    t.shot("preview")
    t.cell(1, 4)
    t.cell(2, 4)
    t.check("energy", 73359)
    t.check("cells.24.level", 3)
    t.check("cells.45.level", 3)
    t.click("inspect")
    t.click("construction")
    t.click("desk_region")
    t.cell(1, 4)
    t.cell(2, 5)
    t.click("desk_remove")
    t.shot("remove")
    t.click("desk_back")
    t.check("cells.24.type", "solar")
    t.click("desk_remove")
    t.click("desk_scrap")
    t.check("cells.24.type", "empty")
    t.build("grower", 6)
    t.click("construction")
    t.click("desk_box")
    t.cell(2, 0)
    t.check("cells.6.powerSource", 40)
    t.act("reset")
    t.check("layoutSlots.2.parts.0.level", 3)
    t.op("workshop_layout_history", action="clear")
    t.check("layoutSlots", [])
    t.op("workshop_layout_history", action="load")
    t.check("layoutSlots.2.parts.0.level", 3)
    t.click("construction")
    t.click("desk_unfinished")
    t.check("unfinished.visible", [0, 20])
    t.shot("wave_locked")
    t.click("desk_back")
    t.click("desk_library")
    t.shot("locked_library")
    t.click("desk_slot_2")
    t.cell(1, 4)
    t.check("cells.24.type", "empty")
    t.check("energy", 600)
    t.shot("locked")
    t.esc()
    t.load("planning")
    t.close_guides()
    t.act("view_factory")
    t.op("key", name="g")
    t.op("wait_frames", value=4)
    t.check("deskOpen", True)
    t.check("effectivePaused", True)
    t.click("desk_library")
    t.click("desk_slot_2")
    t.cell(1, 4)
    t.check("cells.24.level", 3)
    t.check("cells.25.level", 3)
    t.check("energy", 74259)
    t.click("inspect")
    t.check("effectivePaused", False)
    t.load("planning", [("/state/energy", 100)])
    t.close_guides()
    t.act("view_factory")
    t.click("construction")
    t.shot("short")
    t.click("desk_upgrade")
    t.check("energy", 100)
    t.check("cells.0.level", 1)
    t.click("desk_close")
    # 同一选区混入满级机器和运输带。检查翻页、范围、报价偏好和远处机器定位，查看全程不施工。
    t.load("planning")
    t.act("view_factory")
    for index, key in enumerate(("store", "grower", "cooler", "spore_grower", "melon_grower", "belt", "grower"), 1):
        t.build(key, index)
    t.build("repair_assembler", 189)
    for index in (1, 2, 2):
        t.act("upgrade_machine", index)
    t.save("mixed")
    t.load("mixed", [("/state/energy", 55)])
    t.act("view_factory")
    t.save("before_list")
    t.click("construction")
    t.click("desk_region")
    t.cell(0, 1)
    t.cell(0, 3)
    t.click("desk_single")
    t.check("quote.cost", 180)
    t.click("desk_unfinished")
    t.check("unfinished.visible", [1, 3])
    t.shot("area_list")
    t.click("desk_back")
    t.check("quote.cost", 180)
    t.check("areaFirst", 1)
    t.check("areaLast", 3)
    t.click("desk_all")
    t.click("desk_unfinished")
    t.check("unfinished.count", 8)
    t.check("unfinished.visible", [0, 1, 3, 4, 5, 7])
    t.shot("unfinished")
    t.click("desk_next")
    t.check("unfinished.visible", [20, 189])
    t.click("desk_prev")
    t.check("unfinished.page", 0)
    t.click("desk_next")
    t.check("unfinished.page", 1)
    t.shot("last_page")
    t.click("desk_locate_1")
    t.check("deskOpen", False)
    t.check("selected", 189)
    t.check("selectedVisible", True)
    t.shot("located")
    t.save("after_list")
    t.act("fit")
    t.load("planning", [("/state/lanes/2/extraAmmo/1", 19)])
    t.act("view_factory")
    t.build("store", 4)
    t.save("with_store")
    t.load("with_store", [("/state/cells/4/stock", 50)])
    t.act("view_factory")
    t.click("quota_2")
    t.shot("quota")
    t.click("quota_return")
    t.shot("return")
    t.click("desk_ammo_3")
    t.cell(0, 4)
    t.check("lanes.2.extraAmmo.1", 9)
    t.check("cells.4.extraStock.1", 10)
    t.save("returned")
    t.load("returned")
    t.check("lanes.2.extraAmmo.1", 9)
    t.dump("end")
    # 把接单前已配送的整批豌豆退回再回填。中间重新加载，不能靠退出抹掉来源。
    t.load("planning", [("/state/completedWaves", 1), ("/state/lanes/0/ammo", 45),
                        ("/state/delivered", 45), ("/state/produced", 45),
                        ("/state/commissions/offers/1/goal", 1), ("/state/commissions/offers/1/target", 45)])
    t.act("view_factory")
    t.close_guides()
    t.build("store", 4)
    t.build("feeder", 5)
    t.act("commission_accept", 1)
    t.click("quota_0")
    t.click("quota_return")
    t.click("desk_ammo_0")
    t.cell(0, 4)
    t.save("old_stock")
    t.load("old_stock", [("/selectedTimeScale", 3)])
    t.act("start")
    t.act("view_factory")
    t.click("construction")
    t.check("effectivePaused", True)
    t.check("selectedTimeScale", 3)
    t.save("paused_start")
    t.dump("avatar_start")
    t.op("wait_frames", value=60)
    t.check("effectivePaused", True)
    t.save("paused_end")
    t.dump("avatar_end")
    t.click("desk_close")
    t.check("effectivePaused", False)
    t.check("selectedTimeScale", 3)
    t.op("wait_seconds", value=12, timeout=22)
    t.act("pause")
    t.check("lanes.0.ammo", 45)
    t.check("delivered", 45)
    t.save("refilled")
    t.write()


def handoff():
    """同一场收波，验证留场护卫的限伤余时和两种南瓜头的读档首帧。"""
    t = Run("handoff", wave=56, blueprints=[8])
    t.plant("pumpkin", 2, 2)
    t.plant("pumpkin", 2, 4)
    t.mod(2, 4, "wired", True)
    t.save("fresh")
    t.load("fresh", [("/battle/plants/0/health", 1000), ("/battle/plants/1/health", 1000)])
    t.act("view_front")

    def shells(name):
        for col, branch in ((2, 0), (4, 2)):
            t.check(f"nativePumpkinsByCell.2_{col}.retrofit", branch)
            t.check(f"nativePumpkinsByCell.2_{col}.hp", 1000)
            t.check(f"nativePumpkinsByCell.2_{col}.damageStage", 2)
        t.shot(name)

    def hit(name):
        t.op("damage_zombie", type="ZOMBIE_PRESSURE_GUARD", row=3, index=0, damage=1000)
        t.save(name)

    shells("first_load")
    t.act("start")
    t.act("pause")
    t.spawn(3, 900, "ZOMBIE_PRESSURE_GUARD")
    # 受击后直接收波，避免提前读档清掉本应由波次切换结束的范围提示。
    t.save("tail")
    t.load("tail", [("/state/remainingSpawns", 0), ("/state/spawned", 0),
                    ("/state/assaultTypes", []), ("/state/tailRemaining", .04)])
    hit("hit")
    t.check("nativeZombies.0.pressureRangeVisible", True)
    t.shot("strike")
    t.act("pause")
    t.check("phaseName", "planning", True)
    t.check("nativeZombies.0.pressureRangeVisible", False)
    t.save("settled")
    shells("before")
    t.op("wait_frames", value=97)
    t.check("nativeZombies.0.pressureRangeVisible", False)
    t.save("waited")
    # 不读档直接开波，原击的 0.18 秒尚未耗尽，也不能重新亮框。
    t.act("start")
    t.act("pause")
    t.check("nativeZombies.0.pressureRangeVisible", False)
    t.shot("next_wave")
    t.load("waited")
    t.act("pause")
    t.act("save")
    t.act("reload")
    t.op("wait_frames", value=5)
    t.check("phaseName", "planning")
    shells("after")
    t.save("reloaded")
    t.act("start")
    t.act("pause")
    hit("immediate")
    t.check("nativeZombies.0.pressureRangeVisible", True)
    t.load("immediate")
    t.check("nativeZombies.0.pressureRangeVisible", False)
    t.save("active_reload")
    t.act("pause")
    t.op("wait_seconds", value=1.1)
    t.act("pause")
    hit("expired")
    t.write()


def field_devices():
    t = Run("field_devices", blueprints=[8])
    t.act("view_factory")
    for i, key in enumerate(("overdrive", "overdrive", "health_probe", "vacancy",
                             "fire_watch", "charge_probe", "proximity", "heavy_probe"), start=1):
        t.build(key, i)
    for i, key in enumerate(("field_repair", "cryo_station", "barrier", "controller", "replanter"), start=21):
        t.build(key, i)
        if i <= 23:
            t.act("route0", i, 0)
    t.shot("devices")
    t.click("help")
    t.check("guideTopic", 53)
    t.act("guide_close")
    t.click("catalog")
    t.click("catalog_probes")
    t.shot("probes")
    t.click("machine_guide_33")
    t.check("guideTopic", 53)
    t.act("guide_close")
    t.click("catalog_support")
    t.shot("support")
    t.click("machine_guide_44")
    t.check("guideTopic", 64)
    t.act("guide_close")
    t.click("catalog_close")
    for topic in range(53, 65):
        t.act("guide", topic)
        t.check("guideTopic", topic)
        t.shot(f"guide_{topic}")
        t.act("guide_close")
    t.plant("pea", 0, 2)
    t.plant("pumpkin", 0, 2)
    t.bind(3, 0, 2, shell=True)
    t.act("config_open", 3)
    t.click("cfg_setting3")
    t.check("cells.3.setting", 45)
    t.shot("health")
    t.click("cfg_species")
    t.shot("species")
    t.click("cfg_close")
    t.bind(3, 0, 2, shell=True)
    t.act("config_open", 4)
    t.click("cfg_layer")
    t.click("cfg_close")
    t.act("setting", 6, 80)
    t.click("wire_a_tool")
    t.cell(0, 8)
    t.cell(0, 1)
    t.check("cells.1.inputs.0", 8)
    t.click("inspect")
    t.act("wire_a", 2, 8)
    t.act("wire_a", 21, 3)
    t.save("layout")
    t.load("layout", [("/battle/plants/1/health", 1200), ("/state/lanes/0/extraAmmo/3", 2)])
    t.act("start")
    t.spawn(0, 670, "ZOMBIE_GARGANTUAR")
    t.check("nativePumpkinsByCell.0_2.hp", 2200, True)
    t.check("cells.8.signal", True, True)
    t.check("cells.6.signal", True, True)
    t.act("pause")
    for i in (4, 5, 6, 7, 8):
        t.check(f"cells.{i}.signal", True)
    t.bounds("overdrive.0", 3, 6)
    t.bounds("nativePlantsByCell.0_2.attackMultiplier", 1.59, 1.61)
    t.bounds("cells.1.clock", 17, 20)
    t.check("cells.2.clock", 0)
    t.bounds("cells.21.clock", 12, 15)
    t.check("lanes.0.extraAmmo.3", 1)
    t.bounds("storedKwh", .34, .36)
    t.dump("after_automatic")
    t.act("view_factory")
    t.shot("clocks")
    t.manual(1, "cooling")
    t.bounds("storedKwh", .34, .36)
    t.manual(22, "low_power")
    t.check("cells.22.clock", 0)
    t.save("running")
    t.load("running")
    t.bounds("cells.1.clock", 17, 20)
    t.check("cells.2.clock", 0)
    t.bounds("storedKwh", .34, .36)
    t.dump("loaded")
    # 暂停时手动提前刷新同路超频。持续高信号则由第二台在第一台效果到期后接力。
    t.manual(2, "independent")
    t.check("cells.2.clock", 20)
    t.bounds("storedKwh", 0, .001)
    t.load("running", [("/state/overdrive/0", .4)])
    t.act("pause")
    t.op("wait_seconds", value=.85)
    t.act("pause")
    t.bounds("cells.1.clock", 15, 19.5)
    t.bounds("cells.2.clock", 18, 20)
    t.bounds("overdrive.0", 4, 6)
    t.bounds("storedKwh", 0, .001)
    # 两路同时抢修，各扣一包和一次储电。第三台没包可用，不进入冷却。
    t.load("planning")
    t.build("switch", 4)
    for i in range(1, 4):
        t.plant("pumpkin", i-1, 2)
        t.build("field_repair", i, i-1)
        t.act("wire_a", i, 4)
    t.save("repairs")
    t.load("repairs", [(f"/battle/plants/{row}/health", 1200) for row in range(3)]
           + [(f"/state/lanes/{row}/extraAmmo/3", 1) for row in range(2)])
    t.act("start")
    t.act("pause")
    t.check("nativePumpkinsByCell.0_2.hp", 2200, True)
    t.act("pause")
    for row in (0, 1):
        t.check(f"nativePumpkinsByCell.{row}_2.hp", 2200)
        t.check(f"lanes.{row}.extraAmmo.3", 0)
        t.bounds(f"cells.{row+1}.clock", 13, 15)
    t.check("nativePumpkinsByCell.2_2.hp", 1200)
    t.check("cells.3.clock", 0)
    t.bounds("storedKwh", .39, .41)
    t.dump("repaired")
    # 手动支援只结算有目标的一次。只布置一个外壳，与普通僵尸接触验证整路防护。
    t.load("planning")
    t.plant("pumpkin", 0, 3)
    t.build("barrier", 1)
    t.build("cryo_station", 2)
    t.act("start")
    t.op("spawn_zombie", type="ZOMBIE_NORMAL", row=0, x=540)
    t.check("paused", True)
    t.manual(1, "manual")
    t.check("barrier.0", 5)
    t.act("view_front")
    t.act("pause")
    t.check("hasEatingZombie", True, True)
    t.op("wait_seconds", value=1)
    t.act("pause")
    t.check("nativePumpkinsByCell.0_3.hp", 4000)
    t.shot("shield")
    t.load("planning")
    t.build("cryo_station", 1)
    t.act("start")
    t.spawn(0)
    t.check("paused", True)
    t.manual(1, "cryo")
    t.check("cells.1.clock", 32)
    t.bounds("nativeZombies.0.frozenSeconds", 2.98, 3.01)
    t.act("view_front")
    t.shot("frozen")
    t.load("starter", [("/state/completedWaves", 15), ("/guideSeenWave", 15)])
    t.close_guides()
    t.act("view_factory")
    t.click("catalog")
    t.click("catalog_support")
    t.shot("early_support")
    t.write()


def replant():
    t = Run("replant", blueprints=[7, 8])
    t.plant("melon", 2, 3)
    t.plant("wintermelon", 2, 3)
    t.act("view_front")
    t.front(2, 3)
    t.click("upgrade")
    t.mod(2, 3, "passive", capture="melon")
    t.plant("deep_wintermelon", 2, 3)
    t.check("nativePlantsByCell.2_3.retrofit", 1)
    t.check("nativePlantsByCell.2_3.level", 2)
    t.build("vacancy", 1)
    t.build("replanter", 2)
    t.bind(1, 2, 3)
    t.bind(2, 2, 3)
    t.act("wire_a", 2, 1)
    t.save("trained")
    t.act("remove_plant", 2, 3, type="deep_wintermelon")
    t.check("cells.2.field.disarmed", True)
    t.act("start")
    t.check("cells.1.signal", True, True)
    t.op("wait_seconds", value=.5)
    t.act("pause")
    t.check("cells.2.clock", 0)
    t.check("cells.2.field.disarmed", True)
    t.dump("shoveled")
    # 锁阵委托通过真实接单路径生效；报警可亮灯，不能付费补种或进入支援冷却。
    offer = dict(challenge=18, difficulty=2, goal=5, target=1, progress=0, timeLimit=0,
                 remaining=0, status=0, targetWave=0, trait=9, blueprint=9, legacy=False, sunReward=7200)
    t.load("trained", [("/battle/plants", [])] + [("/state/commissions/offers/4/"+k, v) for k,v in offer.items()])
    t.act("commission_accept", 4)
    t.act("start")
    t.check("challenge.lockFormation", True)
    t.act("pause")
    t.check("cells.1.signal", True, True)
    t.op("wait_seconds", value=.5)
    t.act("pause")
    t.check("cells.2.clock", 0)
    t.check("cells.2.field.pending", False)
    t.check("storedKwh", 1)
    # 用隔离快照移走目标模拟阵亡。保留同层委托，逐级重建期间反复读档。
    t.load("trained", [("/battle/plants", []), ("/state/energy", 1250)])
    t.plant("pumpkin", 2, 3)
    t.act("start")
    t.act("pause")
    t.check("cells.2.field.pending", True, True)
    t.check("cells.1.signal", False, True)
    t.act("pause")
    t.check("nativePlantsByCell.2_3.type", 39)
    t.check("nativePlantsByCell.2_3.level", 1)
    t.check("nativePumpkinsByCell.2_3.hp", 4000)
    t.bounds("storedKwh", .79, .81)
    t.save("step1")
    t.load("step1", [("/state/cells/2/clock", .2), ("/state/cells/2/plantCooldowns/wintermelon", 1.7)])
    t.check("cells.2.field.pending", True)
    t.act("pause")
    t.op("wait_seconds", value=.6)
    t.check("nativePlantsByCell.2_3.type", 39)
    t.check("nativePlantsByCell.2_3.type", 44, True)
    t.act("pause")
    t.bounds("storedKwh", .59, .61)
    t.save("step2")
    t.load("step2", [("/state/cells/2/clock", .1)])
    t.act("pause")
    t.check("nativePlantsByCell.2_3.type", 83, True)
    t.act("pause")
    t.check("cells.2.field.pending", False)
    t.check("nativePlantsByCell.2_3.retrofit", 0)
    t.check("nativePlantsByCell.2_3.level", 1)
    t.bounds("storedKwh", .39, .41)
    t.bounds("energy", 150, 180)
    t.shot("restored")
    t.load("step1")
    t.act("remove_plant", 2, 3, type="melon")
    t.check("cells.2.field.pending", False)
    t.check("cells.2.field.disarmed", True)
    t.save("interrupted")
    t.load("interrupted")
    t.check("cells.2.field.disarmed", True)
    t.write()


def retrofit():
    t = Run("retrofit", blueprints=[1, 3, 8])
    t.act("view_front")
    t.plant("pea", 0, 2)
    t.plant("heavy_gatling", 0, 2)
    t.plant("pumpkin", 0, 2)
    t.plant("ice_nut", 1, 3)
    t.plant("rapid_magnet", 2, 4)
    t.plant("melon", 3, 1)
    t.plant("wintermelon", 3, 1)
    t.save("stock")
    t.dump("before")
    targets = [(0, 2, False, "gatling"), (0, 2, True, "pumpkin"), (1, 3, False, "nut"),
               (2, 4, False, "magnet"), (3, 1, False, "melon")]
    for row, col, shell, name in targets:
        t.mod(row, col, "passive", shell, name)
        if name == "nut":
            t.shot("nut_controls")
    t.check("nativePumpkinsByCell.0_2.maxHp", 6000)
    t.dump("passive")
    t.save("passive_save")
    t.load("passive_save")
    t.check("nativePumpkinsByCell.0_2.maxHp", 6000)
    for row, col, shell, name in targets:
        t.mod(row, col, "wired", shell)
    t.dump("wired")
    t.check("nativePumpkinsByCell.0_2.maxHp", 4000)
    t.check("nativePumpkinsByCell.0_2.hp", 4000)
    for i, (row, col, shell, name) in enumerate(targets, 1):
        t.build("controller", i)
        t.bind(i, row, col, shell)
        t.check(f"cells.{i}.field.bound", True)
    t.build("proximity", 6)
    for i in (1, 2, 5):
        t.act("wire_a", i, 6)
    t.save("controllers")
    t.act("start")
    t.spawn(0, 682)
    t.spawn(3)
    t.check("cells.6.signal", True, True)
    t.bounds("nativePumpkinsByCell.0_2.controlRemaining", 1, 5)
    t.act("pause")
    t.bounds("nativePlantsByCell.0_2.attackMultiplier", 1.49, 1.51)
    t.bounds("nativePlantsByCell.3_1.controlRemaining", 1, 5)
    t.bounds("storedKwh", .54, .56)
    t.shot("live")
    t.manual(2, "controller")
    t.bounds("storedKwh", .54, .56)
    t.save("active")
    t.load("active", [("/state/lanes/3/extraAmmo/2", 10)])
    t.bounds("nativePlantsByCell.0_2.attackMultiplier", 1.49, 1.51)
    t.bounds("nativePumpkinsByCell.0_2.controlCooldown", 10, 15)
    t.act("pause")
    t.check("nativeBullets.0.deepFreeze", True, True)
    t.act("pause")
    t.check("nativePlantsByCell.3_1.controlRemaining", 0)
    t.save("cold")
    t.load("cold")
    t.check("nativeBullets.0.deepFreeze", True)
    t.dump("cold_loaded")
    # 电控强磁菇在同一拍面对三只铁桶，控制器应当一次全部吸掉。
    t.load("controllers")
    t.act("start")
    for x in (655, 695, 728):
        t.spawn(2, x, "ZOMBIE_BUCKET")
    t.manual(4)
    for i in range(3):
        t.check(f"nativeZombies.{i}.helmetHp", 0)
    t.bounds("storedKwh", .84, .86)
    t.act("view_front")
    t.act("pause")
    t.op("wait_seconds", value=.15)
    t.act("pause")
    t.shot("triple")
    t.dump("magnet_active")
    t.save("metal")
    t.load("metal")
    t.dump("magnet_loaded")
    t.act("view_front")
    t.shot("triple_saved")
    t.load("passive_save", [("/state/lanes/0/ammo", 8), ("/state/lanes/3/extraAmmo/2", 12)])
    t.act("start")
    t.spawn(0, 874, "ZOMBIE_BUCKET")
    t.spawn(3, 933, "ZOMBIE_BUCKET")
    for x in (655, 695, 728):
        t.spawn(2, x, "ZOMBIE_BUCKET")
    t.act("pause")
    t.check("nativeBullets.0.enhanced", True, True)
    t.act("pause")
    t.check("nativeBullets.0.enhanced", True)
    t.dump("passive_impact")
    t.save("midair")
    t.load("midair")
    t.check("nativeBullets.0.enhanced", True)
    t.dump("midair_loaded")
    t.load("planning")
    t.plant("ice_nut", 2, 2)
    t.mod(2, 2, "wired")
    t.build("controller", 1)
    t.bind(1, 2, 2)
    t.save("guard")
    t.load("guard", [("/battle/plants/0/health", 500)])
    t.act("start")
    t.manual(1)
    t.check("nativePlantsByCell.2_2.hp", 2000)
    t.check("lanes.2.extraAmmo.3", 0)
    t.bounds("storedKwh", .84, .86)
    t.write()


def retrofit_impacts():
    t = Run("retrofit_impacts", blueprints=[1, 4])
    t.plant("melon", 1, 2)
    t.plant("wintermelon", 1, 2)
    t.save("cold_stock")
    # 同一组相邻路线靶子做成对对照，比较范围内实际中招的数量。
    for wide in (False, True):
        t.load("cold_stock", [("/state/lanes/1/extraAmmo/2", 1)])
        if wide:
            t.mod(1, 2, "passive")
        t.act("start")
        t.spawn(1, 840, "ZOMBIE_BUCKET")
        for offset in range(-120, 121, 30):
            t.spawn(2, 840+offset, "ZOMBIE_BUCKET")
        if wide:
            t.act("pause")
        t.check("hasChilledZombie", True, True)
        t.act("pause")
        t.dump("wide" if wide else "normal")
    # 同一飞行物已穿过两只时存读档，随后必须继续击中第三只。
    t.load("planning")
    t.plant("pea", 1, 1)
    t.plant("heavy_gatling", 1, 1)
    t.mod(1, 1, "passive")
    t.save("heavy")
    t.load("heavy", [("/state/lanes/1/ammo", 4)])
    t.act("start")
    for x in (605, 740, 944):
        t.spawn(1, x, "ZOMBIE_BUCKET")
    t.act("pause")
    t.check("nativeBullets.0.hitIDs", [1, 2], True)
    t.act("pause")
    t.dump("pierced")
    t.save("penetrating")
    t.load("penetrating")
    t.dump("pierced_again")
    t.act("pause")
    t.check("nativeBulletCount", 0, True)
    t.act("pause")
    t.dump("impacts")
    # 三线射手从中路预留整轮，实际命中的上下两路也有火力覆盖。
    t.load("planning")
    t.plant("heavy_threepeater", 1, 1)
    t.build("fire_watch", 1)
    t.act("setting", 1, 2)
    t.save("triple")
    t.load("triple", [("/state/lanes/1/ammo", 50)])
    t.act("start")
    t.spawn(0, 926, "ZOMBIE_BUCKET")
    t.act("pause")
    t.op("wait_seconds", value=4)
    t.act("pause")
    t.dump("crossfire")
    t.check("cells.1.signal", False)
    t.bounds("quiet.0", 0, 1.99)
    t.write()


def verify():
    def out(tag):
        return ROOT / "out" / ("smoke_workshop_" + tag)

    def data(tag, name):
        return json.loads((out(tag) / (name + ".json")).read_text(encoding="utf-8-sig"))

    def workshop(tag, name):
        return data(tag, name)["workshop"]

    shots = {
        "construction": ["all", "speaking", "idle", "done", "drag", "library", "locked_library", "preview", "locked", "short", "remove", "quota", "return",
                         "maxed", "wave_locked", "area_list", "unfinished", "last_page", "located"],
        "handoff": ["first_load", "strike", "before", "next_wave", "after"],
        "field_devices": ["probes", "support", "early_support", "health", "clocks", "cooling", "independent", "low_power", "shield", "frozen"]
                         + [f"guide_{topic}" for topic in range(53, 65)],
        "replant": ["melon", "restored"],
        "retrofit": ["pumpkin", "gatling", "melon", "nut", "magnet", "live", "triple", "triple_saved"],
        "retrofit_impacts": [],
    }
    for tag, images in shots.items():
        assert data(tag, "status")["status"] == "passed", tag
        assert all((out(tag) / (image+".png")).stat().st_size for image in images)
        assert "script finished OK" in (out(tag) / "run.log").read_text(encoding="utf-8-sig")

    schemes = data("construction", "layout-history")["workshopLayouts"]
    assert data("construction", "before_list") == data("construction", "after_list")
    assert schemes == workshop("construction", "end")["layoutSlots"]
    assert schemes[:2] == [None, None]
    parts = schemes[2]["parts"]
    assert [part["level"] for part in parts] == [3, 3]
    assert all(not {"stock", "returnedStock", "clock", "signal", "paidCost", "pending", "processing"} & set(p) for p in parts)
    desk = [workshop("construction", "desk_" + phase) for phase in ("speaking", "later", "idle")]
    assert all(d["effectivePaused"] and d["energy"] == desk[0]["energy"] for d in desk)
    assert desk[0]["deskDaveTrack"] == "anim_smalltalk" and desk[-1]["deskDaveTrack"] == "anim_idle"
    assert desk[0]["deskDaveFrame"] != desk[1]["deskDaveFrame"]
    start, end = (data("construction", "paused_" + phase) for phase in ("start", "end"))
    assert start["state"] == end["state"] and start["battle"]["boardFrame"] == end["battle"]["boardFrame"]
    assert workshop("construction", "avatar_start")["deskDaveFrame"] != workshop("construction", "avatar_end")["deskDaveFrame"]
    old, refilled = (data("construction", name)["state"] for name in ("old_stock", "refilled"))
    assert old["cells"][4]["returnedStock"][0] == refilled["cells"][5]["transferredItems"][0] == 45
    assert old["commissions"]["active"][0]["progress"] == refilled["commissions"]["active"][0]["progress"] == 0
    assert refilled["produced"] == refilled["delivered"] == refilled["lanes"][0]["ammo"] == 45

    shells = {p["column"]: p for p in data("handoff", "reloaded")["battle"]["plants"] if p["row"] == 2}
    assert "extraData" not in shells[2] and shells[4]["extraData"]["retrofit"]["branch"] == 2

    guard_id, = (z["id"] for z in data("handoff", "hit")["battle"]["zombies"] if "pressureWindow" in z.get("extraData", {}))

    def guard(name):
        return next(z for z in data("handoff", name)["battle"]["zombies"] if z["id"] == guard_id)

    settled, waited, reloaded = (guard(name) for name in ("settled", "waited", "reloaded"))
    window = settled["extraData"]["pressureWindow"]
    assert len(window) == 1 and 0 < window[0]["remaining"] < 1
    assert window == waited["extraData"]["pressureWindow"] == reloaded["extraData"]["pressureWindow"]
    assert guard("hit")["helmHealth"] == guard("immediate")["helmHealth"] == reloaded["helmHealth"]
    assert guard("active_reload")["extraData"]["pressureWindow"] == guard("immediate")["extraData"]["pressureWindow"]
    assert guard("expired")["helmHealth"] == reloaded["helmHealth"] - window[0]["damage"]
    before = workshop("field_devices", "after_automatic")
    after = workshop("field_devices", "loaded")
    for key in ("overdrive", "barrier", "quiet", "usedKwh", "storedKwh", "lanes"):
        assert before[key] == after[key], key
    for i in (1, 2, 21, 22, 23, 25):
        assert before["cells"][i]["clock"] == after["cells"][i]["clock"]
    repaired = workshop("field_devices", "repaired")["cells"]
    assert repaired[1]["clock"] == repaired[2]["clock"] > 0 and repaired[3]["clock"] == 0
    assert before["cells"][1]["inputs"] == [8, -1] and before["cells"][2]["inputs"] == [8, -1]
    assert before["nativePumpkinsByCell"]["0_2"]["hp"] == 2200
    for step in ("step1", "step2"):
        assert data("replant", step)["state"]["cells"][2]["field"]["pending"]
    assert data("replant", "interrupted")["state"]["cells"][2]["field"]["disarmed"]
    original, passive, wired = (workshop("retrofit", name) for name in ("before", "passive", "wired"))
    assert original["energy"]-passive["energy"] == passive["energy"]-wired["energy"] == 5*1200
    assert passive["nativePlantsByCell"]["1_3"]["maxHp"] == 12000
    assert wired["nativePlantsByCell"]["1_3"]["maxHp"] == 8000
    for name, expected in (("magnet_active", 3), ("passive_impact", 2)):
        state = workshop("retrofit", name)
        buckets = [z for z in state["nativeZombies"] if z["row"] == 2 and z["helmetMaxHp"] > 0]
        assert sum(z["helmetHp"] == 0 for z in buckets) == expected
        assert len(state["nativePlantsByCell"]["2_4"]["extra"]["workshopCaptures"]) == expected-1
    for a,b in (("magnet_active", "magnet_loaded"), ("passive_impact", "midair_loaded")):
        before, after = (workshop("retrofit", n) for n in (a,b))
        assert before["nativePlantsByCell"]["2_4"]["extra"] == after["nativePlantsByCell"]["2_4"]["extra"]
        assert before["nativeBullets"] == after["nativeBullets"]
    assert workshop("retrofit", "cold_loaded")["nativeBullets"][0]["deepFreeze"]
    tag = "retrofit_impacts"
    def chilled_targets(name):
        zombies = workshop(tag, name)["nativeZombiesByID"]
        return {i for i in range(2, 11) if zombies[str(i)]["chilled"]}

    normal, wide = chilled_targets("normal"), chilled_targets("wide")
    assert normal and normal < wide, (normal, wide)
    assert workshop(tag, "pierced")["nativeBullets"] == workshop(tag, "pierced_again")["nativeBullets"]
    targets = workshop(tag, "impacts")["nativeZombiesByID"]
    damage = [targets[str(i)]["helmetMaxHp"] - targets[str(i)]["helmetHp"] for i in (1, 2, 3)]
    assert damage[0] == 2*damage[1] == 2*damage[2] and damage[2] > 0, damage
    crossfire = workshop(tag, "crossfire")
    assert crossfire["fired"] > 3 and crossfire["lanes"][1]["ammo"] < 50
    assert crossfire["nativeZombiesByID"]["1"]["helmetHp"] < crossfire["nativeZombiesByID"]["1"]["helmetMaxHp"]
    print(f"Workshop automation passed. Splash targets {len(normal)} -> {len(wide)}, piercing damage {damage}, "
          "crossfire, layouts, transfers, support, replant and saves verified.")


if __name__ == "__main__":
    if "--generate" in sys.argv:
        construction()
        handoff()
        field_devices()
        replant()
        retrofit()
        retrofit_impacts()
    else:
        verify()
