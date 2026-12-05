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
print("Cross-wave carry verified", reactor(settled)["water"], reactor(settled)["temperature"], "kits", repaired["reactorKits"])
