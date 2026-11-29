#include <fix/decoder.hpp>

#include <gtest/gtest.h>

#include <string_view>

TEST(NextMessageStart, DISABLED_SkipsTailWithoutPossiblePrefix) {
    using namespace std::string_view_literals;
    EXPECT_EQ(fix::detail::next_message_start("xxxxxxxxxxxxxxxxxxxxxx"sv), 22u);
    EXPECT_EQ(fix::detail::next_message_start("xxxxxxxxxxxxxxxxxxx8=FI"sv), 19u);
    EXPECT_EQ(fix::detail::next_message_start("xxxxxx"sv), 6u);
}
