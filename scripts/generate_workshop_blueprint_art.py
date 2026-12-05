"""Bake the two ImageGen accessories into the classic rigs and render their catalog portraits."""
import argparse
import hashlib
from io import BytesIO
import json
import math
from pathlib import Path
import xml.etree.ElementTree as ET

from PIL import Image, ImageChops, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
RES = ROOT / "build/clang-release/resources"
PARTS = RES / "image/reanim"
CARDS = RES / "image/PlantImage"
LOCK = Path(__file__).with_suffix(".sha256.json")
inputs = set()
outputs = {}


def read_image(path):
    inputs.add(path)
    with Image.open(path) as image:
        return image.convert("RGBA")


def accessory(name):
    image = read_image(ROOT / "scripts/assets" / ("workshop_" + name + "_source.png"))
    return image.crop(image.getchannel("A").point(lambda a: 255 if a >= 24 else 0).getbbox())


def read_rig(name):
    path = RES / "reanim" / (name + ".reanim")
    inputs.add(path)
    return ET.fromstring("<root>" + path.read_text(encoding="utf-8-sig") + "</root>")


def spring_body(body, boot, height):
    # Keep the native eye/brow registration and plant its jaw inside the upper collar.
    foot_y = body.height - height - 2
    head = body.copy()
    mask = Image.new("L", body.size)
    draw = ImageDraw.Draw(mask)
    draw.rectangle((0, 0, body.width, foot_y - 3), fill=255)
    draw.ellipse((3, foot_y - 17, body.width - 3, foot_y + 10), fill=255)
    head.putalpha(ImageChops.multiply(body.getchannel("A"), mask))
    head.alpha_composite(boot.resize((84, height), Image.Resampling.LANCZOS), (1, foot_y))
    return head


def basis(t):
    kx = math.radians(float(t.get("kx", 0)))
    ky = math.radians(float(t.get("ky", 0)))
    sx, sy = float(t.get("sx", 1)), float(t.get("sy", 1))
    return math.cos(kx) * sx, -math.sin(ky) * sy, math.sin(kx) * sx, math.cos(ky) * sy


def deep_ice(ice):
    """Shift the classic cyan ice into indigo while retaining its painted highlights and alpha."""
    hue, saturation, value = ice.convert("RGB").convert("HSV").split()
    hue = hue.point(lambda h: (h + 25) % 256 if 115 <= h <= 180 else h)
    tinted = Image.merge("HSV", (hue, saturation, value)).convert("RGBA")
    tinted.putalpha(ice.getchannel("A"))
    return tinted


def rebase_head(rig, padding):
    # The forehead stays on its original pivot throughout recoil and the blink overlay.
    track = next(t for t in rig.findall("track") if t.findtext("name") == "anim_face")
    state = {}
    for frame in track.findall("t"):
        state.update({p.tag: p.text for p in frame})
        _, b, _, d = basis(state)
        for axis, column in (("x", b), ("y", d)):
            prop = frame.find(axis)
            if prop is None:
                prop = ET.SubElement(frame, axis)
            prop.text = f"{float(state[axis]) - column * padding:.4f}"
        if frame.find("i") is not None:
            frame.find("i").text = "IMAGE_REANIM_DEEPWINTERMELON_HEAD"


def portrait(rig, replacements):
    # Render the actual first idle pose at 4x, including independently animated facial parts.
    canvas = Image.new("RGBA", (800, 720))
    for track in rig.findall("track"):
        frame = {p.tag: p.text for p in track.find("t")}
        key = frame.get("i", "")
        if not key or frame.get("f") == "-1":
            continue
        part = replacements.get(key)
        if part is None:
            # Use the on-disk spelling to keep the source lock portable across filesystems.
            stem = key.removeprefix("IMAGE_REANIM_").lower()
            path = next(p for p in PARTS.glob("*.png") if p.stem.lower() == stem)
            part = read_image(path)
        a, b, c, d = [v * 4 for v in basis(frame)]
        tx, ty = float(frame["x"]) * 4 + 200, float(frame["y"]) * 4 + 200
        det = a * d - b * c
        inverse = (d/det, -b/det, (b*ty-d*tx)/det, -c/det, a/det, (c*tx-a*ty)/det)
        canvas.alpha_composite(part.transform(canvas.size, Image.Transform.AFFINE, inverse, Image.Resampling.BICUBIC))
    image = canvas.crop(canvas.getbbox())
    image.thumbnail((135, 110), Image.Resampling.LANCZOS)
    return image


