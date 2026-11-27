#pragma once

#include "types.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace fix {

namespace detail {

inline constexpr std::string_view kBeginString = "8=FIX.4.4\x01";
inline constexpr std::size_t kBeginStringSize = kBeginString.size();
inline constexpr char kSoh = '\x01';
inline constexpr std::size_t kMaxBodyLengthDigits = 7;
inline constexpr std::size_t kTrailerSize = 7;

inline bool is_digit(char c) noexcept {
    return c >= '0' && c <= '9';
}

inline ParseResult frame(std::string_view stream) noexcept {
    const std::size_t size = stream.size();

    const std::size_t prefix_size = size < kBeginStringSize ? size : kBeginStringSize;
    if (stream.substr(0, prefix_size) != kBeginString.substr(0, prefix_size)) {
        return {1, ParseStatus::BadBeginString};
    }
    if (size < kBeginStringSize + 2) {
        return {0, ParseStatus::NeedMoreData};
    }

    std::size_t pos = kBeginStringSize;
    if (stream.substr(pos, 2) != "9=") {
        return {1, ParseStatus::BadBodyLength};
    }
    pos += 2;

    std::size_t body_length = 0;
    std::size_t digits = 0;
    while (pos < size && is_digit(stream[pos])) {
        if (++digits > kMaxBodyLengthDigits) {
            return {1, ParseStatus::BadBodyLength};
        }
        body_length = body_length * 10 + static_cast<std::size_t>(stream[pos] - '0');
        ++pos;
    }
    if (pos == size) {
        return {0, ParseStatus::NeedMoreData};
    }
    if (digits == 0 || stream[pos] != kSoh) {
        return {1, ParseStatus::BadBodyLength};
    }
    ++pos;

    const std::size_t body_end = pos + body_length;
    const std::size_t total = body_end + kTrailerSize;
    if (size < total) {
        return {0, ParseStatus::NeedMoreData};
    }

    if (stream[body_end - 1] != kSoh || stream.substr(body_end, 3) != "10=" ||
        stream[total - 1] != kSoh) {
        return {1, ParseStatus::BadBodyLength};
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

    bool next(std::uint32_t& tag, std::string_view& value) noexcept;

private:
    std::string_view m_message;
    std::size_t m_pos = 0;
};

ParseStatus parse(std::string_view message, ExecutionReport& out) noexcept;

}  // namespace detail

class Decoder {
public:
    ParseResult decode(std::string_view stream, ExecutionReport& out) noexcept;
};

}  // namespace fix
