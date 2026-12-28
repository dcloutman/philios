#include "runtime/numeric/conversion.hpp"

#include "common/errors.hpp"
#include "runtime/numeric/arithmetic.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <system_error>

namespace philios {

namespace {

/// Enough for any finite `double` in fixed notation (including sign and trailing ".0" append).
constexpr std::size_t kMaxFloatTextLength = 384U;

} // namespace

std::string integerToDecimalText(const std::int64_t value) {
    std::array<char, 20> buffer{};
    const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    if (error != std::errc{}) {
        throw InternalError("integerToDecimalText: std::to_chars failed");
    }

    return {buffer.data(), static_cast<std::size_t>(end - buffer.data())};
}

std::string floatToDecimalText(const double value) {
    std::array<char, kMaxFloatTextLength> buffer{};
    const auto [end, error] =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(),
                      value, std::chars_format::fixed);
    if (error != std::errc{}) {
        throw InternalError("floatToDecimalText: std::to_chars failed");
    }

    std::string text(buffer.data(), static_cast<std::size_t>(end - buffer.data()));
    if (text.find('.') == std::string::npos) {
        text.append(".0");
    }
    return text;
}

double integerToNearestDouble(const std::int64_t value) noexcept {
    return integerToFloat(value);
}

} // namespace philios
