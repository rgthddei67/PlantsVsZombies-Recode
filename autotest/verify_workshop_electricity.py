"""Check the visible workshop run using the same documents a player saves and resumes."""
import json
import sys
from pathlib import Path

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/clang-release/autotest/out/smoke_workshop_electricity")


def read(name):
    return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))


def plant_cells(snapshot):
    return {p["id"]: (p["row"], p["column"]) for p in snapshot["battle"]["plants"]}


def check_gust_displacement(before, after):
    # 定身排除自主行走，剩余时间减少证明读档或切换视图后战场确实推进。
    target, = (z for z in before["battle"]["zombies"] if z["paralysisTimer"] > 0)
    current = next(z for z in after["battle"]["zombies"] if z["id"] == target["id"])
    assert 0 < current["paralysisTimer"] < target["paralysisTimer"]
    assert current["x"] == target["x"], "workshop gust displaced a zombie"


assert read("status")["status"] == "passed"
for original, restored in (("tail", "tail_loaded"), ("carry", "carry_waited"),
                           ("carry", "carry_loaded"), ("active", "active_loaded"), ("wind_spread", "wind_loaded")):
    assert read(original) == read(restored), f"{original}: snapshot state changed"

tail, carry, resumed = (read(name) for name in ("tail", "carry", "resumed"))
assert 0 < tail["state"]["tailRemaining"] < 20
assert carry["state"]["phase"] == 0 and carry["state"]["tailRemaining"] == 0
enemies = {z["id"]: z for z in carry["battle"]["zombies"]}
next_wave = {z["id"]: z for z in resumed["battle"]["zombies"]}
assert len(enemies) >= 2 and enemies.keys() <= next_wave.keys()
assert any(next_wave[i]["x"] != z["x"] for i, z in enemies.items()), "carried zombies did not resume"
assert resumed["battleCheckpoint"]["zombies"] == carry["battle"]["zombies"]
assert resumed["checkpoint"]["storedKwh"] == carry["state"]["storedKwh"]

legacy = read("legacy_active")
assert legacy["schemaVersion"] == 14
assert all(legacy[key]["legacyAssault"] for key in ("state", "checkpoint"))
assert legacy["battle"] == tail["battle"] and legacy["battleCheckpoint"] == tail["battleCheckpoint"]
before, active = read("before_reactor"), read("active")
assert before["state"]["storedKwh"] == 2.5 and before["state"]["energy"] == 8660
assert active["checkpoint"] == before["state"], "startup payment changed the retry checkpoint"
assert active["state"]["generatedKwh"] > 0 and active["state"]["spilledKwh"] > 0
assert 180 - 4 < before["state"]["energy"] - active["state"]["energy"] <= 180
assert "晴" in read("forecast")["workshop"]["weatherText"]
assert set(plant_cells(before).values()) == {(row, 2) for row in range(5)}
assert active["battle"]["typhoonGustActive"] and active["battle"]["activeGustPlantMoved"]
assert plant_cells(active) == plant_cells(before), "houseward gust changed the starter formation"
check_gust_displacement(read("before_house_gust"), active)
legacy_formation = plant_cells(read("legacy_formation"))
pending = read("pending_gust")["battle"]
assert pending["typhoonGustActive"] and not pending["activeGustPlantMoved"] and pending["activeGustPlantMoveTimer"] > 0
assert pending["activeGustDirection"] != active["battle"]["activeGustDirection"]
assert read("wind_spread")["battle"]["activeGustPlantMoved"], "restored gust did not reach the plant movement step"
check_gust_displacement(read("pending_gust"), read("wind_spread"))
assert {col for row, col in legacy_formation.values() if row == 0} == {0, 1, 2, 3, 4, 5, 7}
assert plant_cells(read("wind_loaded")) == legacy_formation, "frontward gust or reload changed the legacy formation"
assert all((out / name).stat().st_size > 1000 for name in
           ("facilities.png", "meter.png", "before_purchase.png", "generating.png", "typhoon.png"))
print(f"Verified 5 exact save round trips, {len(enemies)} carried enemies, metered purchases, one nuclear fee and zero gust displacement for plants and zombies in both directions")
