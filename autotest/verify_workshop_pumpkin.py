"""戴夫委托到前线的南瓜头蓝图，覆盖分层点击、啃食和存档。"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "build/clang-release/autotest"
NAME = "smoke_workshop_pumpkin"


def generate():
    commands = []

    def op(kind, **values):
        commands.append(dict(op=kind, **values))

    def act(action, **values):
        op("workshop", action=action, **values)

    def plant(key, row, col, success=True):
        act("plant", type=key, index=row, value=col, expectedSuccess=success)

    def check(path, value, wait=False):
        op("wait_value" if wait else "assert_state", path="workshop." + path, equals=value)

    def click(control):
        op("click", target="workshop_control", control=control, hold_frames=5)
        op("wait_frames", value=4)

    def point(x, y, touch=False):
        if touch:
            op("touch", events=[dict(action=a, x=x, y=y) for a in ("down", "up")])
        else:
            op("click", x=x, y=y, hold_frames=4)
        op("wait_frames", value=4)

    def save(name):
        op("workshop_snapshot", action="save", name=name)

    def load(name, changes=()):
        op("workshop_snapshot", action="load", name=name,
           patch=[dict(op="replace" if path.rsplit("/", 1)[-1].isdigit() else "add", path=path, value=value)
                  for path, value in changes])
        op("wait_frames", value=4)

    def dump(name):
        op("dump_state", name=name + ".json")

    def close_guides():
        # 老基地第一次进入时可能连续补提示委托和电路。
        for _ in range(6):
            act("guide_close")
            op("wait_frames", value=3)
        check("modalOpen", False)

    op("wait_frames", value=80)
    op("click", target="main_menu_workshop", hold_frames=5)
    op("wait_value", path="scene", equals="WorkshopScene", timeout=6)
    check("resourcesReady", True)
    save("starter")
    # 只固定抽出的委托。实际用育豆机生产，任务板接单、领奖，收波后再部署。
    offer = "/state/commissions/offers/2/"
    stage = [("/state/completedWaves", 15), ("/guideSeenWave", 15), ("/state/energy", 6000),
             ("/battle/plants", []), (offer + "goal", 0), (offer + "target", 1), (offer + "blueprint", 8)]
    load("starter", stage)
    act("practice_close")
    close_guides()
    plant("pumpkin", 2, 3, False)
    act("build", index=1, type="grower", value=0)
    act("wire_power", index=1, value=40)
    click("commissions")
    op("screenshot", name="offer.png")
    click("commission_accept_2")
    click("commission_close")
    act("start")
    check("commissions.active.0.status", 2, True)
    act("pause")
    click("commissions")
    click("commission_claim_0")
    click("commission_close")
    check("commissions.blueprints.8", True)
    check("commissions.freeUses.8", 1)
    save("claimed")
    load("claimed", [("/state/remainingSpawns", 0), ("/state/assaultTypes", []),
                     ("/state/spawned", 0), ("/battle/zombies", [])])
    act("pause")
    check("phaseName", "planning", True)
    save("planning")
    load("planning", [("/state/energy", 6000)])
    close_guides()
    act("view_front")
    plant("pumpkin", 2, 9, False)
    check("commissions.freeUses.8", 1)
    plant("elite_scaredy", 2, 2)
    plant("elite_scaredy", 2, 3)
    click("plant_catalog")
    point(744, 65)
    check("plantCatalogPage", 1)
    op("screenshot", name="catalog.png")
    click("plant_guide_pumpkin")
    check("guideTopic", 116)
    op("screenshot", name="guide.png")
    act("guide_close")
    point(350, 409)
    check("plantCatalogOpen", False)
    op("move_mouse", x=556, y=316, hold_frames=6)
    op("screenshot", name="preview.png")
    point(522, 338)
    check("commissions.freeUses.8", 0)
    check("energy", 5600)
    check("nativePumpkinsByCell.2_3.hp", 4000)
    op("key", name="escape")
    plant("pumpkin", 2, 3, False)
    check("energy", 5600)
    check("plantCooldownRemaining.pumpkin", 0)
    save("pair")

    # 先放空壳，再种瓜和升级。另一行全部九格叠满，不应挤占额外主植物名额。
    plant("pumpkin", 1, 2)
    check("energy", 5500)
    plant("melon", 1, 2)
    point(442, 238)
    check("upgradeEnabled", True)
    click("upgrade")
    plant("wintermelon", 1, 2)
    check("nativePlantsByCell.1_2.level", 2)
    for column in range(9):
        plant("pea", 4, column)
        plant("pumpkin", 4, column)
    check("lanes.4.shooters", 9)
    dump("full")
    save("stack")
    load("stack")
    dump("restored")
    point(475, 238)
    dump("shell_selected")
    op("screenshot", name="stack.png")
    click("front_remove")
    op("move_mouse", x=475, y=238, hold_frames=4)
    op("screenshot", name="remove_shell.png")
    point(475, 238)
    dump("only_inside")
    click("front_remove")
    point(522, 338)
    dump("empty_shell")
    click("front_remove")
    point(522, 338)
    dump("cleared")
    load("stack")
    point(406, 64, True)
    point(475, 238, True)
    dump("touch_outer")
    point(406, 64, True)
    point(522, 338, True)
    dump("touch_inner")

    # 同路两株先向远处目标各射一发，再让同一只僵尸贴近。仅有壳的保留成长。
    load("pair", [("/state/lanes/2/extraAmmo/0", 8)])
    act("start")
    op("spawn_zombie", type="ZOMBIE_NORMAL", row=2, x=900, stationary=True)
    check("fired", 2, True)
    dump("before_bite")
    op("spawn_zombie", type="ZOMBIE_NORMAL", row=2, x=540)
    check("nativePlantsByCell.2_2.fearState", "SCARED", True)
    check("hasEatingZombie", True, True)
    op("wait_seconds", value=1.5)
    act("pause")
    check("nativePlantsByCell.2_3.fearState", "READY")
    check("nativePlantsByCell.2_2.growthProgressTenths", 0)
    op("screenshot", name="bite.png")
    plant("pumpkin", 2, 2)
    plant("pumpkin", 0, 0, False)
    check("plantCooldownRemaining.pumpkin", 30)
    dump("bitten")
    save("assault")
    load("assault")
    check("plantCooldownRemaining.pumpkin", 30)
    plant("pumpkin", 0, 0, False)
    dump("reloaded")

    # 只有第四路有维修包。第三路的南瓜受伤时，邻路棉花能单独修壳。
    load("planning", [("/state/completedWaves", 25), ("/guideSeenWave", 25),
                      ("/state/commissions/blueprints/5", True), ("/state/lanes/3/extraAmmo/3", 1)])
    close_guides()
    plant("elite_scaredy", 2, 3)
    plant("pumpkin", 2, 3)
    plant("emergency_cotton", 3, 3)
    act("pause")
    act("start")
    op("spawn_zombie", type="ZOMBIE_NORMAL", row=2, x=540)
    check("hasEatingZombie", True, True)
    op("wait_seconds", value=1.25)
    dump("before_repair")
    check("nativePlantsByCell.3_3.extra.healCount", 1, True)
    check("lanes.3.extraAmmo.3", 0)
    dump("repaired")
    op("screenshot", name="repair.png")
    op("quit")
    path = ROOT / "generated" / (NAME + ".json")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(dict(name=NAME, commands=commands), indent=2), encoding="utf-8")


def verify():
    out = ROOT / "out" / NAME

    def read(name):
        return json.loads((out / (name + ".json")).read_text("utf-8"))

    def state(name):
        return read(name)["workshop"]

    assert read("status")["status"] == "passed"
    inner, shells = "nativePlantsByCell", "nativePumpkinsByCell"
    full = state("full")
    for layer in (inner, shells):
        assert all(f"4_{col}" in full[layer] for col in range(9))
        assert state("restored")[layer] == full[layer]
        assert state("reloaded")[layer] == state("bitten")[layer]
    assert state("shell_selected")["selectedShooter"] == full[shells]["1_2"]["id"]
    for name in ("only_inside", "touch_outer"):
        s = state(name)
        assert "1_2" not in s[shells] and s[inner]["1_2"] == full[inner]["1_2"]
        assert s["energy"] == full["energy"]
    for name in ("empty_shell", "touch_inner"):
        s = state(name)
        assert "2_3" not in s[inner] and s[shells]["2_3"] == full[shells]["2_3"]
    assert "2_3" not in state("cleared")[shells]
    before, after = state("before_bite"), state("bitten")
    assert before[inner]["2_2"]["growthProgressTenths"] > 0
    assert after[inner]["2_3"]["growthProgressTenths"] > before[inner]["2_3"]["growthProgressTenths"] > 0
    assert 0 < after[shells]["2_3"]["hp"] < before[shells]["2_3"]["hp"] == 4000
    assert after[inner]["2_3"]["hp"] == before[inner]["2_3"]["hp"]
    assert after["commissions"]["freeUses"][8] == 0
    damaged, repaired = state("before_repair"), state("repaired")
    assert damaged["lanes"][3]["extraAmmo"][3] == 1
    assert repaired[inner]["3_3"]["extra"]["lastHealedID"] == damaged[shells]["2_3"]["id"]
    assert damaged[shells]["2_3"]["hp"] < repaired[shells]["2_3"]["hp"] <= 4000
    assert repaired[inner]["2_3"]["hp"] == damaged[inner]["2_3"]["hp"]
    assert all((out / (name + ".png")).stat().st_size for name in
               ("offer", "catalog", "guide", "preview", "stack", "remove_shell", "bite", "repair"))
    print("Workshop pumpkin passed: claim, layers, upgrades, shoveling, protection, cooldown and saves.")


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
