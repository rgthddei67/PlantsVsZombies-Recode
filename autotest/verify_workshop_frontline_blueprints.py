"""Exercise the wave-21 unlock, blueprint purchases, rearming and the paid fourth ice melon."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "build/clang-release/autotest"
NAME = "smoke_workshop_frontline_blueprints"


def generate():
    commands = []

    def op(kind, **values):
        commands.append(dict(op=kind, **values))

    def act(action, **values):
        op("workshop", action=action, **values)

    def plant(key, row, col, success=True):
        act("plant", type=key, index=row, value=col, expectedSuccess=success)

    def save(name):
        op("workshop_snapshot", action="save", name=name)

    def load(name, changes=()):
        op("workshop_snapshot", action="load", name=name,
           patch=[dict(op="replace" if k.rsplit("/", 1)[-1].isdigit() else "add", path=k, value=v)
                  for k, v in changes])

    def close_guides():
        act("practice_close")
        for _ in range(12):
            act("guide_close")
            op("wait_frames", value=2)

    def expect(path, value, wait=False):
        op("wait_value" if wait else "assert_state", path="workshop." + path, equals=value)

    def enemy(kind, row, x):
        op("spawn_zombie", type="ZOMBIE_" + kind, row=row, x=x, stationary=True)

    op("wait_frames", value=75)
    op("click", target="main_menu_workshop", hold_frames=5)
    op("wait_value", path="scene", equals="WorkshopScene", timeout=6)
    expect("resourcesReady", True)
    save("starter")
    for cleared in (19, 20, 21, 25):
        load("starter", [("/state/completedWaves", cleared), ("/guideSeenWave", cleared),
                         ("/state/energy", 6000), ("/battle/plants", [])])
        close_guides()
        plant("umbrella", 3, 1, cleared >= 21)
        expect("energy", 5900 if cleared >= 21 else 6000)
        plant("spring_squash", 2, 4, False)
        plant("deep_wintermelon", 0, 1, False)

    save("locked")
    grants = [(f"/state/commissions/{key}/{slot}", value)
              for slot in (6, 7) for key, value in (("blueprints", True), ("freeUses", 1))]
    load("locked", grants)
    close_guides()
    act("view_front")
    op("click", target="workshop_control", control="plant_catalog", hold_frames=5)
    expect("plantCatalogOpen", True, True)
    op("click", x=744, y=65, hold_frames=5)
    expect("plantCatalogPage", 1, True)
    op("screenshot", name="catalog.png")
    op("key", name="escape")
    expect("plantCatalogOpen", False, True)
    plant("spring_squash", 3, 1, False)
    act("remove_plant", index=3, value=1)
    plant("deep_wintermelon", 0, 1, False)
    expect("commissions.freeUses.7", 1)
    plant("melon", 0, 1)
    plant("deep_wintermelon", 0, 1, False)
    plant("wintermelon", 0, 1)
    act("select_shooter", index=0, value=1)
    act("upgrade")
    save("upgraded_base")
    # Isolate one plant when patching the old base's remaining health.
    load("upgraded_base", [("/battle/plants/0/health", 135)])
    plant("deep_wintermelon", 0, 1)
    expect("nativePlantsByCell.0_1.level", 2)
    expect("nativePlantsByCell.0_1.hp", 135)
    plant("spring_squash", 2, 4)
    plant("umbrella", 3, 1)
    expect("commissions.freeUses.6", 0)
    expect("commissions.freeUses.7", 0)
    plant("deep_wintermelon", 0, 1, False)
    op("screenshot", name="frontline.png")
    act("start")
    save("assault")
    # Keep one future spawn while the fixture places three real targets on the board.
    load("assault", [("/state/assaultTypes", [0]), ("/state/remainingSpawns", 1),
                     ("/state/spawned", 0), ("/state/spawnClock", 5), ("/state/lanes/0/extraAmmo/2", 3)])
    enemy("GARGANTUAR", 0, 875)
    enemy("GARGANTUAR", 1, 875)
    enemy("NORMAL", 2, 646)
    save("targets")
    load("targets", [("/state/remainingSpawns", 0), ("/state/assaultTypes", [])])
    expect("nativePlantsByCell.2_4.springState", "WAITING_FOR_KIT", True)
    expect("nativePlantsByCell.0_1.deepMelonCharge", 3, True)
    op("wait_seconds", value=3)
    expect("nativePlantsByCell.0_1.deepMelonCharge", 3)
    expect("fired", 3)
    expect("nativeZombiesByID.1.frozenSeconds", 0)
    save("starved")
    load("starved", [("/state/lanes/2/extraAmmo/3", 1), ("/state/lanes/0/extraAmmo/2", 1)])
    expect("nativePlantsByCell.2_4.springState", "REARMING", True)
    expect("fired", 4, True)
    act("pause")
    expect("nativePlantsByCell.0_1.deepMelonCharge", 0)
    expect("nativeBullets.0.deepFreeze", True)
    save("fourth_in_flight")
    load("fourth_in_flight")
    expect("nativeBullets.0.deepFreeze", True)
    expect("nativePlantsByCell.2_4.springState", "REARMING")
    expect("lanes.2.extraAmmo.3", 0)
    act("pause")
    op("wait_value", path="workshop.nativeBulletCount", equals=0)
    act("pause")
    op("dump_state", name="frozen.json")
    op("screenshot", name="freeze.png")
    act("pause")
    op("wait_seconds", value=2)
    expect("nativeZombiesByID.1.frozenSeconds", 0)
    expect("nativePlantsByCell.2_4.springState", "REARMING")
    op("wait_value", path="workshop.phaseName", equals="planning", timeout=15)
    save("between_waves")
    op("wait_frames", value=60)
    save("planning_wait")
    act("start")
    op("wait_value", path="workshop.nativePlantsByCell.2_4.springState", equals="IDLE", timeout=25)
    enemy("NORMAL", 2, 646)
    expect("nativePlantsByCell.2_4.springState", "LOOKING", True)
    expect("nativePlantsByCell.2_4.springState", "WAITING_FOR_KIT", True)
    expect("fired", 4)
    op("quit")
    path = ROOT / "generated" / (NAME + ".json")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(dict(name=NAME, commands=commands), indent=2), encoding="utf-8")


def verify():
    out = ROOT / "out" / NAME
    assert json.loads((out / "status.json").read_text("utf-8"))["status"] == "passed"
    state = json.loads((out / "frozen.json").read_text("utf-8"))["workshop"]
    for zombie_id in ("1", "2"):
        zombie = state["nativeZombiesByID"][zombie_id]
        assert zombie["chilled"] and 1 < zombie["frozenSeconds"] <= 1.5, zombie
    def squash_timer(name):
        battle = json.loads((out / (name + ".json")).read_text("utf-8"))["battle"]
        squash = next(p for p in battle["plants"] if (p["row"], p["column"]) == (2, 4))
        return squash["extraData"]["stateTimer"]

    assert 0 < squash_timer("between_waves") == squash_timer("planning_wait") < 20
    for name in ("catalog", "frontline", "freeze"):
        assert (out / (name + ".png")).stat().st_size > 0
    print("Passed unlock, free purchases, second jump, fourth-shot reload and two-row freeze.")


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
