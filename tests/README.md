# Parser tests

- [Framing](frame_test.cpp) checks where a message ends, whether its length and checksum match, and what happens when the input ends mid-message. It also checks how the parser finds the next message after an error.
- [Field reading](message_reader_test.cpp) checks how `MessageReader` splits `tag=value` fields, including empty values, values containing `=`, and malformed tags.
- [Value parsing](parse_test.cpp) checks integers, fixed-point decimals, and single-character fields. The cases include leading and trailing zeros, out-of-range numbers, and invalid input.
- [Decoding](decoder_test.cpp) checks the fields returned by `fix::decode`, error statuses, and how many bytes to skip. It also feeds the same mixed stream in different chunk sizes and compares the results.

## Test data

The decoding tests read small synthetic FIX messages from [data/](data/). Here are descriptions of some test messages:

- [`er_new.fix`](data/er_new.fix) is a valid execution report for a new order.
- [`er_bad_checksum.fix`](data/er_bad_checksum.fix) and [`er_bad_body_length.fix`](data/er_bad_body_length.fix) have deliberately incorrect framing fields.
- [`er_stream.fix`](data/er_stream.fix) mixes valid reports, stray bytes, an unsupported message type, and a partial message at the end.

The files are already in the repository. To regenerate the `er_*.fix` files, run `python3 tools/gen/fixtures.py` from the repository root.

## Run the tests

From the repository root, run the debug preset.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```
