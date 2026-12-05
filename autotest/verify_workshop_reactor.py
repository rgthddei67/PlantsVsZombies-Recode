"""Compare the native workshop's reactor state across settlement, free reconnection and restart."""
import json
import sys
from pathlib import Path

from verify_preview_opacity import read_png

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/clang-release/autotest/out/smoke_workshop_reactor")


def read(name):
    return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))


def reactor(state):
    return state["cells"][66]["reactor"]


assert read("status")["status"] == "passed"
before = read("two_wells")["state"]
assert read("cancelled_preview")["state"] == before
split = read("split_wells")["state"]
assert reactor(before)["pumps"] == [63, 63] and reactor(split)["pumps"] == [63, 43]
assert before["energy"] - split["energy"] == 100
loose = read("loose_before_start")
assert read("pipe_prompt_cancelled") == loose
skipped = read("pipe_prompt_skipped")
assert skipped["checkpoint"] == loose["state"]
fixed = read("pipe_prompt_repaired")
expected = loose["state"]
reactor(expected)["loose"][0] = False
assert fixed["checkpoint"] == expected
# Both button paths resume solar production before the post-click snapshot.
assert abs(fixed["state"]["energy"] - skipped["state"]["energy"]) < 1
assert fixed["state"]["reactorKits"] == expected["reactorKits"]
prep = read("reconnected")["state"]
assert (reactor(prep)["water"], reactor(prep)["temperature"]) == (38.5, 76.125)
assert prep["reactorKits"] == 4 and reactor(prep)["loose"] == [False, False]
active = read("active")
assert active["checkpoint"] == prep and reactor(active["state"])["power"] > 96
settled = read("settled")["state"]
assert settled["phase"] == 0 and settled["completedWaves"] == 18
assert read("settled_waited")["state"] == settled
assert reactor(settled)["loose"] == [True, False]
repaired = read("repaired_between")["state"]
assert reactor(repaired)["loose"] == [False, False]
assert repaired["reactorKits"] == settled["reactorKits"] == 4
assert read("next_wave")["checkpoint"] == repaired
for key in ("temperature", "water"):
    assert reactor(repaired)[key] == reactor(settled)[key]
assert 0 < reactor(settled)["water"] < 95 and reactor(settled)["temperature"] > 60
assert reactor(read("wreck_check")["state"])["wreck"]
cooling_topics = {"machine:well_pump", "reactor_service_restart"}
assert cooling_topics.isdisjoint(read("legacy_import")["workshop"]["tutorialsSeen"])
assert cooling_topics <= set(read("legacy_catchup")["workshop"]["tutorialsSeen"])
assert "cfg_power" not in read("hot_controls")["workshop"]["configControls"]
hot, blocked = read("hot_repaired")["state"], read("hot_blocked")
assert blocked["checkpoint"] is None and blocked["state"]["phase"] == 0
assert hot["energy"] == blocked["state"]["energy"] and reactor(hot) == reactor(blocked["state"])
cooling = read("offline_cooling")
assert cooling["checkpoint"]["energy"] == hot["energy"] and not cooling["checkpoint"]["cells"][66]["manual"]
assert reactor(cooling["state"])["temperature"] < reactor(hot)["temperature"]
assert reactor(cooling["state"])["water"] > reactor(hot)["water"]
assert reactor(cooling["state"])["power"] == 0 and not reactor(cooling["state"])["wreck"]
dry = read("unpowered_well_state")["workshop"]
assert dry["cells"][40]["branch"]["allocated"] == dry["cells"][63]["processingSpeed"] == 0
assert "状态：井泵断电 · 无法供水" in dry["selectedReasons"]
locked = read("locked_controls")["workshop"]
assert locked["cells"][86]["signal"] and not reactor(locked)["boost"] and "cfg_boost" not in locked["configControls"]
# Check the entire opaque badge, including its text, before and after the upgrade button appears.
_, _, front = read_png(out / "front_heat.png")
_, _, selected = read_png(out / "front_heat_upgrade.png")
background = bytes((104, 51, 32))
badge = [x for x in range(216, 856) if front(x, 577) == background]
assert len(badge) > 100 and badge[-1] == 855, "frontline alarm is missing from its footer slot"
region = [(x, y) for x in range(badge[0], badge[-1] + 1) for y in range(576, 599)]
assert sum(front(x, y)[0] > 200 for x, y in region) > 80, "alarm text is missing"
assert all(front(x, y) == selected(x, y) for x, y in region), "selecting a plant obscured the alarm"
print("Cross-wave carry verified", reactor(settled)["water"], reactor(settled)["temperature"], "kits", repaired["reactorKits"])
