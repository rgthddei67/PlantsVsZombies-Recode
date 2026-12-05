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
        plant("deep_wintermelon", 3, 2, False)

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
    op("click", x=930, y=215, hold_frames=5)
    expect("plantCatalogOpen", False, True)
    op("move_mouse", x=695, y=370, hold_frames=5)
    op("screenshot", name="spring_preview.png")
    op("key", name="escape")
    plant("spring_squash", 3, 1, False)
    act("remove_plant", index=3, value=1)
    plant("deep_wintermelon", 3, 2, False)
    expect("commissions.freeUses.7", 1)
    plant("melon", 3, 2)
    plant("deep_wintermelon", 3, 2, False)
    plant("wintermelon", 3, 2)
    act("select_shooter", index=3, value=2)
    act("upgrade")
    save("upgraded_base")
    # Only the winter melon remains. Cover both a changed maximum and the old 49 -> 48 truncation.
    load("upgraded_base", [("/battle/plants/0/health", 49), ("/battle/plants/0/maxHealth", 250)])
    plant("deep_wintermelon", 3, 2)
    expect("nativePlantsByCell.3_2.hp", 59)
    load("upgraded_base", [("/battle/plants/0/health", 49)])
    plant("deep_wintermelon", 3, 2)
    expect("nativePlantsByCell.3_2.level", 2)
    expect("nativePlantsByCell.3_2.hp", 49)
    plant("spring_squash", 2, 4)
    expect("nativePlantsByCell.2_4.springExtended", True)
    plant("umbrella", 3, 1)
    expect("commissions.freeUses.6", 0)
    expect("commissions.freeUses.7", 0)
    plant("deep_wintermelon", 3, 2, False)
    op("screenshot", name="frontline.png")
    # Compare at one camera scale, clear of the wave forecast HUD, then restore the combat fixture.
    save("before_lineup")
    for col in (0, 2):
        plant("melon", 2, col)
        plant("wintermelon", 2, col)
    plant("deep_wintermelon", 2, 2)
    op("wait_frames", value=4)
    op("screenshot", name="blueprint_lineup.png")
    load("before_lineup")
    act("start")
    save("assault")
    # Keep one future spawn while the fixture places three real targets on the board.
    load("assault", [("/state/assaultTypes", [0]), ("/state/remainingSpawns", 1),
                     ("/state/spawned", 0), ("/state/spawnClock", 5), ("/state/lanes/3/extraAmmo/2", 3)])
    enemy("GARGANTUAR", 3, 875)
    enemy("GARGANTUAR", 4, 875)
    enemy("NORMAL", 2, 646)
    save("targets")
    # Older bases can still carry defeat commissions. A squash kill should advance one exactly once.
    load("targets", [("/state/remainingSpawns", 0), ("/state/assaultTypes", []),
                     ("/state/commissions/offers/0/goal", 3), ("/state/commissions/offers/0/legacy", True)])
    act("commission_accept", index=0)
    expect("commissions.active.0.progress", 0)
    expect("nativePlantsByCell.2_4.springState", "RISING", True)
    op("wait_seconds", value=0.2)
    op("screenshot", name="spring_jump.png")
    expect("nativePlantsByCell.2_4.springState", "WAITING_FOR_KIT", True)
    expect("rewardedZombies", [3])
    expect("waveScrap", 1)
    expect("pendingScrap", 1)
    expect("commissions.active.0.progress", 1)
    expect("nativePlantsByCell.3_2.deepMelonCharge", 3, True)
    expect("nativePlantsByCell.3_2.crystalPayload", True)
    expect("nativePlantsByCell.2_4.springCompressed", True)
    op("wait_seconds", value=3)
    expect("nativePlantsByCell.3_2.deepMelonCharge", 3)
    expect("fired", 3)
    expect("nativeZombiesByID.1.frozenSeconds", 0)
    op("screenshot", name="spring_compressed.png")
    save("starved")
    load("starved", [("/state/lanes/2/extraAmmo/3", 1), ("/state/lanes/3/extraAmmo/2", 1)])
    expect("nativePlantsByCell.2_4.springState", "REARMING", True)
    expect("fired", 4, True)
    act("pause")
    expect("nativePlantsByCell.3_2.deepMelonCharge", 0)
    expect("nativeBullets.0.deepFreeze", True)
    save("fourth_in_flight")
    load("fourth_in_flight")
    expect("rewardedZombies", [3])
    expect("waveScrap", 1)
    expect("commissions.active.0.progress", 1)
    expect("nativeBullets.0.deepFreeze", True)
    expect("nativePlantsByCell.2_4.springState", "REARMING")
    expect("nativePlantsByCell.2_4.springCompressed", True)
    expect("nativePlantsByCell.3_2.crystalPayload", False)
    expect("lanes.2.extraAmmo.3", 0)
    act("pause")
    op("wait_seconds", value=0.45)
    op("screenshot", name="charged_flight.png")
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
    # Test the remaining rearm time without a random wave killing the squash before it can jump.
    save("rearm_assault")
    load("rearm_assault", [("/state/remainingSpawns", 0), ("/state/assaultTypes", []),
                          ("/battle/zombies", [])])
    enemy("GARGANTUAR", 0, 995)
    op("wait_value", path="workshop.nativePlantsByCell.2_4.springState", equals="IDLE", timeout=25)
    enemy("NORMAL", 2, 646)
    expect("nativePlantsByCell.2_4.springState", "LOOKING", True)
    expect("nativePlantsByCell.2_4.springState", "WAITING_FOR_KIT", True)
    expect("fired", 4)

    # Compare the two winter melons against the same five-second ladder scan.
    load("before_lineup")
    plant("melon", 4, 2)
    plant("wintermelon", 4, 2)
    act("start")
    enemy("ELITE_LADDER", 3, 995)
    enemy("ELITE_LADDER", 4, 995)
    for identity in (1, 2):
        expect(f"nativeZombiesByID.{identity}.maxHp", 1150, True)

    # Isolate one helmet and restore the ash lineage placeholder written before deep winter melon.
    load("assault", [("/state/assaultTypes", [0]), ("/state/remainingSpawns", 1), ("/state/spawnClock", 5)])
    enemy("ADAPTIVE_HELMET", 0, 995)
    op("ash_damage_zombie", row=0, damage=200)
    expect("nativeZombiesByID.1.helmetHp", 0)
    save("ash_adapted")
    load("ash_adapted", [("/battle/zombies/0/extraData/adaptedOriginLineage", 83)])
    op("ash_damage_zombie", row=0, damage=200)
    expect("nativeZombiesByID.1.hp", 800)
    op("damage_zombie", row=0, damage=200, source="PLANT", plantType="PLANT_PEASHOOTER")
    expect("nativeZombiesByID.1.hp", 600)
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
    for name in ("catalog", "frontline", "blueprint_lineup", "spring_preview", "spring_jump", "spring_compressed", "charged_flight", "freeze"):
        assert (out / (name + ".png")).stat().st_size > 0
    print("Passed unlocks, upgrade health, squash kill credit, charged shots, ladder scans and legacy ash immunity.")


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
