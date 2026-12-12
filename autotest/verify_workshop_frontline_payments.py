"""验证工坊改造差价、暂停修复和相关操作面板。"""
import json
import sys

from verify_workshop_automation import ROOT, Run


def generate():
    t = Run("frontline_payments", blueprints=(1, 7))

    def touch(x, y, *actions):
        t.op("touch", events=[dict(action=a, x=x, y=y) for a in actions])
        t.op("wait_frames", value=4)

    t.load("planning", [("/recentMachines", ["reactor", "well_pump", "feeder", "stock_regulator", "cooler", "field_repair"])])
    t.click("recent_0")
    t.check("buildType", "reactor")
    t.esc()
    t.shot("recent")
    t.build("feeder", 5)
    t.build("cooler", 3)
    t.save("factory")
    t.load("factory", [("/state/cells/5/extraStock", [0, 2, 1, 0, 0]), ("/state/cells/5/filter", 3)])
    t.act("config_open", 5)
    t.click("cfg_enabled")
    t.check("cells.5.manual", False)
    t.click("cfg_enabled")
    t.check("cells.5.manual", True)
    t.shot("feeder")
    t.click("cfg_close")
    t.act("config_open", 3)
    t.shot("cooler")
    t.click("cfg_close")

    # 两种操作顺序从同一笔预算出发。免费只抵改造费，不能抵等级差价。
    for free in (1, 0):
        for upgrade_first in (True, False):
            t.load("planning", [("/state/energy", 2550), ("/state/commissions/freeUses/1", free)])
            t.act("view_front")
            t.plant("pea", 0, 2)
            if not upgrade_first:
                t.plant("heavy_gatling", 0, 2)
            t.front(0, 2)
            t.click("upgrade")
            t.click("upgrade")
            if upgrade_first:
                t.save("maxed")
                t.load("maxed", [("/state/energy", 1949 - 600 * free)])
                t.act("view_front")
                t.click("plant_catalog")
                t.point(745, 395)
                t.op("move_mouse", x=442, y=138, hold_frames=3)
                if free:
                    t.shot("short_quote")
                t.save(f"short_{free}")
                t.plant("heavy_gatling", 0, 2, False)
                t.save(f"rejected_{free}")
                t.check("energy", 1949 - 600 * free)
                t.check("commissions.freeUses.1", free)
                t.check("nativePlantsByCell.0_2.level", 3)
                t.load("maxed")
                t.act("view_front")
                t.click("plant_catalog")
                if free:
                    t.shot("catalog")
                t.point(745, 395)
                t.op("move_mouse", x=442, y=138, hold_frames=3)
                t.shot("free_quote" if free else "paid_quote")
                t.front(0, 2)
            t.check("commissions.freeUses.1", 0)
            t.check("energy", 600 * free)
            t.check("nativePlantsByCell.0_2.level", 3)

        # 同一株三级射手，长按松手只收起报价，再轻点才购买。暂停时也按实际按住时长判断。
        t.load("maxed", [("/selectedTimeScale", 3)])
        t.act("view_front")
        if free:
            t.act("pause")
        touch(284, 64, "down", "up")
        touch(745, 395, "down", "up")
        t.check("touchControls", True)
        t.check("effectivePaused", bool(free))
        t.save(f"touch_before_{free}")
        touch(442, 138, "down")
        t.op("wait_frames", value=40)
        t.shot(f"touch_quote_{free}")
        touch(442, 138, "up")
        t.check("leftGesturePending", False)
        t.check("modalOpen", False)
        t.check("energy", 1950)
        t.check("commissions.freeUses.1", free)
        t.save(f"touch_after_{free}")
        touch(442, 138, "down", "up")
        t.check("energy", 600 * free)
        t.check("commissions.freeUses.1", 0)
        t.check("nativePlantsByCell.0_2.level", 3)
        if free:
            t.act("pause")

    t.load("planning", [("/state/energy", 1700)])
    t.act("view_front")
    t.plant("melon", 1, 2)
    t.front(1, 2)
    t.click("upgrade")
    t.plant("wintermelon", 1, 2)
    t.check("energy", 700)  # 二级补 50
    t.click("plant_catalog")
    t.point(744, 62)
    t.point(130, 401)
    t.op("move_mouse", x=442, y=238, hold_frames=3)
    t.shot("equal_quote")
    t.front(1, 2)
    t.check("energy", 350)  # 同价改造不再补差
    t.check("nativePlantsByCell.1_2.level", 2)

    t.load("planning")
    t.plant("ice_nut", 2, 5)
    t.save("nut")
    t.load("nut", [("/battle/plants/0/health", 4000), ("/state/lanes/2/extraAmmo/3", 2)])
    t.act("select_shooter", 2, 5)
    t.act("plant_ability", expectedSuccess=False)
    t.act("start")
    t.front(2, 5)
    t.click("pause")
    t.check("effectivePaused", True)
    t.shot("paused")
    t.dump("before")
    t.click("front_auto")
    t.op("wait_frames", value=20)
    t.check("nativePlantsByCell.2_5.hp", 4000)
    t.click("front_auto")
    t.click("front_ability")
    t.act("plant_ability", expectedSuccess=False)
    t.check("nativePlantsByCell.2_5.hp", 5000)
    t.check("lanes.2.extraAmmo.3", 1)
    t.dump("after")
    t.save("repaired")
    t.op("wait_frames", value=45)
    t.save("frozen")
    t.op("key", name="space")
    t.op("wait_seconds", value=.4)
    t.save("resumed")
    t.write()


def verify():
    out = ROOT / "out/smoke_workshop_frontline_payments"

    def read(name):
        return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))

    assert read("status")["status"] == "passed"
    for free in (1, 0):
        assert read(f"short_{free}") == read(f"rejected_{free}")
        assert read(f"touch_before_{free}") == read(f"touch_after_{free}")
        assert (out / f"touch_quote_{free}.png").stat().st_size
    before, after = (read(n)["workshop"] for n in ("before", "after"))
    assert before["paused"] and after["paused"] and before["energy"] - after["energy"] == 100
    assert {"front_ability", "front_auto"} <= set(before["visibleControls"])
    assert read("repaired") == read("frozen")
    cooldown = [read(n)["battle"]["plants"][0]["extraData"]["nutRepairCooldown"] for n in ("frozen", "resumed")]
    assert 0 < cooldown[1] < cooldown[0] == 10
    print("Workshop payments passed. Repair cooldown before/after resume:", cooldown)


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
