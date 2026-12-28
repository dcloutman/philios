#include "runtime/numeric/comparison.hpp"

#include "common/errors.hpp"

#include <cmath>
#include <new>
#include <string>

namespace philios {

// The public helper API in comparison.hpp fixes the semantically distinct order (Integer, then
// Float), and callers derive both operand orders from the one result, so the order cannot change.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
std::strong_ordering compareIntegerToFloat(const std::int64_t integer, const double value) {
    if (!std::isfinite(value)) {
        throw InternalError("compareIntegerToFloat: Float is not finite");
    }

    constexpr double kTwoTo63 = 9223372036854775808.0;
    constexpr double kNegativeTwoTo63 = -9223372036854775808.0;

    const double truncated = std::trunc(value);
    if (truncated >= kTwoTo63) {
        return std::strong_ordering::less;
    }
    if (truncated < kNegativeTwoTo63) {
        return std::strong_ordering::greater;
    }

    const std::int64_t truncatedInteger = static_cast<std::int64_t>(truncated);
    if (integer < truncatedInteger) {
        return std::strong_ordering::less;
    }
    if (integer > truncatedInteger) {
        return std::strong_ordering::greater;
    }

    const double remainder = value - truncated;
    if (remainder > 0.0) {
        return std::strong_ordering::less;
    }
    if (remainder < 0.0) {
        return std::strong_ordering::greater;
    }
    return std::strong_ordering::equal;
}

std::size_t concatenatedLength(const std::size_t leftLength, const std::size_t rightLength) {
    const std::size_t maxSize = std::string{}.max_size();
    if (leftLength > (maxSize - rightLength)) {
        throw std::bad_alloc{};
    }

    return leftLength + rightLength;
}

} // namespace philios
