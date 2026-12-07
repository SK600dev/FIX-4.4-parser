#include <benchmark/benchmark.h>

#include <cstdint>
#include <fix/fix.hpp>
#include <fstream>
#include <string>
#include <string_view>

namespace {

void BM_ScalarCleanStream(benchmark::State& state) {
    std::ifstream input(FIX_BENCH_DATASET, std::ios::binary | std::ios::ate);
    const std::streamoff size = input.tellg();
    if (size <= 0) {
        state.SkipWithError("Missing or empty dataset: " FIX_BENCH_DATASET);
        return;
    }
    std::string data(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    if (!input.read(data.data(), size)) {
        state.SkipWithError("Could not read dataset: " FIX_BENCH_DATASET);
        return;
    }

    fix::ExecutionReport report;
    std::int64_t messages = 0;
    for (auto _ : state) {
        std::string_view stream(data);
        while (!stream.empty()) {
            const auto result = fix::decode(stream, report);
            if (result.status != fix::ParseStatus::Ok || result.bytes_consumed == 0 ||
                result.bytes_consumed > stream.size()) {
                state.SkipWithError("Failed to decode clean stream at byte " +
                                    std::to_string(data.size() - stream.size()));
                return;
            }
            benchmark::DoNotOptimize(report);
            stream.remove_prefix(result.bytes_consumed);
            ++messages;
        }
    }
    state.SetItemsProcessed(messages);
    state.SetBytesProcessed(state.iterations() * size);
}

BENCHMARK(BM_ScalarCleanStream)->Unit(benchmark::kMillisecond);

}  // namespace
