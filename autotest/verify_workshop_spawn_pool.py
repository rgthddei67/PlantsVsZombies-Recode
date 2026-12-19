"""Visible native debut waves and save-stable random workshop compositions."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build/clang-release/autotest/out/smoke_workshop_spawn_pool"
LATE = {46: "气压射手", 48: "淤泥", 50: "晶角矿工", 52: "精英小丑", 54: "荷伞", 56: "承压护卫",
        58: "蓄洪", 60: "潜雪", 62: "蹦极", 64: "极光祭司", 66: "狂暴铁桶", 68: "精英舞王"}
WAVES = (9, 10, 12, 16, 20, 24, 28, 30, 32, 34, 36, 38, 39, 40, 42, 44, *LATE)


def generate():
    commands = [dict(op="wait_frames", value=90),
                dict(op="click", target="main_menu_workshop", hold_frames=6, trace=True),
                dict(op="wait_frames", value=5)]
    for wave in WAVES:
        commands += [dict(op="workshop", action="reset"), dict(op="wait_frames", value=5),
            dict(op="workshop_snapshot", action="save", name="starter"),
            dict(op="workshop_snapshot", action="load", name="starter", patch=[
                dict(op="add", path="/state/completedWaves", value=wave - 1),
                dict(op="add", path="/selectedTimeScale", value=3),
                dict(op="add", path="/guideSeenWave", value=wave - 1)]),
            dict(op="wait_frames", value=4)]
        for _ in range(8):
            commands += [dict(op="workshop", action="guide_close"), dict(op="wait_frames", value=2)]
        if wave in LATE:
            commands.append(dict(op="screenshot", name=f"factory_{wave}.png"))
        commands += [dict(op="assert_state", path="workshop.resourcesReady", equals=True),
            dict(op="workshop", action="start"),
            dict(op="workshop_snapshot", action="save", name=f"plan_{wave}"),
            dict(op="wait_value", path="workshop.spawned", equals=6), dict(op="workshop", action="pause"),
            dict(op="assert_state", path="workshop.fired", equals=0),
            dict(op="dump_state", name=f"wave_{wave}.json"),
            dict(op="screenshot", name=f"wave_{wave}.png"), dict(op="workshop", action="save"),
            dict(op="workshop", action="reload"), dict(op="wait_frames", value=4),
            dict(op="dump_state", name=f"restored_{wave}.json")]
    # The same normal base with no siege. Change only the signed horde challenge.
    for multiplier, challenge in ((1, 0), (2, 1), (3, 8)):
        patch = [dict(op="add", path="/state/completedWaves", value=120),
                 dict(op="add", path="/state/difficulty", value=1),
                 dict(op="add", path="/state/spawnRandom", value=22092),
                 dict(op="add", path="/guideSeenWave", value=120)]
        if challenge:
            for key, value in dict(challenge=challenge, difficulty=1 if multiplier == 2 else 2,
                                   goal=5, target=1, remaining=0, timeLimit=0).items():
                patch.append(dict(op="add", path="/state/commissions/offers/4/" + key, value=value))
        commands += [dict(op="workshop", action="reset"), dict(op="wait_frames", value=5),
                     dict(op="workshop_snapshot", action="load", name="starter", patch=patch),
                     dict(op="wait_frames", value=5), dict(op="workshop", action="guide_close")]
        if challenge:
            commands.append(dict(op="workshop", action="commission_accept", index=4))
        commands += [dict(op="workshop", action="start"),
                     dict(op="workshop_snapshot", action="save", name=f"limits_{multiplier}")]
    # A real hard siege with three overlapping clocks, multiple guards and parasols.
    # Seed the roster RNG before starting. No entities or anchors are injected.
    commands += [dict(op="workshop", action="reset"), dict(op="wait_frames", value=5),
        dict(op="workshop_snapshot", action="load", name="starter", patch=[
            dict(op="add", path="/state/completedWaves", value=99),
            dict(op="add", path="/state/difficulty", value=2),
            dict(op="add", path="/state/spawnRandom", value=22092),
            dict(op="add", path="/guideSeenWave", value=99),
            dict(op="add", path="/selectedTimeScale", value=3)]),
        dict(op="wait_frames", value=5), dict(op="workshop", action="guide_close"),
        dict(op="workshop", action="start"),
        dict(op="wait_value", path="workshop.temporalAnchorCount", equals=3, timeout=20),
        dict(op="workshop", action="pause"), dict(op="screenshot", name="dense.png"),
        dict(op="workshop_snapshot", action="save", name="dense"),
        dict(op="workshop", action="save"), dict(op="workshop", action="reload"),
        dict(op="wait_frames", value=4), dict(op="workshop_snapshot", action="save", name="dense_restored"),
        dict(op="assert_state", path="workshop.temporalAnchorCount", equals=3),
        # Each anchor covers a different one of these targets. Bypass guard sharing to test rewinds.
        dict(op="damage_zombie_body", type="ZOMBIE_PRESSURE_GUARD", row=4, damage=10000),
        dict(op="damage_zombie_body", type="ZOMBIE_PRESSURE_GUARD", row=3, damage=10000),
        dict(op="damage_zombie_body", type="ZOMBIE_PRESSURE_SHOOTER", row=4, damage=10000),
        dict(op="workshop_snapshot", action="save", name="dense_damaged"),
        dict(op="workshop", action="pause"),
        # A rewind can restore another clock's windup. Follow the saved anchors, not a global lull.
        dict(op="wait_seconds", value=6.25, timeout=20), dict(op="workshop", action="pause"),
        dict(op="workshop_snapshot", action="save", name="dense_after"),
        dict(op="assert_state", path="workshop.phaseName", equals="assault"), dict(op="quit")]
    path = ROOT / "build/clang-release/autotest/generated/smoke_workshop_spawn_pool.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(dict(name=path.stem, commands=commands), ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(path)


def verify():
    def read(name):
        return json.loads((OUT / (name + ".json")).read_text(encoding="utf-8"))
    assert read("status")["status"] == "passed"
    newcomers = []
    for wave in WAVES:
        plan = read(f"plan_{wave}")["state"]["assaultTypes"]
        before, after = read(f"wave_{wave}")["workshop"], read(f"restored_{wave}")["workshop"]
        spawned = before["spawned"]
        # Summoned backup dancers/imps are outside the frozen primary spawn plan.
        actual = [z["type"] for z in sorted(before["nativeZombies"], key=lambda z: z["id"])
                  if z["type"] in set(plan)]
        assert spawned >= 5 and actual == plan[:spawned], (wave, spawned, actual, plan)
        assert plan.count(plan[4]) == 1 and 0 in actual, (wave, plan)
        if wave == 34:
            assert plan[4] != plan[5] and plan.count(plan[5]) == 1, plan
        if wave in LATE:
            assert [t["name"] for t in before["threats"] if t["wave"] == wave] == [LATE[wave]]
        newcomers.append(plan[4])
        for key in ("assaultTypes", "spawnRandom", "spawned", "remainingSpawns", "nativeZombies"):
            assert before[key] == after[key], (wave, key)
    assert len(set(newcomers)) == len(WAVES), newcomers
    dancer = read("plan_68")["state"]["assaultTypes"][4]
    ice = read("plan_39")["state"]["assaultTypes"][4]
    for multiplier in (1, 2, 3):
        plan = read(f"limits_{multiplier}")["state"]["assaultTypes"]
        # Newly accepted double/triple horde offers turn into elite contracts at this wave.
        assert (plan.count(dancer), plan.count(ice)) == (2, 1), multiplier
        assert len(plan) == len(read("limits_1")["state"]["assaultTypes"])
    dense, restored = read("dense"), read("dense_restored")
    plan = dense["state"]["assaultTypes"]
    assert (plan.count(dancer), plan.count(ice)) == (4, 2)
    anchors = dense["battle"]["temporalAnchors"]
    assert len({a["ownerZombieID"] for a in anchors}) == 3
    assert restored["battle"]["temporalAnchors"] == anchors
    assert dense["state"] == restored["state"]
    targets = [t["zombieID"] for a in anchors for t in a["targets"]]
    assert len(targets) == len(set(targets))
    damaged = {z["id"] for z in read("dense_damaged")["battle"]["zombies"] if z["bodyHealth"] == 0}
    after = {z["id"]: z for z in read("dense_after")["battle"]["zombies"]}
    assert len(damaged) == 3
    for anchor in anchors:
        target, = [t for t in anchor["targets"] if t["zombieID"] in damaged]
        assert after[target["zombieID"]]["bodyHealth"] == target["bodyHealth"], target
    live = [z["type"] for z in dense["battle"]["zombies"]]
    for wave in (54, 56):
        assert live.count(read(f"plan_{wave}")["state"]["assaultTypes"][4]) >= 2, (wave, live)
    print("Workshop native debuts, mixed roster, overlapping guards, parasols and three saved clocks passed.")


if __name__ == "__main__":
    generate() if "--generate" in sys.argv else verify()
