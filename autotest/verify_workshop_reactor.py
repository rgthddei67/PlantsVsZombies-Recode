"""Compare the native workshop's reactor state across settlement, free reconnection and restart."""
import json
import sys
from pathlib import Path

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/clang-release/autotest/out/smoke_workshop_reactor")


def read(name):
    return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))


def reactor(state):
    return state["cells"][66]["reactor"]


assert read("status")["status"] == "passed"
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
print("Cross-wave carry verified", reactor(settled)["water"], reactor(settled)["temperature"], "kits", repaired["reactorKits"])
