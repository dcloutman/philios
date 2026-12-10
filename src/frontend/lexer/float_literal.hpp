#pragma once

/// @file
/// @brief Conversion and range check of `Float` literal text (plan 0004 §4.4, §5.1, §6.1; DQ-4).
///
/// Mirrors `integer_literal.hpp`: lives in the frontend so the lexer does not depend on the
/// runtime object model.

#include <optional>
#include <string_view>

namespace philios {

/// @brief Converts the text of a `Float` literal to its correctly rounded binary64 value and
///        decides whether it is in range (plan 0004 §4.4 "Value", "Overflow", "Underflow", and
///        "Range check implementation").
///
/// Uses `std::from_chars` with `std::chars_format::fixed` on the whole text, which is correctly
/// rounded (ties to even) and linear in the text's length; no recursion and no allocation
/// proportional to the input. "Out of range" is decided from the converted value, not only from
/// `std::errc::result_out_of_range`, because library implementations differ in whether they
/// report that code for subnormal results and in what value they store. Does not read or change
/// the floating-point environment.
///
/// @param literal The literal's whole text, including its `-` if negative; borrowed for the
///        duration of the call.
/// @pre The lexer has already checked that @p literal matches
///      `[ '-' ] wholeDigits '.' fractionDigits` (no leading zero in the whole part, at least one
///      fraction digit, nothing else), and has rejected a negative literal whose digits are all
///      zero (`negative zero literal`, DQ-2).
/// @return The correctly rounded value, which is finite. A literal whose digits are all zero
///         (`0.0`, `0.000`) yields `+0.0`. A literal that rounds to a subnormal yields that
///         subnormal, even if the library reports `result_out_of_range` for it. No value if the
///         correctly rounded value is infinite (magnitude at least 2^1024 - 2^970) or if the
///         literal has a non-zero digit and its correctly rounded value is zero (magnitude at
///         most 2^-1075; DQ-4). The caller raises `float literal out of range` at the literal's
///         first byte. Any other failure under the precondition also yields no value.
/// @throws Nothing.
[[nodiscard]] std::optional<double> parseDecimalFloat(std::string_view literal) noexcept;

} // namespace philios
