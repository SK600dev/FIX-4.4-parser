#include <fix/decoder.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

using namespace std::string_view_literals;

TEST(MessageReader, ReadsFieldsInOrder) {
    fix::detail::MessageReader reader("35=8\x01" "55=GAZP\x01" "150=F\x01"sv);
    std::uint32_t tag = 0;
    std::string_view value;

    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_EQ(tag, 35u);
    EXPECT_EQ(value, "8");
    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_EQ(tag, 55u);
    EXPECT_EQ(value, "GAZP");
    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_EQ(tag, 150u);
    EXPECT_EQ(value, "F");

    EXPECT_FALSE(reader.next(tag, value));
    EXPECT_TRUE(reader.at_end());
}

TEST(MessageReader, EmptyMessageIsAtEnd) {
    fix::detail::MessageReader reader(""sv);
    std::uint32_t tag = 0;
    std::string_view value;
    EXPECT_FALSE(reader.next(tag, value));
    EXPECT_TRUE(reader.at_end());
}

TEST(MessageReader, ReturnsEmptyValue) {
    fix::detail::MessageReader reader("58=\x01"sv);
    std::uint32_t tag = 0;
    std::string_view value = "x";
    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_EQ(tag, 58u);
    EXPECT_TRUE(value.empty());
    EXPECT_TRUE(reader.at_end());
}

TEST(MessageReader, ValueMayContainEquals) {
    fix::detail::MessageReader reader("58=a=b\x01"sv);
    std::uint32_t tag = 0;
    std::string_view value;
    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_EQ(value, "a=b");
}

TEST(MessageReader, AcceptsMaxTagDigits) {
    fix::detail::MessageReader reader("999999999=x\x01"sv);
    std::uint32_t tag = 0;
    std::string_view value;
    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_EQ(tag, 999'999'999u);
}

TEST(MessageReader, RejectsMalformedFields) {
    constexpr std::string_view cases[] = {
        "=x\x01",            // empty tag
        "5x1=x\x01",         // non-digit in tag
        "55\x01",            // no '='
        "55",                // tag runs to the end
        "55=GAZP",           // no SOH after value
        "1234567890=x\x01",  // more digits than uint32_t can hold safely
        "\x01",
    };
    for (std::string_view input : cases) {
        fix::detail::MessageReader reader(input);
        std::uint32_t tag = 0;
        std::string_view value;
        EXPECT_FALSE(reader.next(tag, value)) << testing::PrintToString(input);
        EXPECT_FALSE(reader.at_end()) << testing::PrintToString(input);
    }
}

TEST(MessageReader, StopsAtMalformedFieldAfterValidOnes) {
    fix::detail::MessageReader reader("35=8\x01" "5x=1\x01"sv);
    std::uint32_t tag = 0;
    std::string_view value;
    ASSERT_TRUE(reader.next(tag, value));
    EXPECT_FALSE(reader.next(tag, value));
    EXPECT_FALSE(reader.at_end());
}
