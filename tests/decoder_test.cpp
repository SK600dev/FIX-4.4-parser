#include <fix/decoder.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <ostream>
#include <string>
#include <vector>

namespace {

// TODO: handle large inputs in file.read()
std::string read_file(const std::string& name) {
    std::ifstream file(std::string(FIX_TEST_DATA_DIR) + "/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

struct Decoded {
    std::string data;
    fix::ExecutionReport report;
    fix::ParseResult result{};
};

Decoded decode_file(const std::string& name) {
    Decoded d{read_file(name), {}, {}};
    EXPECT_FALSE(d.data.empty()) << name;
    d.result = fix::decode(d.data, d.report);
    return d;
}

constexpr fix::Price kGazpPrice = 163 * fix::kDecimalScale + 25'000'000;

void expect_single(const std::string& name, fix::ParseStatus status) {
    const Decoded d = decode_file(name);
    EXPECT_EQ(d.result.status, status) << name;
    EXPECT_EQ(d.result.bytes_consumed, d.data.size()) << name;
}

struct Event {
    fix::ParseStatus status;
    std::string order_id;
    bool operator==(const Event&) const = default;
    friend std::ostream& operator<<(std::ostream& os, const Event& e) {
        return os << static_cast<int>(e.status) << ":" << e.order_id;
    }
};

}  // namespace

TEST(Decoder, ParsesExecutionReport) {
    const std::string message = read_file("execution_report.fix");
    ASSERT_FALSE(message.empty());

    fix::ExecutionReport report;
    const fix::ParseResult result = fix::decode(message, report);

    ASSERT_EQ(result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(result.bytes_consumed, message.size());

    EXPECT_EQ(report.header.msg_type, "8");
    EXPECT_EQ(report.header.sender_comp_id, "BROKER");
    EXPECT_EQ(report.header.msg_seq_num, 2u);
    EXPECT_EQ(report.order_id, "ORD-1001");
    EXPECT_EQ(report.exec_type, 'F');
    EXPECT_EQ(report.symbol, "SBER");
    EXPECT_EQ(report.price, 245 * fix::kDecimalScale + 50'000'000);
    EXPECT_EQ(report.cum_qty, 40 * fix::kDecimalScale);
}

TEST(Decoder, ParsesNewOrderReport) {
    const Decoded d = decode_file("er_new.fix");
    ASSERT_EQ(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.result.bytes_consumed, d.data.size());
    EXPECT_EQ(d.report.header.msg_seq_num, 7u);
    EXPECT_EQ(d.report.order_id, "ORD-2001");
    EXPECT_EQ(d.report.exec_type, '0');
    EXPECT_EQ(d.report.side, '2');
    EXPECT_EQ(d.report.symbol, "GAZP");
    EXPECT_EQ(d.report.price, kGazpPrice);
    EXPECT_EQ(d.report.order_qty, 500 * fix::kDecimalScale);
    EXPECT_EQ(d.report.leaves_qty, 500 * fix::kDecimalScale);
    EXPECT_EQ(d.report.cum_qty, 0);
}

TEST(Decoder, SkipsUnknownTags) {
    const Decoded d = decode_file("er_unknown_tags.fix");
    ASSERT_EQ(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.report.symbol, "GAZP");
}

TEST(Decoder, ParsesNegativePrice) {
    const Decoded d = decode_file("er_negative_price.fix");
    ASSERT_EQ(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.report.price, -(12 * fix::kDecimalScale + 50'000'000));
    EXPECT_EQ(d.report.last_px, -(12 * fix::kDecimalScale + 50'000'000));
    EXPECT_EQ(d.report.last_qty, 500 * fix::kDecimalScale);
}

TEST(Decoder, RejectsBadChecksum) {
    expect_single("er_bad_checksum.fix", fix::ParseStatus::BadChecksum);
}

TEST(Decoder, RejectsBadTag) {
    expect_single("er_bad_tag.fix", fix::ParseStatus::BadTag);
}

TEST(Decoder, RejectsMissingRequiredField) {
    expect_single("er_missing_exec_id.fix", fix::ParseStatus::MissingField);
}

TEST(Decoder, RejectsUnsupportedMsgType) {
    expect_single("er_unsupported_type.fix", fix::ParseStatus::UnsupportedMsgType);
}

TEST(Decoder, RejectsEmptyMsgType) {
    expect_single("er_empty_msgtype.fix", fix::ParseStatus::UnsupportedMsgType);
}

TEST(Decoder, BadBodyLengthKeepsPossibleMessageStart) {
    const Decoded d = decode_file("er_bad_body_length.fix");
    EXPECT_EQ(d.result.status, fix::ParseStatus::BadBodyLength);
    EXPECT_GE(d.result.bytes_consumed, d.data.size() - (fix::detail::kBeginStringSize - 1));
    EXPECT_LE(d.result.bytes_consumed, d.data.size());
}

TEST(Decoder, ResynchronizesOnStream) {
    const std::string data = read_file("er_stream.fix");
    ASSERT_FALSE(data.empty());
    const std::string_view stream = data;

    struct Step {
        fix::ParseStatus status;
        std::string order_id;
    };
    std::vector<Step> steps;
    std::size_t off = 0;
    while (off < stream.size()) {
        fix::ExecutionReport report;
        const fix::ParseResult result = fix::decode(stream.substr(off), report);
        steps.push_back({result.status, result.status == fix::ParseStatus::Ok
                                            ? std::string(report.order_id)
                                            : std::string()});
        if (result.status == fix::ParseStatus::NeedMoreData) {
            break;
        }
        ASSERT_GE(result.bytes_consumed, 1u);
        off += result.bytes_consumed;
    }

    using S = fix::ParseStatus;
    ASSERT_EQ(steps.size(), 6u);
    EXPECT_EQ(steps[0].status, S::Ok);
    EXPECT_EQ(steps[0].order_id, "ORD-2001");
    EXPECT_EQ(steps[1].status, S::BadBeginString);
    EXPECT_EQ(steps[2].status, S::Ok);
    EXPECT_EQ(steps[2].order_id, "ORD-2002");
    EXPECT_EQ(steps[3].status, S::UnsupportedMsgType);
    EXPECT_EQ(steps[4].status, S::Ok);
    EXPECT_EQ(steps[4].order_id, "ORD-2003");
    EXPECT_EQ(steps[5].status, S::NeedMoreData);
}

TEST(Decoder, SameResultForAnyChunking) {
    const std::string whole = read_file("er_stream.fix");
    ASSERT_FALSE(whole.empty());

    auto run = [&](std::size_t chunk) {
        std::vector<Event> events;
        std::string buffer;
        std::size_t fed = 0;
        std::size_t off = 0;
        while (true) {
            fix::ExecutionReport report;
            const fix::ParseResult r = fix::decode(std::string_view(buffer).substr(off), report);
            if (r.status == fix::ParseStatus::NeedMoreData) {
                EXPECT_EQ(r.bytes_consumed, 0u);
                if (fed == whole.size()) {
                    break;
                }
                const std::size_t n = std::min(chunk, whole.size() - fed);
                buffer.append(whole, fed, n);
                fed += n;
                continue;
            }
            EXPECT_GE(r.bytes_consumed, 1u);
            off += r.bytes_consumed;
            // Garbage is skipped in steps bounded by the bytes received so far.
            if (r.status == fix::ParseStatus::BadBeginString && !events.empty() &&
                events.back().status == fix::ParseStatus::BadBeginString) {
                continue;
            }
            events.push_back({r.status, r.status == fix::ParseStatus::Ok
                                            ? std::string(report.order_id)
                                            : std::string()});
        }
        return events;
    };

    const std::vector<Event> expected = run(whole.size());
    ASSERT_EQ(expected.size(), 5u);
    for (std::size_t chunk = 1; chunk < whole.size(); ++chunk) {
        EXPECT_EQ(run(chunk), expected) << "chunk " << chunk;
    }
}

// Known bugs (AGENTS.md, 1.4 "Известные баги").

TEST(Decoder, AcceptsPriceTrailingZeros) {
    const Decoded d = decode_file("er_price_trailing_zeros.fix");
    ASSERT_EQ(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.report.price, kGazpPrice);
}

TEST(Decoder, AcceptsPriceLeadingZeros) {
    const Decoded d = decode_file("er_price_leading_zeros.fix");
    ASSERT_EQ(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.report.price, kGazpPrice);
}

TEST(Decoder, RejectsEmptyRequiredValue) {
    expect_single("er_empty_order_id.fix", fix::ParseStatus::BadValue);
}

TEST(Decoder, RejectsEmptyOptionalValue) {
    expect_single("er_empty_text.fix", fix::ParseStatus::BadValue);
}

TEST(Decoder, RejectsDuplicateTag) {
    const Decoded d = decode_file("er_duplicate_tag.fix");
    EXPECT_NE(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.result.bytes_consumed, d.data.size());
}

TEST(Decoder, RejectsMsgTypeNotThird) {
    const Decoded d = decode_file("er_msgtype_not_third.fix");
    EXPECT_NE(d.result.status, fix::ParseStatus::Ok);
    EXPECT_EQ(d.result.bytes_consumed, d.data.size());
}

TEST(Decoder, RejectsEmptyPrice) {
    expect_single("er_empty_price.fix", fix::ParseStatus::BadValue);
}

TEST(Decoder, ReportsMsgTypeWhenUnsupported) {
    const Decoded d = decode_file("er_unsupported_type.fix");
    EXPECT_EQ(d.result.status, fix::ParseStatus::UnsupportedMsgType);
    EXPECT_EQ(d.report.header.msg_type, "D");
}
