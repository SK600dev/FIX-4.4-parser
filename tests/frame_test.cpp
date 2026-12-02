#include <fix/decoder.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>

using namespace std::string_view_literals;

namespace {

std::string with_checksum(std::string_view without_trailer) {
    unsigned sum = 0;
    for (char c : without_trailer) {
        sum += static_cast<unsigned char>(c);
    }
    char trailer[8];
    std::snprintf(trailer, sizeof(trailer), "10=%03u\x01", sum % 256);
    return std::string(without_trailer) + trailer;
}

// Body: "35=8\x01" "49=A\x01" -> 10 bytes.
const std::string kMessage = with_checksum("8=FIX.4.4\x01" "9=10\x01" "35=8\x01" "49=A\x01"sv);

}  // namespace

TEST(Frame, AcceptsValidMessage) {
    const fix::ParseResult r = fix::detail::frame(kMessage);
    EXPECT_EQ(r.status, fix::ParseStatus::Ok);
    EXPECT_EQ(r.bytes_consumed, kMessage.size());
}

TEST(Frame, ConsumesOnlyFirstMessage) {
    const std::string stream = kMessage + kMessage;
    const fix::ParseResult r = fix::detail::frame(stream);
    EXPECT_EQ(r.status, fix::ParseStatus::Ok);
    EXPECT_EQ(r.bytes_consumed, kMessage.size());
}

TEST(Frame, NeedsMoreDataOnEveryPrefix) {
    const std::string_view message = kMessage;
    for (std::size_t n = 0; n < message.size(); ++n) {
        const fix::ParseResult r = fix::detail::frame(message.substr(0, n));
        EXPECT_EQ(r.status, fix::ParseStatus::NeedMoreData) << "prefix " << n;
        EXPECT_EQ(r.bytes_consumed, 0u) << "prefix " << n;
    }
}

TEST(Frame, AcceptsZeroBodyLength) {
    const std::string message = with_checksum("8=FIX.4.4\x01" "9=0\x01"sv);
    const fix::ParseResult r = fix::detail::frame(message);
    EXPECT_EQ(r.status, fix::ParseStatus::Ok);
    EXPECT_EQ(r.bytes_consumed, message.size());
}

TEST(Frame, RejectsOtherBeginString) {
    const std::string message = with_checksum("8=FIX.4.2\x01" "9=10\x01" "35=8\x01" "49=A\x01"sv);
    const fix::ParseResult r = fix::detail::frame(message);
    EXPECT_EQ(r.status, fix::ParseStatus::BadBeginString);
    EXPECT_GE(r.bytes_consumed, 1u);
}

TEST(Frame, RejectsMalformedBodyLength) {
    const std::string cases[] = {
        with_checksum("8=FIX.4.4\x01" "35=8\x01" "49=A\x01"sv),            // no tag 9
        with_checksum("8=FIX.4.4\x01" "9=\x01" "35=8\x01" "49=A\x01"sv),   // empty value
        with_checksum("8=FIX.4.4\x01" "9=1x\x01" "35=8\x01" "49=A\x01"sv), // not a number
        with_checksum("8=FIX.4.4\x01" "9=9\x01" "35=8\x01" "49=A\x01"sv),  // too short
        with_checksum("8=FIX.4.4\x01" "9=11\x01" "35=8\x01" "49=A\x01"sv) + kMessage,  // too long
        "8=FIX.4.4\x01" "9=99999999\x01",                                   // too many digits
    };
    for (const std::string& message : cases) {
        const fix::ParseResult r = fix::detail::frame(message);
        EXPECT_EQ(r.status, fix::ParseStatus::BadBodyLength) << testing::PrintToString(message);
        EXPECT_GE(r.bytes_consumed, 1u) << testing::PrintToString(message);
        EXPECT_LE(r.bytes_consumed, message.size()) << testing::PrintToString(message);
    }
}

TEST(Frame, RejectsBadChecksum) {
    std::string wrong_sum = kMessage;
    wrong_sum[wrong_sum.size() - 2] = wrong_sum[wrong_sum.size() - 2] == '0' ? '1' : '0';
    std::string not_digits = kMessage;
    not_digits[not_digits.size() - 3] = 'x';

    for (const std::string& message : {wrong_sum, not_digits}) {
        const fix::ParseResult r = fix::detail::frame(message);
        EXPECT_EQ(r.status, fix::ParseStatus::BadChecksum) << testing::PrintToString(message);
        EXPECT_EQ(r.bytes_consumed, message.size()) << testing::PrintToString(message);
    }
}

TEST(NextMessageStart, FindsNextPrefix) {
    const std::string stream = "8=FIX.4.4\x01garbage" + kMessage;
    EXPECT_EQ(fix::detail::next_message_start(stream), stream.size() - kMessage.size());
}

TEST(NextMessageStart, KeepsTruncatedPrefixAtTail) {
    EXPECT_LE(fix::detail::next_message_start("xxxxxxxxxxxxxxxxxxx8=FI"sv), 19u);
    EXPECT_LE(fix::detail::next_message_start("xxxxxxxxxxxxxxxxxxx8"sv), 19u);
}

TEST(NextMessageStart, AlwaysSkipsAtLeastOneByte) {
    EXPECT_GE(fix::detail::next_message_start("8"sv), 1u);
    EXPECT_GE(fix::detail::next_message_start("8=FIX"sv), 1u);
}

TEST(NextMessageStart, SkipsTailWithoutPossiblePrefix) {
    EXPECT_EQ(fix::detail::next_message_start("xxxxxxxxxxxxxxxxxxxxxx"sv), 22u);
    EXPECT_EQ(fix::detail::next_message_start("xxxxxxxxxxxxxxxxxxx8=FI"sv), 19u);
    EXPECT_EQ(fix::detail::next_message_start("xxxxxx"sv), 6u);
    EXPECT_EQ(fix::detail::next_message_start("x8=bad"sv), 6u);
    EXPECT_EQ(fix::detail::next_message_start("x8=bad8=FI"sv), 6u);
}