def generate(update_lock):
    squash = read_rig("Squash")
    body = read_image(PARTS / "Squash_body.png")
    boot = accessory("spring_boot")
    ready = spring_body(body, boot, 39)
    outputs[PARTS / "SpringSquash_body.png"] = ready
    outputs[PARTS / "SpringSquash_compressed.png"] = spring_body(body, boot, 25)
    outputs[CARDS / "SpringSquash.png"] = portrait(squash, {"IMAGE_REANIM_SQUASH_BODY": ready})

    melon = read_rig("WinterMelon")
    crown = accessory("glacier_crown")
    face = read_image(PARTS / "WinterMelon_melon.png")
    padding = 30
    head = Image.new("RGBA", (face.width, face.height + padding))
    head.alpha_composite(deep_ice(face), (0, padding))
    head.alpha_composite(crown.resize((51, 37), Image.Resampling.LANCZOS), (7, 0))
    outputs[PARTS / "DEEPWINTERMELON_HEAD.png"] = head
    rebase_head(melon, padding)
    replacements = {"IMAGE_REANIM_DEEPWINTERMELON_HEAD": head}
    # Closed eyelids and the rear/front halves of the moving basket share the new ice palette.
    for suffix in ("blink1", "blink2", "eyebrow", "basket", "basket_overlay"):
        key = "IMAGE_REANIM_DEEPWINTERMELON_" + suffix.upper()
        part = deep_ice(read_image(PARTS / f"WinterMelon_{suffix}.png"))
        outputs[PARTS / ("DEEPWINTERMELON_" + suffix.upper() + ".png")] = part
        replacements[key] = part
        for frame_image in melon.iter("i"):
            if frame_image.text == "IMAGE_REANIM_WINTERMELON_" + suffix.upper():
                frame_image.text = key
    rig_text = "".join(ET.tostring(e, encoding="unicode") for e in melon).rstrip() + "\n"
    outputs[RES / "reanim/DeepWinterMelon.reanim"] = rig_text.encode("utf-8")
    outputs[CARDS / "DeepWinterMelon.png"] = portrait(melon, replacements)

    classic = read_image(PARTS / "WinterMelon_projectile.png")
    charged = Image.new("RGBA", classic.size)
    charged.alpha_composite(classic.resize((46, 37), Image.Resampling.LANCZOS), (4, 10))
    charged.alpha_composite(crown.resize((38, 23), Image.Resampling.LANCZOS), (6, 0))
    outputs[PARTS / "DeepWinterMelon_charged.png"] = charged

    # Verify bytes before updating the workspace, so drift leaves existing assets intact.
    blobs = {}
    for path, item in outputs.items():
        if isinstance(item, bytes):
            blobs[path] = item
        else:
            data = BytesIO()
            item.save(data, format="PNG")
            blobs[path] = data.getvalue()
    hashes = {}
    for path in inputs:
        data = path.read_bytes()
        if path.suffix == ".reanim":
            data = data.replace(b"\r\n", b"\n")  # Git may check out the same XML with Windows newlines.
        hashes[path.relative_to(ROOT).as_posix()] = hashlib.sha256(data).hexdigest()
    hashes.update({p.relative_to(ROOT).as_posix(): hashlib.sha256(data).hexdigest() for p, data in blobs.items()})
    if LOCK.exists() and not update_lock and json.loads(LOCK.read_text()) != hashes:
        raise ValueError("Blueprint art changed; review the sources and outputs before updating the hash lock")
    for path, data in blobs.items():
        path.write_bytes(data)
    LOCK.write_text(json.dumps(hashes, sort_keys=True, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update-lock", action="store_true", help="record a reviewed art revision")
    generate(parser.parse_args().update_lock)
