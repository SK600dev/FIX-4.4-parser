#!/usr/bin/env python3
"""Writes ExecutionReport fixtures for tests/decoder_test.cpp into tests/data/.

Usage: python3 tools/gen/fixtures.py [out_dir]
"""
import os
import sys

SOH = "\x01"

HEADER = [("35", "8"), ("49", "BROKER"), ("56", "CLIENT"), ("34", "7"),
          ("52", "20261129-09:00:00.000")]
BODY = [("37", "ORD-2001"), ("11", "CL-77"), ("17", "EXEC-9"), ("150", "0"), ("39", "0"),
        ("55", "GAZP"), ("54", "2"), ("40", "2"), ("44", "163.25"), ("38", "500"),
        ("151", "500"), ("14", "0"), ("6", "0"), ("60", "20261129-09:00:00")]


def frame(fields, body_length_delta=0, checksum_delta=0):
    body = "".join(f"{tag}={value}{SOH}" for tag, value in fields)
    message = f"8=FIX.4.4{SOH}9={len(body.encode()) + body_length_delta}{SOH}{body}"
    checksum = (sum(message.encode()) + checksum_delta) % 256
    return f"{message}10={checksum:03d}{SOH}"


def execution_report(replace=None, drop=(), extra=(), reorder=None, **frame_args):
    replace = replace or {}
    fields = [(tag, replace.get(tag, value)) for tag, value in HEADER + BODY if tag not in drop]
    fields += list(extra)
    if reorder:
        fields = reorder(fields)
    return frame(fields, **frame_args)


def fixtures():
    er = execution_report
    return {
        "er_new.fix": er(),
        "er_unknown_tags.fix": er(extra=[("207", "MOEX"), ("9999", "custom"), ("5000", "x")]),
        "er_negative_price.fix": er(
            replace={"44": "-12.5", "150": "F", "39": "2", "14": "500", "151": "0"},
            extra=[("31", "-12.5"), ("32", "500")]),
        "er_bad_checksum.fix": er(checksum_delta=1),
        "er_bad_body_length.fix": er(body_length_delta=-3),
        "er_unsupported_type.fix": er(replace={"35": "D"}),
        "er_empty_msgtype.fix": er(replace={"35": ""}),
        "er_missing_exec_id.fix": er(drop=("17",)),
        "er_bad_tag.fix": er(extra=[("5x1", "oops")]),
        "er_price_trailing_zeros.fix": er(replace={"44": "163.2500000000"}),
        "er_price_leading_zeros.fix": er(replace={"44": "00000000163.25"}),
        "er_empty_text.fix": er(extra=[("58", "")]),
        "er_empty_order_id.fix": er(replace={"37": ""}),
        "er_empty_price.fix": er(replace={"44": ""}),
        "er_msgtype_not_third.fix": er(reorder=lambda f: f[1:3] + f[:1] + f[3:]),
        "er_duplicate_tag.fix": er(extra=[("55", "SBER")]),
        "er_stream.fix": (er() + "garbage!!" + er(replace={"37": "ORD-2002"})
                          + er(replace={"35": "D"}) + er(replace={"37": "ORD-2003"})
                          + er(replace={"37": "ORD-2004"})[:40]),
    }


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests", "data")
    for name, data in fixtures().items():
        with open(os.path.join(out_dir, name), "wb") as out:
            out.write(data.encode())


if __name__ == "__main__":
    main()
