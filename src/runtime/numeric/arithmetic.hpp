#pragma once

/// @file
/// @brief Arithmetic core for the `Integer` and `Float` operators `+`, `-`, `*`, `/`, `%`, `**`,
///        and unary minus, and for the `intdiv` pseudo-function.
///
/// Pure, `noexcept` functions with no AST or object-model dependency. They take and return plain
/// C++ values. A computation that has no Philios value returns an ArithmeticError instead of a
/// value; the evaluator turns it into the runtime error at the operator token (at the `intdiv`
/// keyword for floorDivide). Checking the operand classes, converting a mixed operand, and
/// choosing the function are the caller's work.
///
/// `Integer` arithmetic wraps modulo 2^64 as two's complement and never performs signed overflow.
/// `Float` arithmetic is IEEE-754 binary64. No function reads or changes the floating-point
/// environment (rounding mode or exception flags), reads `errno`, allocates, or holds state
/// between calls. A `Float` result may be a zero of either sign; the `Float` factory stores every
/// zero as `+0.0`.

#include <cstdint>
#include <variant>

namespace philios {

/// @brief Why an arithmetic computation has no Philios value.
enum class ArithmeticError {
    /// A zero divisor of `/` or `%`, or a zero base of `**` with a negative exponent. The
    /// evaluator reports it as the runtime error `DivisionByZero`.
    DivisionByZero,
    /// The `Float` result would be NaN, `+Infinity`, or `-Infinity`. The evaluator reports it as
    /// the runtime error `NonFiniteResult`.
    NonFiniteResult,
    /// The exact `Integer` result of floorDivide is outside -2^63 .. 2^63 - 1; only a dividend of
    /// `INT64_MIN` with a divisor of -1 gives it. The evaluator reports it as the runtime error
    /// `IntegerRange`. No operator returns it, because `Integer` operators wrap.
    IntegerRange,
};

/// @brief An `Integer` result, or the reason there is none.
using IntegerResult = std::variant<std::int64_t, ArithmeticError>;

/// @brief A `Float` result, which is always finite, or the reason there is none.
using FloatResult = std::variant<double, ArithmeticError>;

/// @brief The result of `Integer ** Integer`: an `Integer` when the exponent is at least 0, a
///        `Float` (always finite) when it is negative, or the reason there is none.
using IntegerPowerResult = std::variant<std::int64_t, double, ArithmeticError>;

/// @brief `Integer` `+`: the exact sum modulo 2^64, as two's complement.
///
/// @param lhs The left operand.
/// @param rhs The right operand.
/// @return The wrapped sum; for example `INT64_MAX + 1` is `INT64_MIN`.
/// @throws Nothing.
[[nodiscard]] std::int64_t wrappingAdd(std::int64_t lhs, std::int64_t rhs) noexcept;

/// @brief `Integer` `-`: the exact difference modulo 2^64, as two's complement.
///
/// @param lhs The left operand (minuend).
/// @param rhs The right operand (subtrahend).
/// @return The wrapped difference; for example `INT64_MIN - 1` is `INT64_MAX` and
///         `0 - INT64_MIN` is `INT64_MIN`.
/// @throws Nothing.
[[nodiscard]] std::int64_t wrappingSubtract(std::int64_t lhs, std::int64_t rhs) noexcept;

/// @brief `Integer` `*`: the exact product modulo 2^64, as two's complement.
///
/// @param lhs The left operand.
/// @param rhs The right operand.
/// @return The wrapped product; for example `INT64_MAX * 2` is -2 and `INT64_MIN * -1` is
///         `INT64_MIN`.
/// @throws Nothing.
[[nodiscard]] std::int64_t wrappingMultiply(std::int64_t lhs, std::int64_t rhs) noexcept;

/// @brief `Integer` unary minus: the two's complement negation modulo 2^64, equal to
///        wrappingSubtract(0, @p operand).
///
/// @param operand The value to negate.
/// @return The wrapped negation; `INT64_MIN` negates to `INT64_MIN`.
/// @throws Nothing.
[[nodiscard]] std::int64_t wrappingNegate(std::int64_t operand) noexcept;

/// @brief `Integer` `%`: the remainder of truncating division, with the sign of the dividend.
///
/// The result is `lhs - trunc(lhs / rhs) * rhs`. A divisor of -1 gives 0 for every dividend,
/// including `INT64_MIN`.
///
/// @param lhs The left operand (dividend).
/// @param rhs The right operand (divisor).
/// @return The remainder; for example `-7 % 3` is -1 and `7 % -3` is 1.
///         ArithmeticError::DivisionByZero if @p rhs is 0.
/// @throws Nothing.
[[nodiscard]] IntegerResult integerRemainder(std::int64_t lhs, std::int64_t rhs) noexcept;

/// @brief `intdiv(dividend, divisor)`: floor division of two `Integer` values, the greatest
///        integer less than or equal to the exact quotient.
///
/// Exact `std::int64_t` arithmetic with no floating point, so the result is exact for every
/// pair of operands. The two cases without a value are excluded before any C++ division, so the
/// computation never divides by zero or overflows.
///
/// @param lhs The dividend (the first `intdiv` argument).
/// @param rhs The divisor (the second `intdiv` argument).
/// @return The floored quotient; for example `intdiv(-7, 2)` is -4, `intdiv(7, -2)` is -4,
///         `intdiv(-7, -2)` is 3, and `intdiv(INT64_MIN, INT64_MAX)` is -2.
///         ArithmeticError::DivisionByZero if @p rhs is 0 (whatever the dividend);
///         ArithmeticError::IntegerRange if @p lhs is `INT64_MIN` and @p rhs is -1.
/// @throws Nothing.
[[nodiscard]] IntegerResult floorDivide(std::int64_t lhs, std::int64_t rhs) noexcept;

/// @brief `Integer ** Integer`.
///
/// - Exponent at least 0: an `Integer`, the exact power modulo 2^64 (`0 ** 0` is 1,
///   `2 ** 63` is `INT64_MIN`, `2 ** 64` is 0). The work is bounded by the 64 bits of the
///   exponent, whatever its value.
/// - Exponent negative: a `Float`. Base 0 has no value (ArithmeticError::DivisionByZero).
///   Base 1 gives `1.0`; base -1 gives `1.0` for an even exponent and `-1.0` for an odd one,
///   decided from the `Integer` exponent. Any other base gives the `double` power, which is at
///   most `0.5` in magnitude and may underflow to a subnormal or to zero
///   (`2 ** -3` is `0.125`, `2 ** INT64_MIN` is zero).
///
/// @param lhs The base.
/// @param rhs The exponent.
/// @return An `std::int64_t` alternative for an exponent at least 0; a finite `double`
///         alternative for a negative exponent; or ArithmeticError::DivisionByZero for base 0
///         with a negative exponent.
/// @throws Nothing.
[[nodiscard]] IntegerPowerResult integerPower(std::int64_t lhs, std::int64_t rhs) noexcept;

/// @brief Converts an `Integer` operand of a mixed or `/` operation to the nearest `double`,
///        ties to even.
///
/// Magnitudes above 2^53 may lose precision: 9007199254740993 converts to `9007199254740992.0`,
/// and `INT64_MAX` converts to 2^63.
///
/// @param value The `Integer` value.
/// @return The nearest `double`, which is always finite.
/// @throws Nothing.
[[nodiscard]] double integerToFloat(std::int64_t value) noexcept;

/// @brief `Float` `+`: the IEEE-754 sum of two `double` operands.
///
/// @param lhs The left operand, finite.
/// @param rhs The right operand, finite.
/// @return The sum, which may be subnormal or zero. ArithmeticError::NonFiniteResult if it is
///         not finite (for example `DBL_MAX + DBL_MAX`).
/// @throws Nothing.
[[nodiscard]] FloatResult floatAdd(double lhs, double rhs) noexcept;

/// @brief `Float` `-`: the IEEE-754 difference of two `double` operands.
///
/// @param lhs The left operand (minuend), finite.
/// @param rhs The right operand (subtrahend), finite.
/// @return The difference, which may be subnormal or zero. ArithmeticError::NonFiniteResult if
///         it is not finite (for example `-DBL_MAX - DBL_MAX`).
/// @throws Nothing.
[[nodiscard]] FloatResult floatSubtract(double lhs, double rhs) noexcept;

/// @brief `Float` `*`: the IEEE-754 product of two `double` operands.
///
/// @param lhs The left operand, finite.
/// @param rhs The right operand, finite.
/// @return The product, which may be subnormal or zero; underflow is not an error.
///         ArithmeticError::NonFiniteResult if it is not finite (for example `DBL_MAX * 2.0`).
/// @throws Nothing.
[[nodiscard]] FloatResult floatMultiply(double lhs, double rhs) noexcept;

/// @brief `/`: the IEEE-754 quotient of two `double` operands. `Integer` operands are converted
///        with integerToFloat first.
///
/// The divisor is checked before dividing, so a zero divisor is an error whatever the dividend
/// (`0.0 / 0.0` included).
///
/// @param lhs The left operand (dividend), finite.
/// @param rhs The right operand (divisor), finite.
/// @return The quotient; for example `7.0 / 2.0` is `3.5`. ArithmeticError::DivisionByZero if
///         @p rhs is zero of either sign; otherwise ArithmeticError::NonFiniteResult if the
///         quotient is not finite (for example `DBL_MAX / 0.5`).
/// @throws Nothing.
[[nodiscard]] FloatResult floatDivide(double lhs, double rhs) noexcept;

/// @brief `**` when either operand is a `Float`: the `double` power. An `Integer` operand is
///        converted with integerToFloat first.
///
/// The result comes from `std::pow`, which is not required to be correctly rounded, so the last
/// bit may differ between standard libraries.
///
/// @param lhs The base, finite.
/// @param rhs The exponent, finite.
/// @return The power; for example `2.0 ** 3.0` is `8.0` and `0.0 ** 0.0` is `1.0`.
///         ArithmeticError::DivisionByZero if @p lhs is zero and @p rhs is negative; otherwise
///         ArithmeticError::NonFiniteResult if the power is not finite, which includes a
///         negative base with a non-integer exponent and overflow.
/// @throws Nothing.
[[nodiscard]] FloatResult floatPower(double lhs, double rhs) noexcept;

/// @brief `Float` unary minus: the IEEE-754 negation, which flips only the sign bit.
///
/// It is exact and cannot overflow, so it has no error. Negating `0.0` gives a zero.
///
/// @param operand The value to negate, finite.
/// @return The negation; for example `-DBL_MAX` for `DBL_MAX`.
/// @throws Nothing.
[[nodiscard]] double floatNegate(double operand) noexcept;

} // namespace philios
