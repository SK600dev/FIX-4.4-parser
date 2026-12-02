#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace fix {

enum class ParseStatus {
    Ok,                  // Message is complete and valid
    NeedMoreData,        // Buffer ends before the message does; read more bytes and retry
    BadBeginString,      // Message does not start with "8=FIX.4.4\x01"
    BadBodyLength,       // Tag 9 is missing, not a number, or does not match the actual body
    BadChecksum,         // Tag 10 is malformed or differs from the computed byte sum mod 256
    BadTag,              // Malformed tag, duplicate recognized tag, or invalid header order
    BadValue,            // Value is empty or cannot be converted to the field's type
    MissingField,        // A required field for this message type is absent
    UnsupportedMsgType,  // MsgType (35) is not handled by this parser
};

// `bytes_consumed` indicates how many bytes are guaranteed not to contain the start of another
// message
struct ParseResult {
    std::size_t bytes_consumed;
    ParseStatus status;
};

namespace tag {
using std::uint32_t;

inline constexpr uint32_t kAccount = 1;
inline constexpr uint32_t kAvgPx = 6;
inline constexpr uint32_t kBeginString = 8;
inline constexpr uint32_t kBodyLength = 9;
inline constexpr uint32_t kCheckSum = 10;
inline constexpr uint32_t kClOrdID = 11;
inline constexpr uint32_t kCumQty = 14;
inline constexpr uint32_t kExecID = 17;
inline constexpr uint32_t kLastPx = 31;
inline constexpr uint32_t kLastQty = 32;
inline constexpr uint32_t kMsgSeqNum = 34;
inline constexpr uint32_t kMsgType = 35;
inline constexpr uint32_t kOrderID = 37;
inline constexpr uint32_t kOrderQty = 38;
inline constexpr uint32_t kOrdStatus = 39;
inline constexpr uint32_t kOrdType = 40;
inline constexpr uint32_t kOrigClOrdID = 41;
inline constexpr uint32_t kPrice = 44;
inline constexpr uint32_t kSenderCompID = 49;
inline constexpr uint32_t kSendingTime = 52;
inline constexpr uint32_t kSide = 54;
inline constexpr uint32_t kSymbol = 55;
inline constexpr uint32_t kTargetCompID = 56;
inline constexpr uint32_t kText = 58;
inline constexpr uint32_t kTimeInForce = 59;
inline constexpr uint32_t kTransactTime = 60;
inline constexpr uint32_t kExecType = 150;
inline constexpr uint32_t kLeavesQty = 151;
}  // namespace tag

using Price = std::int64_t;
using Qty = std::int64_t;
namespace detail {
consteval std::int64_t pow10(std::size_t exponent) noexcept {
    std::int64_t result = 1;
    for (std::size_t i = 0; i < exponent; ++i) {
        result *= 10;
    }
    return result;
}
}  // namespace detail

inline constexpr std::size_t kDecimalPlaces = 8;
static_assert(kDecimalPlaces <= 18, "kDecimalPlaces must not exceed 18 for int64_t");
inline constexpr std::int64_t kDecimalScale = detail::pow10(kDecimalPlaces);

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
