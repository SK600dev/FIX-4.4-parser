#include <fix/decoder.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <string>

namespace {

// TODO: handle large inputs in file.read()
std::string read_file(const std::string& name) {
    std::ifstream file(std::string(FIX_TEST_DATA_DIR) + "/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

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
