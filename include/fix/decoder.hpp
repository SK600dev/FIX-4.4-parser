#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

#include "types.hpp"

namespace fix {

namespace detail {

inline constexpr std::string_view kBeginString = "8=FIX.4.4\x01";
inline constexpr std::size_t kBeginStringSize = kBeginString.size();
inline constexpr char kSoh = '\x01';
inline constexpr std::size_t kMaxBodyLengthDigits = 7;
inline constexpr std::size_t kTrailerSize = 7;
inline constexpr std::size_t kMaxTagDigits = std::numeric_limits<std::uint32_t>::digits10;
inline constexpr std::size_t kMaxUintDigits = std::numeric_limits<std::uint64_t>::digits10;
inline constexpr std::size_t kMaxIntegerDigits =
    std::numeric_limits<std::int64_t>::digits10 - kDecimalPlaces;

inline bool is_digit(char c) noexcept {
    return c >= '0' && c <= '9';
}

inline bool parse_uint(std::string_view s, std::uint64_t& out) noexcept {
    if (s.empty() || s.size() > kMaxUintDigits) {
        return false;
    }
    std::uint64_t value = 0;
    for (char c : s) {
        if (!is_digit(c)) {
            return false;
        }
        value = value * 10 + static_cast<std::uint64_t>(c - '0');
    }
    out = value;
    return true;
}

inline bool parse_decimal(std::string_view s, std::int64_t& out) noexcept {
    const std::size_t size = s.size();
    std::size_t i = 0;

    bool negative = false;
    if (i < size && s[i] == '-') {
        negative = true;
        ++i;
    }

    while (i + 1 < size && s[i] == '0' && is_digit(s[i + 1])) i++;

    std::int64_t integer_part = 0;
    std::size_t integer_digits = 0;
    while (i < size && is_digit(s[i])) {
        if (++integer_digits > kMaxIntegerDigits) {
            return false;
        }
        integer_part = integer_part * 10 + static_cast<std::int64_t>(s[i] - '0');
        ++i;
    }

    std::int64_t fraction = 0;
    std::size_t fraction_digits = 0;
    if (i < size && s[i] == '.') {
        ++i;
        while (i < size && is_digit(s[i])) {
            if ((fraction_digits + 1) > kDecimalPlaces) {
                while (i < size && s[i] == '0') i++;
                break;
            }
            ++fraction_digits;
            fraction = fraction * 10 + static_cast<std::int64_t>(s[i] - '0');
            ++i;
        }
    }

    if (i != size || integer_digits + fraction_digits == 0) {
        return false;
    }

    // TODO: precompute powers of 10
    for (std::size_t k = fraction_digits; k < kDecimalPlaces; ++k) {
        fraction *= 10;
    }

    const std::int64_t value = integer_part * kDecimalScale + fraction;
    out = negative ? -value : value;
    return true;
}

inline bool parse_char(std::string_view s, char& out) noexcept {
    if (s.size() != 1) {
        return false;
    }
    out = s[0];
    return true;
}

inline std::size_t next_message_start(std::string_view stream) noexcept {
    const std::size_t found = stream.find(kBeginString, 1);
    if (found != std::string_view::npos) {
        return found;
    }

    // Only a proper prefix of BeginString can survive at the end of this buffer.
    // e.g. some_msg...8=FI -> 8=FI
    const std::size_t tail_start =
        stream.size() > kBeginStringSize ? stream.size() - (kBeginStringSize - 1) : 1;
    for (auto pos = stream.find('8', tail_start); pos != std::string_view::npos;
         pos = stream.find('8', pos + 1)) {
        if (kBeginString.starts_with(stream.substr(pos))) {
            return pos;
        }
    }
    return stream.empty() ? 1 : stream.size();
}

inline ParseResult frame(std::string_view stream) noexcept {
    const std::size_t size = stream.size();

    const std::size_t prefix_size = size < kBeginStringSize ? size : kBeginStringSize;
    if (stream.substr(0, prefix_size) != kBeginString.substr(0, prefix_size)) {
        return {next_message_start(stream), ParseStatus::BadBeginString};
    }
    if (size < kBeginStringSize + 2) {
        return {0, ParseStatus::NeedMoreData};
    }

    std::size_t pos = kBeginStringSize;
    if (stream.substr(pos, 2) != "9=") {
        return {next_message_start(stream), ParseStatus::BadBodyLength};
    }
    pos += 2;

    std::size_t body_length = 0;
    std::size_t digits = 0;
    while (pos < size && is_digit(stream[pos])) {
        if (++digits > kMaxBodyLengthDigits) {
            return {next_message_start(stream), ParseStatus::BadBodyLength};
        }
        body_length = body_length * 10 + static_cast<std::size_t>(stream[pos] - '0');
        ++pos;
    }
    if (pos == size) {
        return {0, ParseStatus::NeedMoreData};
    }
    if (digits == 0 || stream[pos] != kSoh) {
        return {next_message_start(stream), ParseStatus::BadBodyLength};
    }
    ++pos;

    const std::size_t body_end = pos + body_length;
    const std::size_t total = body_end + kTrailerSize;
    if (size < total) {
        return {0, ParseStatus::NeedMoreData};
    }

    if (stream[body_end - 1] != kSoh || stream.substr(body_end, 3) != "10=" ||
        stream[total - 1] != kSoh) {
        return {next_message_start(stream), ParseStatus::BadBodyLength};
    }

    std::uint32_t expected = 0;
    for (std::size_t i = body_end + 3; i < body_end + 6; ++i) {
        if (!is_digit(stream[i])) {
            return {total, ParseStatus::BadChecksum};
        }
        expected = expected * 10 + static_cast<std::uint32_t>(stream[i] - '0');
    }

    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < body_end; ++i) {
        sum += static_cast<unsigned char>(stream[i]);
    }
    if (sum % 256 != expected) {
        return {total, ParseStatus::BadChecksum};
    }

