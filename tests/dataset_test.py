#!/usr/bin/env python3
"""Verify the frame count, BodyLength, and CheckSum in a generated dataset."""

import argparse
from pathlib import Path


SOH = b"\x01"
BEGIN = b"8=FIX.4.4\x019="


def check_frame(stream, *, bad_length=False, bad_checksum=False):
    if stream.read(len(BEGIN)) != BEGIN:
        raise ValueError("expected BeginString and BodyLength")

    digits = bytearray()
    while (byte := stream.read(1)) != SOH:
        if not byte.isdigit() or len(digits) == 7:
            raise ValueError("invalid BodyLength")
        digits += byte
    if not digits:
        raise ValueError("empty BodyLength")

    body_length = int(digits) + (1 if bad_length else 0)
    body = stream.read(body_length)
    if len(body) != body_length or not body.endswith(SOH) or b"\x0110=" in body:
        raise ValueError("BodyLength does not match the body")
    if not body.startswith(b"35=8\x01"):
        raise ValueError("expected MsgType 8 at the start of the body")

    trailer = stream.read(7)
    if len(trailer) != 7 or not trailer.startswith(b"10=") or not trailer.endswith(SOH):
        raise ValueError("expected CheckSum at the BodyLength boundary")
    checksum = trailer[3:6]
    expected = (sum(BEGIN) + sum(digits) + sum(SOH) + sum(body) + (1 if bad_checksum else 0)) % 256
    if not checksum.isdigit() or int(checksum) != expected:
        raise ValueError("CheckSum does not match the expected corruption" if bad_checksum else "invalid CheckSum")


def check_dataset(path, count, *, mixed=False):
    with path.open("rb") as stream:
        for number in range(1, count + 1):
            offset = stream.tell()
            try:
                check_frame(stream, bad_length=mixed and number % 200 == 150,
                            bad_checksum=mixed and number % 200 == 50)
            except ValueError as error:
                raise ValueError(f"message {number}, byte {offset}: {error}") from error
        if stream.read(1):
            raise ValueError(f"unexpected bytes after {count} messages")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dataset", type=Path, help="input .fix stream")
    parser.add_argument("--count", type=int, default=1_000_000, help="expected message count (default: 1000000)")
    parser.add_argument("--mixed", action="store_true", help="expect the intentionally corrupted frames")
    args = parser.parse_args()
    if args.count < 0:
        parser.error("--count must be non-negative")
    try:
        check_dataset(args.dataset, args.count, mixed=args.mixed)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{args.dataset}: {error}\n")
    print(f"Validated {args.count:,} messages in {args.dataset}")


if __name__ == "__main__":
    main()
