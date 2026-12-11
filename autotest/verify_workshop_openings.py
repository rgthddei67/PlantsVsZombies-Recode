"""Generate and check two legal, commission-free openings on a fresh hard workshop."""
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1] / "build/clang-release/autotest"
OPENINGS = ("economy", "dispatch")


def generate(style):
    commands = []

    def op(kind, **fields):
        commands.append(dict(op=kind, **fields))

    def act(action, **fields):
        op("workshop", action=action, **fields)

    def attempt(action, **fields):
        # These are spending priorities. The game enforces cost, unlock, cooldown and occupancy.
        op("try_workshop_purchase", action=action, **fields)

    def build(index, kind):
        attempt("build", index=index, type=kind)

    def line(index, row, kind="grower", ammo=0):
        build(index, kind)
        attempt("wire_power", index=index, value=40)
        build(index + 1, "feeder")
        attempt("filter", index=index + 1, value=ammo)
        attempt("route", index=index + 1, value=row - 1)

    def plant(row, column, kind):
        attempt("plant", index=row - 1, value=column - 1, type=kind)

    def battery():
        build(149, "battery")
        attempt("wire_power", index=149, value=-2)

    def solar_investment(wave):
        for index in [7, 27, 67, 87]:
            build(index, "solar")
        if wave >= 3:
            for index in [0, 20, 7, 27, 67, 87]:
                attempt("upgrade_machine", index=index)

    op("wait_frames", value=80)
    op("click", target="main_menu_workshop", hold_frames=6)
    op("wait_frames", value=8)
    op("click", target="message_box_button", index=2, hold_frames=6)
    op("wait_frames", value=6)
    op("assert_state", path="workshop.difficulty", equals=2)
    for row in range(5 if style == "economy" else 4):
        index = row * 20 + 2
        act("build", index=index, type="grower")
        act("wire_power", index=index, value=40)
        act("build", index=index + 1, type="feeder")
    if style == "economy":
        for index in (7, 27):
            act("build", index=index, type="solar")
    else:
        # The first wave only enters the upper three lanes. Invest the fifth line's budget in collectors.
        for index in (7, 27, 67, 87):
            act("build", index=index, type="solar")
    op("set_timescale", value=3)

    for wave in range(1, 9):
        if wave > 1:
            for _ in range(4):
                act("guide_close")
                op("wait_frames", value=3)
            attempt("fill_power")
        if style == "dispatch" and wave >= 2:
            line(82, 5)
            line(5, (5, 2, 4, 2, 4, 1, 5, 2)[wave - 1])
            if wave == 6:
                plant(1, 4, "wallnut")
        if wave == 8:
            # Tall-nuts can catch carried enemies that have already passed the outer column.
            for row, column in ((5, 2), (2, 4), (1, 2), (5, 4)):
                plant(row, column, "tallnut")
        if wave >= 3:
            for row in (2, 4, 5, 1, 3):
                plant(row, 6, "wallnut")
        if wave >= 2:
            plant(2, 2, "pea")
        if wave >= 3:
            plant(4, 2, "pea")
            line(68, 4)
        if wave >= 4:
            plant(1, 2, "pea")
            line(8, 1)
        if wave >= 5:
            for row in (1, 3, 5, 4, 2):
                plant(row, 5, "wallnut")
            battery()
            attempt("fill_power")
        if wave >= 6:
            # Melon splash supports adjacent lanes behind the nut line.
            line(100, 1, "melon_grower", 3)
            plant(1, 1, "melon")
            plant(5, 2, "pea")
        if wave >= 7:
            line(120, 5, "melon_grower", 3)
            plant(5, 1, "melon")
            for row in (5, 3, 1, 2, 4):
                plant(row, 4, "tallnut" if wave == 8 else "wallnut")
        act("start")
        op("wait_seconds", value=8)
        if style == "dispatch" and wave == 1:
            line(5, 5)
        if wave <= 4:
            solar_investment(wave)
        if wave >= 6:
            plant(1, 1, "melon")
        if wave >= 7:
            plant(5, 1, "melon")
        if wave >= 2:
            line(28, 2)
        if wave >= 4:
            line(48, 3)
            plant(3, 2, "pea")
        op("wait_seconds", value=10)
        if style == "dispatch" and wave == 1:
            line(5, 5)
        if wave <= 5:
            solar_investment(wave)
        if wave >= 3:
            for row in (1, 3, 5, 2, 4):
                plant(row, 5, "wallnut")
        if wave >= 4:
            line(88, 5)
        if wave >= 5:
            battery()
            for row in (1, 3, 5, 2, 4):
                plant(row, 3, "pea")  # restore any lost starting shooters
        if wave >= 6:
            plant(1, 1, "melon")
        if wave >= 7:
            plant(5, 1, "melon")
            line(140, 3, "melon_grower", 3)
            plant(3, 1, "melon")
        op("wait_workshop_wave", wave=wave, timeout=90)
        op("workshop_snapshot", action="save", name=f"after{wave}")
    op("quit")
    script = ROOT / "generated" / f"workshop_hard_opening_{style}.json"
    script.parent.mkdir(parents=True, exist_ok=True)
    script.write_text(json.dumps(dict(workshopDifficultyDialog=True, commands=commands), indent=1), encoding="utf-8")
    print(script)


def verify(style):
    out = ROOT / "out" / f"workshop_hard_opening_{style}"
    result = json.loads((out / "status.json").read_bytes())
    assert result["status"] == "passed", result
    for wave in range(1, 9):
        state = json.loads((out / f"after{wave}.json").read_bytes())["state"]
        assert state["difficulty"] == 2 and state["completedWaves"] == wave
        assert state["health"] > 0 and not state["commissions"]["active"]
        assert all(offer["status"] == 0 for offer in state["commissions"]["offers"])
        if wave == 1:
            assert (state["cells"][5]["type"] == "grower") == (style == "dispatch")
    print(f"{style}: cleared wave 8 with {state['health']} base health")


if __name__ == "__main__":
    for opening in OPENINGS:
        (generate if "--generate" in sys.argv else verify)(opening)
