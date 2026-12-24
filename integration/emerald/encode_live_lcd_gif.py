#!/usr/bin/env python3
"""Turn a continuous, lossless 12-fps GBA LCD recording into an exact GIF.

Reject scaling, discarded decoded frames, inexact palette reductions and stale
output. Identical adjacent frames can share a single timed GIF frame.
"""
import argparse
from array import array
from hashlib import sha256
from pathlib import Path
import subprocess

from PIL import Image

SIZE = (240, 160)
FPS = 12
FRAME_BYTES = SIZE[0] * SIZE[1] * 3


def frames_from_video(source):
    metadata = subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
        "stream=width,height,r_frame_rate", "-of", "csv=p=0", str(source),
    ], text=True).strip()
    if metadata != "240,160,12/1":
        raise ValueError("expected unscaled 240x160 12-fps LCD recording, got " + metadata)
    with subprocess.Popen([
        "ffmpeg", "-hide_banner", "-loglevel", "error", "-i", str(source),
        "-map", "0:v:0", "-fps_mode", "passthrough", "-an", "-f", "rawvideo",
        "-pix_fmt", "rgb24", "pipe:1",
    ], stdout=subprocess.PIPE) as proc:
        while data := proc.stdout.read(FRAME_BYTES):
            if len(data) != FRAME_BYTES:
                raise ValueError("partial LCD frame")
            yield data
        if proc.wait():
            raise ValueError("unable to decode LCD recording")


def encode(frames, destination):
    destination = Path(destination)
    destination.unlink(missing_ok=True)
    temp = destination.with_suffix(".part.gif")
    temp.unlink(missing_ok=True)
    images, counts, digests = [], array("I"), []
    previous = None
    for frame in frames:
        if len(frame) != FRAME_BYTES:
            raise ValueError("invalid LCD frame length")
        if frame == previous:
            counts[-1] += 1
            continue
        rgb = Image.frombytes("RGB", SIZE, frame)
        indexed = rgb.quantize(colors=256, method=Image.Quantize.MEDIANCUT,
                               dither=Image.Dither.NONE)
        if indexed.convert("RGB").tobytes() != frame:
            raise ValueError("LCD frame cannot be represented exactly in GIF")
        images.append(indexed)
        counts.append(1)
        digests.append(sha256(frame).digest())
        previous = frame
    if len(images) < 2 or sum(counts) < FPS:
        raise ValueError("LCD recording is too short or static")
    durations, frame_no = [], 0
    for count in counts:
        start_cs = round(frame_no * 100 / FPS)
        frame_no += count
        durations.append(10 * (round(frame_no * 100 / FPS) - start_cs))
    try:
        images[0].save(temp, save_all=True, append_images=images[1:], duration=durations,
                       loop=0, optimize=False, disposal=2, include_color_table=True)
        with Image.open(temp) as decoded:
            if decoded.n_frames != len(images) or decoded.size != SIZE:
                raise ValueError("GIF lost LCD frames or geometry")
            for i, (digest, ms) in enumerate(zip(digests, durations)):
                decoded.seek(i)
                if sha256(decoded.convert("RGB").tobytes()).digest() != digest:
                    raise ValueError("GIF changed LCD pixels in frame %d" % i)
                if decoded.info.get("duration") != ms:
                    raise ValueError("GIF changed LCD timing in frame %d" % i)
        temp.replace(destination)
    finally:
        temp.unlink(missing_ok=True)
    return frame_no, len(images)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.unlink(missing_ok=True)
    captured, encoded = encode(frames_from_video(args.input), args.output)
    print(f"LCD recording: {captured} frames; {encoded} exact-pixel GIF frames")


if __name__ == "__main__":
    main()
