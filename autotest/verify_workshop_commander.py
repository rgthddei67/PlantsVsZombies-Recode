"""通过隔离基地检查三档解锁、旧档提示和正式的波前调度。"""
import json
import sys

from verify_workshop_automation import ROOT, Run

NAME = "commander"
STAGES = (("hard", 2, 60), ("normal", 1, 80), ("easy", 0, 90))
TOPIC = 45
GIANT = 34


def generate():
    t = Run(NAME, wave=59)
    # 先补齐这位玩家已读过的设备页。每档都从未读过指挥官教程的玩家状态开始。
    t.op("workshop_tutorial_history", action="save")
    for label, difficulty, completed in STAGES:
        t.act("reset")
        t.op("workshop_tutorial_history", action="load")
        t.load("planning", [("/state/completedWaves", completed - 1), ("/guideSeenWave", completed - 1),
                            ("/state/difficulty", difficulty), ("/state/spawnRandom", 369)])
        t.act("practice_close")
        t.close_guides()
        t.check("commanderUnlockWave", completed)
        t.check("commanderUnlocked", False)
        t.act("guide", TOPIC, expectedSuccess=False)
        t.act("start")
        t.act("pause")
        t.save(label + "_last")
        # 只提前进入收尾，使用正式结算边沿发出解锁提示。
        t.load(label + "_last", [("/state/assaultTypes", []), ("/state/remainingSpawns", 0),
                                 ("/state/spawned", 0), ("/state/tailRemaining", .02)])
        t.act("pause")
        t.op("wait_workshop_wave", wave=completed, timeout=8)
        t.op("wait_frames", value=8)
        t.check("commanderUnlocked", True)
        t.check("guideTopic", TOPIC)
        t.check("guideUnlockWave", completed)
        t.dump(label + "_unlocked")
        t.shot(label + "_unlocked")
        t.act("guide_close")
        t.act("save")
        t.act("reload")
        t.op("wait_frames", value=8)
        t.check("modalOpen", False)
        t.act("guide", TOPIC)
        t.check("guideTopic", TOPIC)
        t.act("guide_close")
        t.act("view_factory")
        t.click("start")
        t.dump(label + "_preview")
        t.shot(label + "_preview")
        t.esc()
        # 按解锁图示改造第三路，设备、新植物和未触发的信号均不能让敌方临时改阵。
        t.plant("pea", 2, 2)
        t.build("heavy_probe", 4, 2)
        t.act("enemy0", 4, GIANT)
        t.build("enemy", 5, 2)
        t.act("setting", 5, 8)
        t.build("and", 6)
        t.act("wire_a", 6, 4)
        t.act("wire_b", 6, 5)
        t.build("overdrive", 7, 2)
        t.act("wire_a", 7, 6)
        t.act("start")
        t.act("pause")
        t.dump(label + "_live")
        t.save(label + "_started")
        t.act("save")
        t.act("reload")
        t.save(label + "_restored")

    # 在正式名单入场前演示图中的两个条件。单有巨人和 6 名随从不会启动超频。
    t.load("easy_restored", [("/state/spawnClock", 5), ("/state/transportClock", 0)])
    t.spawn(2, 850, "ZOMBIE_GARGANTUAR")
    for i in range(6):
        t.spawn(2, 600 + 30 * i)
    for count in (7, 8):
        if count == 8:
            t.spawn(2, 800)
        t.act("pause")
        t.op("wait_seconds", value=.85)
        t.act("pause")
        t.check("cells.4.signal", True)
        t.check("cells.5.signal", count == 8)
        t.check("cells.6.signal", count == 8)
        t.dump(f"example_{count}")

    # 旧档无分路报告；即使水位在门槛之后也要提示一次，重读教程历史后不能重复。
    t.act("reset")
    t.op("workshop_tutorial_history", action="load")
    t.load("planning", [("/schemaVersion", 22), ("/state/completedWaves", 171), ("/guideSeenWave", 171)])
    t.act("practice_close")
    t.op("wait_frames", value=6)
    t.check("guideTopic", TOPIC)
    t.shot("returning")
    t.act("guide_close")
    t.op("workshop_tutorial_history", action="save")
    t.op("workshop_tutorial_history", action="clear")
    t.op("workshop_tutorial_history", action="load")
    t.act("reload")
    t.op("wait_frames", value=8)
    t.check("modalOpen", False)
    t.dump("returning_restored")
    t.write()


def verify():
    out = ROOT / "out" / ("smoke_workshop_" + NAME)

    def read(name):
        return json.loads((out / (name + ".json")).read_text("utf-8"))

    assert read("status")["status"] == "passed"
    for label, difficulty, wave in STAGES:
        assert not read(label + "_last")["state"]["formations"]
        notice = read(label + "_unlocked")["workshop"]
        assert notice["difficulty"] == difficulty and notice["completedWaves"] == wave
        assert "enemy_commander" in notice["tutorialsSeen"] and notice["guideTopics"][0] == TOPIC
        preview = read(label + "_preview")["gameMessageBox"]["message"]
        live = read(label + "_live")["workshop"]
        assert "指挥官调度" in preview and preview == notice["forecast"] == live["forecast"]
        assert len(live["formations"]) == 1
        a, b = live["formations"][0]
        roster = live["assaultTypes"]
        assert a != b and roster[a] != roster[b] and a % 3 and b % 3
        started, restored = (read(label + suffix)["state"] for suffix in ("_started", "_restored"))
        for key in ("formations", "assaultTypes", "spawnRandom", "defense"):
            assert started[key] == restored[key]
    before, after = (read(f"example_{i}")["workshop"] for i in (7, 8))
    assert not any(before["overdrive"]) and not before["powerMeter"]["direct"]
    assert after["overdrive"][2] > 0 and after["powerMeter"]["direct"] == {"overdrive": .35}
    assert read("returning_restored")["workshop"]["tutorialsSeen"].count("enemy_commander") == 1
    print("PASS workshop commander unlock, planning, first order, save and tutorial history")


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
