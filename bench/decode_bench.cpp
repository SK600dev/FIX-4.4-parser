#include <benchmark/benchmark.h>

#include <cstdint>
#include <fix/fix.hpp>
#include <fstream>
#include <string>
#include <string_view>

namespace {

// Generated text-only frames each have one trailer, including the two damaged F3 cases.
std::int64_t count_frames(std::string_view data) {
    constexpr std::string_view trailer =
        "\x01"
        "10=";
    std::int64_t frames = 0;
    for (auto pos = data.find(trailer); pos != data.npos;
         pos = data.find(trailer, pos + trailer.size())) {
        ++frames;
    }
    return frames;
}

void BM_Scalar(benchmark::State& state, const char* filename, bool mixed = false) {
    const std::string path = std::string(FIX_BENCH_DATA_DIR "/") + filename;
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const std::streamoff size = input.tellg();
    if (size <= 0) {
        state.SkipWithError("Missing or empty dataset: " + path);
        return;
    }
    std::string data(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    if (!input.read(data.data(), size)) {
        state.SkipWithError("Could not read dataset: " + path);
        return;
    }

    const std::int64_t frames = count_frames(data);
    if (frames == 0) {
        state.SkipWithError("No FIX trailers in " + path);
        return;
    }
    // dataset.py corrupts frames 50 and 150 of each 200-frame block (one-based).
    const std::int64_t expected_checksum = mixed ? (frames + 150) / 200 : 0;
    const std::int64_t expected_length = mixed ? (frames + 50) / 200 : 0;
    fix::ExecutionReport report;
    while (state.KeepRunningBatch(frames)) {
        std::int64_t messages = 0;
        std::int64_t bad_checksum = 0;
        std::int64_t bad_length = 0;
        std::string_view stream(data);
        while (!stream.empty()) {
            const auto result = fix::decode(stream, report);
            ++messages;
            if (result.bytes_consumed == 0 || result.bytes_consumed > stream.size()) {
                state.SkipWithError("Invalid bytes_consumed at byte " +
                                    std::to_string(data.size() - stream.size()));
                return;
            }
            if (result.status != fix::ParseStatus::Ok) {
                if (mixed && result.status == fix::ParseStatus::BadChecksum &&
                    messages % 200 == 50) {
                    ++bad_checksum;
                } else if (mixed && result.status == fix::ParseStatus::BadBodyLength &&
                           messages % 200 == 150) {
                    ++bad_length;
                } else {
                    state.SkipWithError("Unexpected decode status at byte " +
                                        std::to_string(data.size() - stream.size()));
                    return;
                }
            }
            benchmark::DoNotOptimize(report);
            stream.remove_prefix(result.bytes_consumed);
        }
        if (messages != frames || bad_checksum != expected_checksum ||
            bad_length != expected_length) {
            state.SkipWithError("Decoded frame or error counts differ from the dataset");
            return;
        }
    }
    state.SetItemsProcessed(state.iterations());
    state.SetBytesProcessed((state.iterations() / frames) * size);
    state.counters["frames/pass"] = static_cast<double>(frames);
}

BENCHMARK_CAPTURE(BM_Scalar, Periodic, "execution_reports.fix")->Name("BM_ScalarCleanStream");
BENCHMARK_CAPTURE(BM_Scalar, Short, "execution_reports_short.fix");
BENCHMARK_CAPTURE(BM_Scalar, ShortShuffled, "execution_reports_short_shuffled.fix");
BENCHMARK_CAPTURE(BM_Scalar, Long, "execution_reports_long.fix");
BENCHMARK_CAPTURE(BM_Scalar, LongShuffled, "execution_reports_long_shuffled.fix");
BENCHMARK_CAPTURE(BM_Scalar, Shuffled, "execution_reports_shuffled.fix");
BENCHMARK_CAPTURE(BM_Scalar, MixedErrors, "execution_reports_mixed.fix", true);

}  // namespace
