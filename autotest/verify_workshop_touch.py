"""Verify map navigation leaves the base intact and repeated shoveling hits only tapped cells."""
import json
import sys
from pathlib import Path

from verify_preview_opacity import read_png

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/clang-release/autotest/out/smoke_workshop_touch")


def read(name):
    return json.loads((out / (name + ".json")).read_text(encoding="utf-8"))


assert read("status")["status"] == "passed"
_, _, front = read_png(out / "04_front_remove.png")
_, _, dialog = read_png(out / "04a_front_remove_behind_dialog.png")
assert all(front(x, y) == dialog(x, y) for y in range(55, 73) for x in range(473, 579)), "dialog erased the repeat shovel button"
assert read("before_gestures") == read("after_gestures"), "swiping or pinching changed the saved base"
before = read("front_before")["workshop"]["nativePlantsByCell"]
after_pinch = read("front_after_multitouch")["workshop"]["nativePlantsByCell"]
after_shovel = read("front_after_removal")["workshop"]["nativePlantsByCell"]
assert {"1_1", "1_2"} <= before.keys()
assert before.keys() == after_pinch.keys(), "lifting fingers shoveled a plant"
assert after_shovel.keys() == before.keys() - {"1_1", "1_2"}, "repeat shovel removed the wrong plants"
print("Workshop touch: camera gestures preserved the base and repeat shovel removed both selected plants")
