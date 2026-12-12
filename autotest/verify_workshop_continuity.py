"""验证工坊伴舞归属、蹦极离场与支援设备的冷却接续。"""
import json
import sys

from verify_workshop_automation import ROOT, Run


def generate():
    t = Run("continuity", wave=67)

    def resume_for(seconds):
        t.act("pause")
        t.op("wait_seconds", value=seconds)
        t.act("pause")

    # 第 68 波自然首发，等直属伴舞达到同时在场上限后再读档。
    t.load("planning", [("/state/spawnRandom", 22092), ("/selectedTimeScale", 3)])
    t.act("start")
    t.check("spawned", 6, True)
    t.op("wait_seconds", value=7.9)
    t.act("pause")
    t.save("dancer")
    t.act("save")
    t.act("reload")
    t.save("reloaded")
    resume_for(.65)
    t.save("resumed")

    # 固定排兵种子，第 62 波第五个实体是蹦极。只摆一株，抓取目标唯一。
    for key in ("ice_nut", "pea", "melon"):
        t.load("planning", [("/state/completedWaves", 61), ("/state/spawnRandom", 202266063),
                            ("/selectedTimeScale", 3), ("/state/lanes/0/extraAmmo/3", 2)])
        t.plant(key, 0, 2)
        t.act("start")
        t.act("pause")
        t.front(0, 2)
        t.op("move_mouse", x=900, y=510, hold_frames=3)
        track = "workshop.nativeZombiesByID.5.track"
        if key == "ice_nut":
            t.op("wait_value", path=track, equals="anim_idle", timeout=10)
            t.op("wait_seconds", value=2.9)
            t.op("spawn_zombie", type="ZOMBIE_GARGANTUAR", row=0, x=483)
        t.op("wait_value", path=track, equals="anim_raise", timeout=10)
        t.act("pause")
        t.save(key + "_lift")
        if key == "ice_nut":
            # 巨人已触发护体，移开遮挡，直接看离场后的原格，不能先读档。
            t.op("damage_zombie_body", type="ZOMBIE_GARGANTUAR", row=0, damage=10000)
            t.shot("lifting")
            resume_for(6.5)
            t.check("nativePlantsByCell.0_2.hp", 7000)
            t.shot("released")
            t.save("released")
            t.click("front_ability")
            t.check("nativePlantsByCell.0_2.hp", 8000)
            t.check("lanes.0.extraAmmo.3", 1)
        else:
            t.check("upgradeEnabled", False)
            t.act("upgrade", expectedSuccess=False)
            t.save(key + "_rejected")
            resume_for(1.3)
            t.save(key + "_gone")

    # 两台同路冷冻站持续接高，只对新目标或已解冻目标耗电，仍允许手动提前刷新。
    t.load("planning")
    t.build("battery", 3)
    t.act("wire_power", 3, -2)
    t.act("fill_power")
    t.build("switch", 4)
    for i in (1, 2):
        t.build("cryo_station", i)
        t.act("wire_a", i, 4)
    t.act("start")
    t.spawn(0, 700)
    resume_for(.67)
    t.bounds("usedKwh", .599, .601)
    t.check("cells.2.clock", 0)
    t.save("frozen")
    t.manual(2)
    t.bounds("usedKwh", 1.199, 1.201)
    t.check("nativeZombiesByID.1.frozenSeconds", 3)
    t.load("frozen")
    t.spawn(0, 770)
    resume_for(.25)
    t.bounds("nativeZombiesByID.1.frozenSeconds", 2, 2.6)
    t.bounds("nativeZombiesByID.2.frozenSeconds", 2.7, 3)
    t.bounds("usedKwh", 1.199, 1.201)

    # 暂停期间全额退款，读档后换格重建也不能连续修两次。
    t.load("planning")
    t.plant("ice_nut", 0, 2)
    t.build("field_repair", 1)
    t.save("repair")
    t.load("repair", [("/battle/plants/0/health", 4000), ("/state/lanes/0/extraAmmo/3", 2)])
    t.act("start")
    t.manual(1)
    t.save("paid")
    t.click("remove_tool")
    t.cell(0, 1)
    t.save("removed")
    t.load("removed", [("/recentMachines", ["field_repair"])])
    t.act("view_factory")
    t.click("recent_0")
    t.check("buildPreview.reason", "点空地重建 · 接续冷却 15.0 秒")
    t.op("move_mouse", x=235, y=210, hold_frames=3)
    t.check("buildPreview.reason", "可重建 · 接续冷却 15.0 秒")
    t.shot("preview")
    t.cell(0, 2)
    t.check("cells.2.clock", 15)
    t.shot("rebuilt")
    t.manual(2, "cooldown")
    t.save("blocked")
    t.write()


def verify():
    out = ROOT / "out/smoke_workshop_continuity"

    def read(name):
        return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))

    assert read("status")["status"] == "passed"
    assert "script finished OK" in (out / "run.log").read_text(encoding="utf-8")
    for shot in ("lifting", "released", "preview", "rebuilt", "cooldown"):
        assert (out / (shot + ".png")).stat().st_size
    for label in ("dancer", "reloaded", "resumed"):
        zombies = read(label)["battle"]["zombies"]
        leader, = [z for z in zombies if "eliteFollowers" in z.get("extraData", {})]
        followers = leader["extraData"]["eliteFollowers"]
        live = {z["id"] for z in zombies if z.get("extraData", {}).get("leaderID") == leader["id"]}
        assert len(followers) == len(live) == 36 and set(followers) == live, label
        if label == "dancer":
            original = live
        else:
            assert live == original
    for key in ("ice_nut", "pea", "melon"):
        lifting = read(key + "_lift")
        plant, = lifting["battle"]["plants"]
        owner = next(z for z in lifting["battle"]["zombies"] if z["id"] == 5)
        assert owner["extraData"]["targetPlantID"] == plant["id"]
        if key == "ice_nut":
            assert plant["extraData"]["nutProtection"]["invulnerable"] > 1
            released = read("released")["battle"]
            assert all(z["id"] != 5 for z in released["zombies"])
            assert released["plants"][0]["id"] == plant["id"]
            assert released["plants"][0]["extraData"]["nutProtection"]["invulnerable"] == 0
        else:
            assert lifting == read(key + "_rejected")
            assert not read(key + "_gone")["battle"]["plants"]
    paid, blocked = read("paid"), read("blocked")
    assert paid["battle"] == blocked["battle"]
    assert read("removed")["state"]["removedSupport"] == {"field_repair": [15]}
    for key in ("energy", "usedKwh", "storedKwh", "lanes"):
        assert paid["state"][key] == blocked["state"][key], key
    print("Workshop follower ownership, bungee release, upgrade billing, freeze and rebuild cooldown passed.")


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
