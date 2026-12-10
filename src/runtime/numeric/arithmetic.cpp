#include "runtime/numeric/arithmetic.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

namespace philios {
namespace {

[[nodiscard]] std::uint64_t intToBits(std::int64_t value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

[[nodiscard]] std::int64_t bitsToInt(std::uint64_t bits) noexcept {
    return std::bit_cast<std::int64_t>(bits);
}

[[nodiscard]] FloatResult finiteOrNonFiniteError(double value) noexcept {
    if (!std::isfinite(value)) {
        return ArithmeticError::NonFiniteResult;
    }
    return value;
}

} // namespace

std::int64_t wrappingAdd(std::int64_t lhs, std::int64_t rhs) noexcept {
    return bitsToInt(intToBits(lhs) + intToBits(rhs));
}

std::int64_t wrappingSubtract(std::int64_t lhs, std::int64_t rhs) noexcept {
    return bitsToInt(intToBits(lhs) - intToBits(rhs));
}

std::int64_t wrappingMultiply(std::int64_t lhs, std::int64_t rhs) noexcept {
    return bitsToInt(intToBits(lhs) * intToBits(rhs));
}

std::int64_t wrappingNegate(std::int64_t operand) noexcept {
    return bitsToInt(std::uint64_t{0} - intToBits(operand));
}

IntegerResult integerRemainder(std::int64_t lhs, std::int64_t rhs) noexcept {
    if (rhs == 0) {
        return ArithmeticError::DivisionByZero;
    }
    if (rhs == -1) {
        return std::int64_t{0};
    }
    return lhs % rhs;
}

IntegerResult floorDivide(std::int64_t lhs, std::int64_t rhs) noexcept {
    if (rhs == 0) {
        return ArithmeticError::DivisionByZero;
    }
    if (lhs == std::numeric_limits<std::int64_t>::min() && rhs == -1) {
        return ArithmeticError::IntegerRange;
    }

    const std::int64_t quotient = lhs / rhs;
    const std::int64_t remainder = lhs % rhs;
    if (remainder != 0 && (remainder < 0) != (rhs < 0)) {
        return quotient - 1;
    }
    return quotient;
}

IntegerPowerResult integerPower(std::int64_t lhs, std::int64_t rhs) noexcept {
    if (rhs >= 0) {
        std::uint64_t base = intToBits(lhs);
        std::uint64_t exponent = static_cast<std::uint64_t>(rhs);
        std::uint64_t product = 1;

        while (exponent != 0) {
            if ((exponent & 1U) != 0U) {
                product *= base;
            }
            exponent >>= 1U;
            if (exponent != 0) {
                base *= base;
            }
        }

        return bitsToInt(product);
    }

    if (lhs == 0) {
        return ArithmeticError::DivisionByZero;
    }
    if (lhs == 1) {
        return 1.0;
    }
    if (lhs == -1) {
        const bool exponentOdd = (static_cast<std::uint64_t>(rhs) & 1U) != 0U;
        return exponentOdd ? -1.0 : 1.0;
    }

    const std::int64_t clampedExponent = rhs < -1100 ? -1100 : rhs;
    const double result =
        std::pow(integerToFloat(lhs), integerToFloat(clampedExponent));
    if (!std::isfinite(result)) {
        return ArithmeticError::NonFiniteResult;
    }
    return result;
}

double integerToFloat(std::int64_t value) noexcept {
    return static_cast<double>(value);
}

FloatResult floatAdd(double lhs, double rhs) noexcept {
    return finiteOrNonFiniteError(lhs + rhs);
}

FloatResult floatSubtract(double lhs, double rhs) noexcept {
    return finiteOrNonFiniteError(lhs - rhs);
}

FloatResult floatMultiply(double lhs, double rhs) noexcept {
    return finiteOrNonFiniteError(lhs * rhs);
}

FloatResult floatDivide(double lhs, double rhs) noexcept {
    if (rhs == 0.0) {
        return ArithmeticError::DivisionByZero;
    }
    return finiteOrNonFiniteError(lhs / rhs);
}

FloatResult floatPower(double lhs, double rhs) noexcept {
    if (lhs == 0.0 && rhs < 0.0) {
        return ArithmeticError::DivisionByZero;
    }
    return finiteOrNonFiniteError(std::pow(lhs, rhs));
}

double floatNegate(double operand) noexcept {
    return -operand;
}

} // namespace philios
