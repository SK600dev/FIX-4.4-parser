#include <fix/decoder.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

namespace {

constexpr std::int64_t kScale = fix::kDecimalScale;

struct DecimalCase {
    std::string_view input;
    std::int64_t expected;
};

}  // namespace

TEST(ParseDecimal, AcceptsValidValues) {
    constexpr DecimalCase cases[] = {
        {"0", 0},
        {"0.0", 0},
        {"0.", 0},
        {"00.00", 0},
        {"-0.0", 0},
        {"000", 0},
        {"23", 23 * kScale},
        {"23.", 23 * kScale},
        {"163.25", 163 * kScale + 25'000'000},
        {"-12.5", -(12 * kScale + 50'000'000)},
        {"-007.50", -(7 * kScale + 50'000'000)},
        {"0.00000001", 1},
        {"163.2500000000", 163 * kScale + 25'000'000},
        {"0.0000000000", 0},
        {"00000000163.25", 163 * kScale + 25'000'000},
        {"0000000000000000000001", kScale},
        {"9999999999.99999999", 9'999'999'999 * kScale + 99'999'999},
        {"-9999999999.99999999", -(9'999'999'999 * kScale + 99'999'999)},
    };
    for (const auto& c : cases) {
        std::int64_t out = -1;
        EXPECT_TRUE(fix::detail::parse_decimal(c.input, out)) << c.input;
        EXPECT_EQ(out, c.expected) << c.input;
    }
}

TEST(ParseDecimal, RejectsInvalidValues) {
    constexpr std::string_view cases[] = {
        "",
        "-",
        ".",
        "-.",
        "+1",
        "1e5",
        "1.2.3",
        "12a",
        " 12",
        "12 ",
        "--1",
        "99999999999",
        "163.250000001",
        "163.25000000x",
        "0.000000001",
    };
    for (std::string_view input : cases) {
        std::int64_t out = 42;
        EXPECT_FALSE(fix::detail::parse_decimal(input, out)) << input;
        EXPECT_EQ(out, 42) << "output must stay untouched: " << input;
    }
}

TEST(ParseUint, AcceptsValidValues) {
    std::uint64_t out = 0;
    EXPECT_TRUE(fix::detail::parse_uint("0", out));
    EXPECT_EQ(out, 0u);
    EXPECT_TRUE(fix::detail::parse_uint("7", out));
    EXPECT_EQ(out, 7u);
    EXPECT_TRUE(fix::detail::parse_uint("0042", out));
    EXPECT_EQ(out, 42u);
    EXPECT_TRUE(fix::detail::parse_uint("9999999999999999999", out));
    EXPECT_EQ(out, 9'999'999'999'999'999'999u);
}

TEST(ParseUint, RejectsInvalidValues) {
    constexpr std::string_view cases[] = {"", "-1", "+1", "1.0", "12a", "99999999999999999999"};
    for (std::string_view input : cases) {
        std::uint64_t out = 42;
        EXPECT_FALSE(fix::detail::parse_uint(input, out)) << input;
        EXPECT_EQ(out, 42u) << input;
    }
}

TEST(ParseChar, AcceptsSingleChar) {
    char out = '\0';
    EXPECT_TRUE(fix::detail::parse_char("F", out));
    EXPECT_EQ(out, 'F');
}

TEST(ParseChar, RejectsOtherLengths) {
    char out = '?';
    EXPECT_FALSE(fix::detail::parse_char("", out));
    EXPECT_FALSE(fix::detail::parse_char("FF", out));
    EXPECT_EQ(out, '?');
}
