#pragma once

/// @file
/// @brief Rounding core for the numeric pseudo-functions (plan 0004 sections 4.7.2, 4.7.3,
///        4.7.4, 4.11, and 6.2; P1-T5).
///
/// Pure, `noexcept` functions with no AST or object-model dependency. They take and return plain
/// C++ values, and report a result that a `Float` or `Integer` cannot hold as an empty
/// `std::optional`. The evaluator turns an empty result into the runtime error at the
/// pseudo-function keyword (`IntegerRange` or `NonFiniteResult`, plan 0004 section 5.4).
///
/// Every function here is independent of the floating-point environment: none reads or changes
/// the rounding mode or the exception flags (`<cfenv>`), and none calls a function whose result
/// depends on them (`std::lround`, `std::llround`, `std::rint`, `std::nearbyint`, `std::lrint`;
/// plan 0004 sections 4.6 and 4.7.3). No function holds state between calls.

#include <cstdint>
#include <optional>

namespace philios {

/// @brief How a value exactly halfway between two candidates is rounded (plan 0004
///        section 4.7.2).
///
/// A value that is not exactly halfway always rounds to the nearer candidate, under both rules.
enum class TieRule {
    /// Round half away from zero: the candidate with the larger magnitude wins
    /// (`round`, `round_float`; `2.5 -> 3`, `-2.5 -> -3`).
    HalfAwayFromZero,
    /// Banker's rounding, IEEE-754 roundTiesToEven: the candidate whose last kept digit is even
    /// wins (`round_banker`, `round_float_banker`; `2.5 -> 2`, `3.5 -> 4`, `-2.5 -> -2`).
    HalfToEven,
};

/// @brief Rounds @p value to the nearest integer, ties away from zero, and converts it to
///        `std::int64_t` if it is in the `Integer` range (`round()`, plan 0004 section 4.7.3).
///
/// A tie is exact for this function: every `double` whose fractional part is `.5` represents that
/// value exactly. The rounded `double` `r` is in range if and only if
/// `-9223372036854775808.0 <= r && r < 9223372036854775808.0`; it is converted to
/// `std::int64_t` only after that check (CERT FLP34).
///
/// @param value The value to round. Script values are always finite; a NaN or infinite input
///        yields no value.
/// @return The rounded integer; for example `2.5 -> 3`, `-2.5 -> -3`,
///         `0.49999999999999994 -> 0`, and `-0.4 -> 0`. No value if the rounded result is
///         outside -2^63 .. 2^63 - 1 (the caller raises `IntegerRange`) or @p value is not
///         finite.
/// @throws Nothing.
[[nodiscard]] std::optional<std::int64_t> roundHalfAwayFromZero(double value) noexcept;

/// @brief Rounds @p value to the nearest integer, ties to even, and converts it to
///        `std::int64_t` if it is in the `Integer` range (`round_banker()`, plan 0004
///        section 4.7.3).
///
/// Same range check and conversion rule as roundHalfAwayFromZero.
///
/// @param value The value to round. Script values are always finite; a NaN or infinite input
///        yields no value.
/// @return The rounded integer; for example `2.5 -> 2`, `3.5 -> 4`, `-2.5 -> -2`, and
///         `0.5 -> 0`. No value if the rounded result is outside -2^63 .. 2^63 - 1 (the caller
///         raises `IntegerRange`) or @p value is not finite.
/// @throws Nothing.
[[nodiscard]] std::optional<std::int64_t> roundHalfToEven(double value) noexcept;

/// @brief Rounds @p value to the nearest multiple of 10^(-@p precision) under @p tieRule
///        (`round_float()` and `round_float_banker()`, plan 0004 section 4.7.4; DQ-1).
///
/// The digits rounded are those of the shortest fixed-notation decimal form of @p value, the
/// string `std::to_chars(first, last, value, std::chars_format::fixed)` produces with no
/// precision argument. A tie is a digit `5` at the first dropped position with no non-zero digit
/// after it in that string. The rounded digits are converted back with `std::from_chars`, so the
/// result is the `double` nearest (ties to even) to the exact decimal result. The work is done
/// in a bounded buffer with no recursion, and never scales by a power of ten in floating point.
///
/// Every @p precision is valid. It is clamped to a small range before any arithmetic and is
/// never negated, so `INT64_MIN` and `INT64_MAX` are safe. Clamping does not change the result:
/// a @p precision at least the number of fraction digits of the shortest form (always fewer than
/// 400) returns @p value, and any @p precision at most -309 returns zero.
///
/// The plan writes the signature as `roundToPrecision(double, std::int64_t, TieRule)`. Here
/// @p tieRule comes second, so the implicitly convertible `double` and `std::int64_t` are not
/// adjacent and can't be swapped by mistake (clang-tidy bugprone-easily-swappable-parameters).
///
/// @param value The value to round. Script values are always finite; a NaN or infinite input
///        yields no value.
/// @param tieRule How an exact tie in the shortest decimal form is broken.
/// @param precision The number of decimal places to keep; negative values round to a power of
///        ten before the decimal point (`1234.5` at `-2` is `1200.0`).
/// @return The rounded value, which is finite. A zero result may carry either sign; the `Float`
///         factory stores every zero as `+0.0` (plan 0004 section 4.6). No value if the correctly
///         rounded result is not finite, which happens only when rounding away from zero at a
///         negative precision near `DBL_MAX` (the caller raises `NonFiniteResult`), or if
///         @p value is not finite.
/// @throws Nothing.
[[nodiscard]] std::optional<double> roundToPrecision(double value, TieRule tieRule,
                                                     std::int64_t precision) noexcept;

/// @brief Rounds @p value down to the greatest integer less than or equal to it and converts it
///        to `std::int64_t` if it is in the `Integer` range (`floor()`, plan 0004 section 4.9).
///
/// The floored `double` is exact and independent of the floating-point rounding mode. It uses
/// the same range check and conversion rule as roundHalfAwayFromZero: the floored `double` `r`
/// is in range if and only if `-9223372036854775808.0 <= r && r < 9223372036854775808.0`, and it
/// is converted to `std::int64_t` only after that check (CERT FLP34).
///
/// @param value The value to floor. Script values are always finite; a NaN or infinite input
///        yields no value.
/// @return The floored integer; for example `2.7 -> 2`, `-2.1 -> -3`, `-0.5 -> -1`,
///         `0.0 -> 0`, `2.0 -> 2`, and `-9223372036854775808.0 -> INT64_MIN`. No value if the
///         floored result is outside -2^63 .. 2^63 - 1 (the caller raises `IntegerRange`) or
///         @p value is not finite.
/// @throws Nothing.
[[nodiscard]] std::optional<std::int64_t> floorToInteger(double value) noexcept;

/// @brief Rounds @p value up to the least integer greater than or equal to it and converts it
///        to `std::int64_t` if it is in the `Integer` range (`ceil()`, plan 0004 section 4.9).
///
/// Same exactness, range check, and conversion rule as floorToInteger, applied to the ceiled
/// `double`.
///
/// @param value The value to ceil. Script values are always finite; a NaN or infinite input
///        yields no value.
/// @return The ceiled integer; for example `2.1 -> 3`, `-2.7 -> -2`, `-0.5 -> 0`, `2.0 -> 2`,
///         `0.49999999999999994 -> 1`, and `-9223372036854775808.0 -> INT64_MIN`. No value if
///         the ceiled result is outside -2^63 .. 2^63 - 1 (for example
///         `9223372036854775807.0`, whose value is 2^63; the caller raises `IntegerRange`) or
///         @p value is not finite.
/// @throws Nothing.
[[nodiscard]] std::optional<std::int64_t> ceilToInteger(double value) noexcept;

} // namespace philios
