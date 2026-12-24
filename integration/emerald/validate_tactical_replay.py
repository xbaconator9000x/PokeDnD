"""Verify battle-owned native input, actual map motion, and stock field return."""
import csv
import hashlib
import struct
import sys
import zlib
from pathlib import Path
from validate_fighter_goblin import validate
from validate_native_lcd import verify_png

MARKER = "PASS: native Fighter Goblin tactical menu preview cancel and return"
GIF_NAME = "native-fighter-goblin.gif"
MIN_GIF_FRAMES = 6
# Witness only the actual command strip, not actor/terrain or changing HP bars.
HUD_X, HUD_Y, HUD_W, HUD_H = 16, 120, 216, 32
MIN_HUD_PIXELS = 64
ITEM_MOVE, ITEM_ATTACK = 0, 1
EVENT_PREVIEW_ATTACK = 3

def fields(path):
    with path.open(newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != len({row["label"] for row in rows}):
        raise ValueError("duplicate native tactical sample")
    result = {row["label"]: {k: int(v) for k, v in row.items() if k != "label"} for row in rows}
    if any(not 0 <= value <= 0xFFFFFFFF for row in result.values() for value in row.values()):
        raise ValueError("native tactical witness out of bounds")
    return result

def byte(n, i):
    return (n >> (i * 8)) & 255

def check(rows):
    start, preview, cancel, commit, moved, target, abort, hit = [rows[k] for k in (
        "fg-start", "tactic-move-preview", "tactic-move-cancel", "tactic-move-confirm",
        "fg-moved", "tactic-strike-preview", "tactic-strike-cancel", "fg-attack-1")]
    for before, p, c, mode in ((start, preview, cancel, 1), (moved, target, abort, 2)):
        if byte(p["menu"],0) != mode or byte(c["menu"],0) != 0 or byte(c["event"],0) != 4:
            raise ValueError("tactical preview/cancel did not enter and leave its native mode")
        if any(before[k] != row[k] for k in ("budget","world") for row in (p,c)):
            raise ValueError("tactical preview or cancellation changed resources or the player map tile")
    if (byte(preview["menu"],2) == byte(start["budget"],2)
        or byte(commit["event"],0) != 5 or byte(commit["event"],1) != 1
        or byte(start["budget"],0) != byte(commit["budget"],0) + 1
        or byte(start["budget"],1) != byte(commit["budget"],1)
        or byte(start["budget"],2) != byte(commit["budget"],2) + 1
        or (start["world"] & 0xffff) != (commit["world"] & 0xffff) + 1
        or start["world"] >> 16 != commit["world"] >> 16):
        raise ValueError("native Move confirmation did not spend one tile and move the actual player")
    if (byte(preview["menu"],1) != ITEM_MOVE or byte(cancel["menu"],1) != ITEM_MOVE
        or byte(target["menu"],1) != ITEM_ATTACK or byte(abort["menu"],1) != ITEM_ATTACK
        or byte(target["event"],0) != EVENT_PREVIEW_ATTACK):
        raise ValueError("tactical previews did not come from the Move and Attack menu items")
    if (byte(hit["event"],0) != 6 or byte(hit["event"],2) != 1
        or not 1 <= byte(hit["event"],3) <= 20
        or byte(abort["budget"],1) != byte(hit["budget"],1) + 1
        or abort["world"] != hit["world"]
        or byte(abort["budget"],0) != byte(hit["budget"],0)):
        raise ValueError("native Strike confirmation did not spend one action and roll a d20")

def decode_rgb(data):
    """Decode an 8-bit 240x160 PNG into 160 rows of packed RGB bytes."""
    verify_png(data)
    offset, idat, palette = 8, [], b""
    color = None
    while offset < len(data):
        size = struct.unpack_from(">I", data, offset)[0]
        kind = data[offset + 4:offset + 8]
        payload = data[offset + 8:offset + 8 + size]
        if kind == b"IHDR":
            depth, color = payload[8], payload[9]
        elif kind == b"PLTE":
            palette = payload
        elif kind == b"IDAT":
            idat.append(payload)
        offset += 12 + size
    if depth != 8 or color not in (2, 3, 6):
        raise ValueError("unsupported LCD PNG pixel format for tactical comparison")
    bpp = {2: 3, 3: 1, 6: 4}[color]
    stride = 240 * bpp
    raw = zlib.decompress(b"".join(idat))
    rows, prior = [], bytearray(stride)
    for y in range(160):
        base = y * (stride + 1)
        mode = raw[base]
        line = bytearray(raw[base + 1:base + 1 + stride])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prior[i]
            c = prior[i - bpp] if i >= bpp else 0
            if mode == 1:
                line[i] = (line[i] + a) & 255
            elif mode == 2:
                line[i] = (line[i] + b) & 255
            elif mode == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif mode == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prior = line
        if color == 3:
            line = b"".join(palette[3 * v:3 * v + 3] for v in line)
        elif color == 6:
            line = b"".join(bytes(line[i:i + 3]) for i in range(0, stride, 4))
        rows.append(bytes(line))
    return rows


def hud_difference(first, second):
    """Count differing pixels inside the tactical overlay window."""
    count = 0
    for y in range(HUD_Y, HUD_Y + HUD_H):
        a, b = first[y], second[y]
        for x in range(HUD_X, HUD_X + HUD_W):
            if a[3 * x:3 * x + 3] != b[3 * x:3 * x + 3]:
                count += 1
    return count


def check_lcd(path):
    names = {"menu": "30-fighter-goblin-encounter.png",
             "move": "30a-fighter-goblin-move-preview.png",
             "cancel": "30c-fighter-goblin-cancel.png",
             "target": "30d-fighter-goblin-target.png",
             "result": "31-fighter-goblin-action.png"}
    frames, digests = {}, set()
    for key, filename in names.items():
        data = (path / filename).read_bytes()
        digests.add(hashlib.sha256(data).hexdigest())
        frames[key] = decode_rgb(data)
    if len(digests) != len(names):
        raise ValueError("tactical menu, preview, cancel, target and result LCD checkpoints repeat")
    for first, second in (("menu", "move"), ("move", "cancel"), ("cancel", "target"),
                          ("menu", "target"), ("target", "result")):
        if hud_difference(frames[first], frames[second]) < MIN_HUD_PIXELS:
            raise ValueError("tactical HUD did not visibly change between %s and %s LCD frames"
                             % (first, second))


def gif_frame_count(data):
    """Count image frames of a structurally complete GIF; reject anything else."""
    try:
        if data[:6] not in (b"GIF87a", b"GIF89a") or struct.unpack_from("<HH", data, 6) != (240, 160):
            raise ValueError("native Fighter vs Goblin GIF is not a 240x160 GIF")
        flags, pos, frames = data[10], 13, 0
        if flags & 0x80:
            pos += 3 * (2 << (flags & 7))

        def skip_blocks(at):
            while data[at]:
                at += data[at] + 1
            return at + 1

        while True:
            block = data[pos]
            pos += 1
            if block == 0x3B:
                return frames
            if block == 0x21:
                pos = skip_blocks(pos + 1)
            elif block == 0x2C:
                local = data[pos + 8]
                pos += 9
                if local & 0x80:
                    pos += 3 * (2 << (local & 7))
                pos = skip_blocks(pos + 1)
                frames += 1
            else:
                raise ValueError("corrupt native Fighter vs Goblin GIF")
    except (IndexError, struct.error) as error:
        raise ValueError("truncated native Fighter vs Goblin GIF") from error


def check_gif(path):
    if gif_frame_count((path / GIF_NAME).read_bytes()) < MIN_GIF_FRAMES:
        raise ValueError("continuous native GIF has too few distinct frames")


def main(path):
    validate(path)
    check(fields(path / "runtime-tactical.csv"))
    check_lcd(path)
    check_gif(path)
    print(MARKER)

if __name__ == "__main__":
    try:
        main(Path(sys.argv[1]))
    except (ValueError, KeyError, OSError) as error:
        raise SystemExit("FAIL: " + str(error)) from error
