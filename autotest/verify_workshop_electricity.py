"""Check the visible workshop run using the same documents a player saves and resumes."""
import json
import sys
from pathlib import Path

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/clang-release/autotest/out/smoke_workshop_electricity")


def read(name):
    return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))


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
assert legacy["schemaVersion"] == 13
assert all(legacy[key]["legacyAssault"] for key in ("state", "checkpoint"))
assert legacy["battle"] == tail["battle"] and legacy["battleCheckpoint"] == tail["battleCheckpoint"]
before, active = read("before_reactor"), read("active")
assert before["state"]["storedKwh"] == 2.5 and before["state"]["energy"] == 8660
assert active["checkpoint"] == before["state"], "startup payment changed the retry checkpoint"
assert active["state"]["generatedKwh"] > 0 and active["state"]["spilledKwh"] > 0
assert 180 - 4 < before["state"]["energy"] - active["state"]["energy"] <= 180
assert "晴" in read("forecast")["workshop"]["weatherText"]
assert all(p["column"] == 2 for p in before["battle"]["plants"])
assert all(p["column"] == 0 for p in active["battle"]["plants"]), "super typhoon must move each starter two cells"
assert all((out / name).stat().st_size > 1000 for name in
           ("facilities.png", "meter.png", "before_purchase.png", "generating.png", "typhoon.png"))
print(f"Verified 5 exact save round trips, {len(enemies)} carried enemies, metered purchases, one nuclear fee and a two-cell gust")
