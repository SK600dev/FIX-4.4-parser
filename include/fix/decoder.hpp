#pragma once

#include "types.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace fix {

[[nodiscard]] ParseResult frame(std::string_view stream) noexcept;

class FieldReader {
public:
    explicit FieldReader(std::string_view message) noexcept : m_message(message) {}

    [[nodiscard]] bool next(Field& out) noexcept;

private:
    std::string_view m_message;
    std::size_t m_pos = 0;
}; 

[[nodiscard]] ParseStatus parse(std::string_view message, ExecutionReport& out) noexcept;

}  // namespace fix