    return {total, ParseStatus::Ok};
}

class MessageReader {
public:
    explicit MessageReader(std::string_view message) noexcept : m_message(message) {}

    bool next(std::uint32_t& tag, std::string_view& value) noexcept {
        const std::size_t size = m_message.size();
        std::size_t pos = m_pos;

        std::uint32_t parsed_tag = 0;
        std::size_t digits = 0;
        while (pos < size && is_digit(m_message[pos])) {
            if (++digits > kMaxTagDigits) {
                return false;
            }
            parsed_tag = parsed_tag * 10 + static_cast<std::uint32_t>(m_message[pos] - '0');
            ++pos;
        }
        if (digits == 0 || pos == size || m_message[pos] != '=') {
            return false;
        }
        ++pos;

        const std::size_t soh = m_message.find(kSoh, pos);
        if (soh == std::string_view::npos) {
            return false;
        }

        tag = parsed_tag;
        value = m_message.substr(pos, soh - pos);
        m_pos = soh + 1;
        return true;
    }

    bool at_end() const noexcept { return m_pos == m_message.size(); }

private:
    std::string_view m_message;
    std::size_t m_pos = 0;
};

inline ParseStatus parse(std::string_view message, ExecutionReport& out) noexcept {
    // Map each supported FIX tag to a distinct bit in the per-message mask.
    static constexpr auto kTagBits = [] {
        constexpr std::array kTags{
            tag::kBeginString,  tag::kBodyLength,   tag::kMsgType,     tag::kCheckSum,
            tag::kSenderCompID, tag::kTargetCompID, tag::kMsgSeqNum,   tag::kSendingTime,
            tag::kOrderID,      tag::kClOrdID,      tag::kOrigClOrdID, tag::kExecID,
            tag::kAccount,      tag::kSymbol,       tag::kText,        tag::kTransactTime,
            tag::kExecType,     tag::kOrdStatus,    tag::kSide,        tag::kOrdType,
            tag::kTimeInForce,  tag::kPrice,        tag::kLastPx,      tag::kAvgPx,
            tag::kOrderQty,     tag::kLastQty,      tag::kLeavesQty,   tag::kCumQty,
        };
        static_assert(kTags.size() <= std::numeric_limits<std::uint32_t>::digits);
        constexpr auto kMaxTag = std::ranges::max(kTags);
        std::array<std::uint32_t, kMaxTag + 1> bits{};
        for (std::size_t i = 0; i < kTags.size(); ++i) {
            bits[kTags[i]] = std::uint32_t{1} << i;
        }
        return bits;
    }();
    constexpr std::uint32_t kHeader =
        kTagBits[tag::kBeginString] | kTagBits[tag::kBodyLength] | kTagBits[tag::kMsgType];
    constexpr std::uint32_t kRequired =
        kTagBits[tag::kOrderID] | kTagBits[tag::kExecID] | kTagBits[tag::kExecType] |
        kTagBits[tag::kOrdStatus] | kTagBits[tag::kSide] | kTagBits[tag::kSymbol] |
        kTagBits[tag::kLeavesQty] | kTagBits[tag::kCumQty] | kTagBits[tag::kAvgPx];

    out = {};
    MessageReader reader(message);
    std::uint32_t field_tag = 0;
    std::string_view value;

    if (!reader.next(field_tag, value) || field_tag != tag::kBeginString ||
        !reader.next(field_tag, value) || field_tag != tag::kBodyLength ||
        !reader.next(field_tag, value) || field_tag != tag::kMsgType) {
        return ParseStatus::BadTag;
    }
    out.header.msg_type = value;
    if (value != "8") {
        return ParseStatus::UnsupportedMsgType;
    }

    std::uint32_t seen = kHeader;
    while (reader.next(field_tag, value)) {
        if (field_tag >= kTagBits.size() || kTagBits[field_tag] == 0) {
            continue;
        }
        const std::uint32_t bit = kTagBits[field_tag];
        if ((seen & bit) != 0) {
            return ParseStatus::BadTag;
        }
        if (value.empty()) {
            return ParseStatus::BadValue;
        }
        seen |= bit;

        switch (field_tag) {
            case tag::kCheckSum:
                break;

            case tag::kSenderCompID:
                out.header.sender_comp_id = value;
                break;
            case tag::kTargetCompID:
                out.header.target_comp_id = value;
                break;
            case tag::kMsgSeqNum:
                if (!parse_uint(value, out.header.msg_seq_num)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kSendingTime:
                out.header.sending_time = value;
                break;

            case tag::kOrderID:
                out.order_id = value;
                break;
            case tag::kClOrdID:
                out.cl_ord_id = value;
                break;
            case tag::kOrigClOrdID:
                out.orig_cl_ord_id = value;
                break;
            case tag::kExecID:
                out.exec_id = value;
                break;
            case tag::kAccount:
                out.account = value;
                break;
            case tag::kSymbol:
                out.symbol = value;
                break;
            case tag::kText:
                out.text = value;
                break;
            case tag::kTransactTime:
                out.transact_time = value;
                break;

            case tag::kExecType:
                if (!parse_char(value, out.exec_type)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kOrdStatus:
                if (!parse_char(value, out.ord_status)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kSide:
                if (!parse_char(value, out.side)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kOrdType:
                if (!parse_char(value, out.ord_type)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kTimeInForce:
                if (!parse_char(value, out.time_in_force)) {
                    return ParseStatus::BadValue;
                }
                break;

            case tag::kPrice:
                if (!parse_decimal(value, out.price)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kLastPx:
                if (!parse_decimal(value, out.last_px)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kAvgPx:
                if (!parse_decimal(value, out.avg_px)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kOrderQty:
                if (!parse_decimal(value, out.order_qty)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kLastQty:
                if (!parse_decimal(value, out.last_qty)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kLeavesQty:
                if (!parse_decimal(value, out.leaves_qty)) {
                    return ParseStatus::BadValue;
                }
                break;
            case tag::kCumQty:
                if (!parse_decimal(value, out.cum_qty)) {
                    return ParseStatus::BadValue;
                }
                break;

            default:
                break;
        }
    }

    if (!reader.at_end()) {
        return ParseStatus::BadTag;
    }
    if ((seen & kRequired) != kRequired) {
        return ParseStatus::MissingField;
    }
    return ParseStatus::Ok;
}

}  // namespace detail

// Decodes the first FIX 4.4 ExecutionReport at the start of `stream`.
//
// Pass all bytes you currently have. After the call advance by `bytes_consumed`:
//   Ok -> `out` holds the message; bytes_consumed is its length.
//   NeedMoreData -> bytes_consumed is 0; read more data, append it and call again.
//   any error -> skip bytes_consumed bytes (always >= 1) and call again.
// Read `out` on Ok. On UnsupportedMsgType, read `out.header.msg_type`.
// String fields point into `stream`, so keep the buffer unchanged while you use them.
inline ParseResult decode(std::string_view stream, ExecutionReport& out) noexcept {
    const ParseResult framed = detail::frame(stream);
    if (framed.status != ParseStatus::Ok) {
        return framed;
    }
    const ParseStatus status = detail::parse(stream.substr(0, framed.bytes_consumed), out);
    return {framed.bytes_consumed, status};
}

}  // namespace fix
