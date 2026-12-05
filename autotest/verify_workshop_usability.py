"""Check workshop usability evidence after the visible input/cooldown scenario."""
import json
import sys
from pathlib import Path

from verify_preview_opacity import read_png

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/clang-release/autotest/out/smoke_workshop_usability")


def canonical(value):
    if isinstance(value, dict):
        return {key: canonical(item) for key, item in value.items()}
    if isinstance(value, list):
        if value and all(isinstance(item, dict) and "id" in item for item in value):
            value = sorted(value, key=lambda item: item["id"])
        return [canonical(item) for item in value]
    return value


def read(name):
    return canonical(json.loads((out / (name + ".json")).read_text(encoding="utf-8")))


assert read("status")["status"] == "passed"
_, _, toolbar = read_png(out / "01_toolbar_and_quota.png")
_, _, reset = read_png(out / "01a_power_buttons_behind_dialog.png")
for name, left, width in (("station", 580, 100), ("power tool", 688, 102)):
    # Compare the button skin and label above the crest of the reset dialog.
    pixels = [(x, y) for y in range(132, 158) for x in range(left, left + width)]
    assert any(toolbar(x, y)[0] - toolbar(x, y)[2] > 55 for x, y in pixels), f"missing {name} label before dialog"
    assert all(reset(x, y) == toolbar(x, y) for x, y in pixels), f"opening the dialog changed the {name} button"
# The quota dialog covers the lower edge of the Guide button, leaving the upper book icon visible.
_, _, dialog = read_png(out / "01b_large_quota_hit.png")
book_columns = range(384, 405)  # Guide icon in the eight-button toolbar
book = [(x, y) for y in range(60, 74) for x in book_columns if toolbar(x, y)[0] - toolbar(x, y)[2] > 55]
assert len(book) >= 40, "expected visible gold book strokes before opening the dialog"
assert all(dialog(x, y) == toolbar(x, y) for x, y in book), "opening the dialog erased the exposed Guide icon"
assert all(dialog(x, y) == dialog(470, y) for y in range(76, 80) for x in book_columns), "icon drawn over the dialog"
first = read("warning_first")["workshop"]
held = read("warning_held")["workshop"]
assert first["materialNoticeCount"] == held["materialNoticeCount"], "persistent mismatch repeatedly notified"
assert first["materialWarnings"][3] and first["materialWarnings"][3] == held["materialWarnings"][3]
cooldown = read("cooldown")
for name in ("cooldown_paused", "cooldown_restored", "rejected_plant"):
    assert read(name) == cooldown, f"{name} advanced cooldown, charged sun, or changed native combat"
assert cooldown["state"]["plantCooldowns"]["wallnut"] == 25
assert cooldown["state"]["plantCooldowns"]["pea"] == 7.5
after = read("expired_pea")
assert after["state"]["plantCooldowns"]["pea"] == 7.5
assert 0 < after["state"]["plantCooldowns"]["wallnut"] < 25
finished = read("finished")["workshop"]
assert finished["resourcesReady"] and not finished["saveFailed"]
assert not finished["configOpen"] and not finished["modalOpen"]
assert not finished["plantCooldowns"]
assert len(list(out.glob("*.png"))) == 12
print("Workshop usability: card clicks, double-click, mismatch deduplication, combat cooldown and exact restore passed")
