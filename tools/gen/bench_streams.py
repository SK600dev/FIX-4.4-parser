"""Derive short, long and shuffled benchmark streams from the clean F3 dataset."""

import argparse
import mmap
import random
import re
from pathlib import Path
from tempfile import TemporaryDirectory


def read_frames(source):
    frames = []
    with source.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
        start = 0
        # The dataset generator emits text fields and a three-digit trailer.
        for trailer in re.finditer(rb"\x0110=\d{3}\x01", data):
            frame = data[start:trailer.end()]
            if not frame.startswith(b"8=FIX.4.4\x019="):
                raise ValueError(f"missing frame header at byte {start}")
            frames.append(frame)
            start = trailer.end()
        if start != len(data):
            raise ValueError(f"incomplete frame at byte {start}")
    return frames


def write_subsets(directory, frames, suffix=""):
    short_path = directory / f"execution_reports_short{suffix}.fix"
    long_path = directory / f"execution_reports_long{suffix}.fix"
    with short_path.open("wb") as short, long_path.open("wb") as long:
        for frame in frames:
            target = long if b"\x0131=" in frame else short
            target.write(frame)


def write_variants(source, seed):
    frames = read_frames(source)
    with TemporaryDirectory(dir=source.parent) as temporary:
        directory = Path(temporary)
        write_subsets(directory, frames)
        random.Random(seed).shuffle(frames)
        write_subsets(directory, frames, "_shuffled")
        with (directory / "execution_reports_shuffled.fix").open("wb") as shuffled:
            shuffled.writelines(frames)
        if (directory / source.name).exists():
            raise ValueError("source name collides with a generated variant")
        for path in directory.iterdir():
            path.replace(source.with_name(path.name))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="clean execution_reports.fix from dataset.py")
    parser.add_argument("--seed", type=int, default=44, help="shuffle seed (default: 44)")
    args = parser.parse_args()
    try:
        write_variants(args.source, args.seed)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{args.source}: {error}\n")
