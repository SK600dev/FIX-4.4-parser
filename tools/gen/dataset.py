#!/usr/bin/env python3
"""Generate a binary stream of FIX 4.4 ExecutionReport messages."""

import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from fixtures import execution_report


INSTRUMENTS = (
    ("GAZP", "163.25"),
    ("SBER", "245.5001"),
    ("LKOH", "6800"),
    ("VTBR", "0.02345678"),
)


def report(sequence, *, mixed=False):
    symbol, price = INSTRUMENTS[(sequence - 1) % len(INSTRUMENTS)]
    qty = 100 + sequence % 900
    event = (sequence - 1) % 3
    cum_qty = (0, qty // 2, qty)[event]
    fields = {
        "34": str(sequence),
        "37": f"ORD-{sequence}",
        "11": f"CL-{sequence}",
        "17": f"EXEC-{sequence}",
        "150": ("0", "F", "F")[event],
        "39": ("0", "1", "2")[event],
        "55": symbol,
        "54": "1" if sequence % 2 else "2",
        "44": price,
        "38": str(qty),
        "151": str(qty - cum_qty),
        "14": str(cum_qty),
        "6": price if cum_qty else "0",
    }
    fill = [("31", price), ("32", str(cum_qty))] if cum_qty else ()
    # Place both errors inside each block so the default stream ends with valid frames.
    position = sequence % 200
    return execution_report(
        replace=fields,
        extra=fill,
        checksum_delta=1 if mixed and position == 50 else 0,
        body_length_delta=-1 if mixed and position == 150 else 0,
    )


def write_dataset(output, count, *, mixed=False):
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as directory:
        temporary = Path(directory) / output.name
        with temporary.open("wb") as stream:
            for sequence in range(1, count + 1):
                stream.write(report(sequence, mixed=mixed).encode("ascii"))
        temporary.replace(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="output .fix stream")
    parser.add_argument("--count", type=int, default=1_000_000, help="message count (default: 1000000)")
    parser.add_argument("--mixed", action="store_true",
                        help="corrupt CheckSum at frame 50 and BodyLength at frame 150 of each 200-frame block")
    args = parser.parse_args()
    if args.count < 0:
        parser.error("--count must be non-negative")
    write_dataset(args.output, args.count, mixed=args.mixed)


if __name__ == "__main__":
    main()
