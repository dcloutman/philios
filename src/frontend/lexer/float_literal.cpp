#include "frontend/lexer/float_literal.hpp"

#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>

namespace philios {

std::optional<double> parseDecimalFloat(std::string_view literal) noexcept {
    double value = 0.0;
    const char* const first = literal.data();
    const char* const last = first + literal.size();
    const auto [end, error] = std::from_chars(first, last, value, std::chars_format::fixed);
    if (end != last) {
        return std::nullopt;
    }
    if (error != std::errc{} && error != std::errc::result_out_of_range) {
        return std::nullopt;
    }
    if (!std::isfinite(value)) {
        return std::nullopt;
    }

    bool hasNonZeroDigit = false;
    for (char byte : literal) {
        if (byte >= '1' && byte <= '9') {
            hasNonZeroDigit = true;
            break;
        }
    }

    if (value == 0.0) {
        if (hasNonZeroDigit) {
            return std::nullopt;
        }
        return 0.0;
    }
    return value;
}

} // namespace philios
