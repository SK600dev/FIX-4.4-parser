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

## Benchmark datasets

Each dataset is a repeatable stream of one million synthetic `ExecutionReport` messages (about 216 MiB), including new orders, partial fills, and full fills.

- `execution_reports.fix` is the baseline for measuring normal decoding. Expect **1,000,000 `Ok`** results.
- `execution_reports_mixed.fix` measures error handling and recovery. It uses the same reports and frame sizes, with a synthetic 1% error rate. Expect **990,000 `Ok`**, **5,000 `BadChecksum`**, and **5,000 `BadBodyLength`** results. Each damaged frame is followed by a valid report that the decoder should still read.

Run these commands from the repository root to generate the files and check every frame's `BodyLength` and `CheckSum`.

```sh
python3 tools/gen/dataset.py build/data/execution_reports.fix
python3 tests/dataset_test.py build/data/execution_reports.fix

python3 tools/gen/dataset.py build/data/execution_reports_mixed.fix --mixed
python3 tests/dataset_test.py build/data/execution_reports_mixed.fix --mixed
```

For a different dataset size, pass the same `--count` to the generator and checker. In mixed mode, the checker expects a bad checksum at frame 50 and a one-byte-short body length at frame 150 of each 200-frame block. Generated files under `build/` are ignored by Git.

### Scalar decode benchmarks

After generating the two F3 files above, derive the five additional streams, then build and run the suite from the repository root.

```sh
python3 tools/gen/bench_streams.py build/data/execution_reports.fix --seed 44
cmake --preset release -DFIX_BUILD_BENCHMARKS=ON
cmake --build --preset release --target fix_bench
./build/release/bench/fix_bench --benchmark_repetitions=5
```

| Corpus | Original order | Shuffled order | Frames per pass at the default size |
|---|---|---|---:|
| New orders, 22 fields | `BM_Scalar/Short` | `BM_Scalar/ShortShuffled` | 333,334 |
| Partial and full fills, 24 fields including LastPx and LastQty | `BM_Scalar/Long` | `BM_Scalar/LongShuffled` | 666,666 |
| All clean reports | `BM_ScalarCleanStream` | `BM_Scalar/Shuffled` | 1,000,000 |
| Original stream with 1% framing errors | `BM_Scalar/MixedErrors` | — | 1,000,000 |

Each pair contains exactly the same frames, with their original bytes and field order. The shuffle is reproducible with the same seed. All cases read a contiguous buffer sequentially. Each batch decodes the entire buffer with checksum validation. Google Benchmark reports **CPU ns per input frame**, plus frames/s and bytes/s. The mixed case counts damaged frames in the denominator and checks both error types and their expected positions.

For a `perf stat` comparison, use the same CPU and fixed iteration budget for both members of a pair. For example, run each member of the all-reports pair separately (replace CPU 0 if needed).

```sh
for case in BM_ScalarCleanStream BM_Scalar/Shuffled; do
    taskset -c 0 perf stat -e cycles,instructions,branches,branch-misses -- \
        ./build/release/bench/fix_bench --benchmark_filter="^${case}$" --benchmark_min_time=20000000x
done
```

The final batch always completes. Use the printed `Iterations` as the number of input frames when normalizing counters. External `perf stat` includes startup, loading and counting frames once in this fixed-iteration run. Google Benchmark times only the decode batches.

## Run the tests

From the repository root, run the debug preset.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```
