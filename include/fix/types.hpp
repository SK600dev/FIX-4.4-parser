#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace fix {

enum class ParseStatus {
    Ok,
    NeedMoreData,
    BadBeginString,
    BadBodyLength,
    BadChecksum,
    BadTag,
    BadValue,
    MissingField,
    UnsupportedMsgType,
};

struct ParseResult {
    std::size_t bytes_consumed;
    ParseStatus status;
};

namespace tag {
using std::uint32_t;

inline constexpr uint32_t Account = 1;
inline constexpr uint32_t AvgPx = 6;
inline constexpr uint32_t BeginString = 8;
inline constexpr uint32_t BodyLength = 9;
inline constexpr uint32_t CheckSum = 10;
inline constexpr uint32_t ClOrdID = 11;
inline constexpr uint32_t CumQty = 14;
inline constexpr uint32_t ExecID = 17;
inline constexpr uint32_t LastPx = 31;
inline constexpr uint32_t LastQty = 32;
inline constexpr uint32_t MsgSeqNum = 34;
inline constexpr uint32_t MsgType = 35;
inline constexpr uint32_t OrderID = 37;
inline constexpr uint32_t OrderQty = 38;
inline constexpr uint32_t OrdStatus = 39;
inline constexpr uint32_t OrdType = 40;
inline constexpr uint32_t OrigClOrdID = 41;
inline constexpr uint32_t Price = 44;
inline constexpr uint32_t SenderCompID = 49;
inline constexpr uint32_t SendingTime = 52;
inline constexpr uint32_t Side = 54;
inline constexpr uint32_t Symbol = 55;
inline constexpr uint32_t TargetCompID = 56;
inline constexpr uint32_t Text = 58;
inline constexpr uint32_t TimeInForce = 59;
inline constexpr uint32_t TransactTime = 60;
inline constexpr uint32_t ExecType = 150;
inline constexpr uint32_t LeavesQty = 151;
}  // namespace tag

using Price = std::int64_t;
using Qty = std::int64_t;
inline constexpr std::int64_t decimal_scale = 100'000'000;

struct Field {
    std::uint32_t tag = 0;
    std::string_view value;
};

struct Header {
    std::string_view msg_type;
    std::string_view sender_comp_id;
    std::string_view target_comp_id;
    std::uint64_t msg_seq_num = 0;
    std::string_view sending_time;
};

struct ExecutionReport {
    Header header;

    std::string_view order_id;
    std::string_view cl_ord_id;
    std::string_view orig_cl_ord_id;
    std::string_view exec_id;
    std::string_view account;
    std::string_view symbol;
    std::string_view text;
    std::string_view transact_time;

    char exec_type = '\0';
    char ord_status = '\0';
    char side = '\0';
    char ord_type = '\0';
    char time_in_force = '\0';

    Price price = 0;
    Price last_px = 0;
    Price avg_px = 0;

    Qty order_qty = 0;
    Qty last_qty = 0;
    Qty leaves_qty = 0;
    Qty cum_qty = 0;
};

}  // namespace fix
