#pragma once

/// @file
/// @brief Value conversions for the casts `(String)` of an `Integer`, `(String)` of a `Float`,
///        and `(Float)` of an `Integer`.
///
/// Pure functions with no AST or object-model dependency. They take plain C++ values and return
/// plain C++ values; building the resulting `String` or `Float` object, and deciding which
/// conversion a cast needs, are the caller's work. Text is produced only with `std::to_chars`:
/// no `std::to_string`, no stream, and no locale. No function reads or changes the
/// floating-point environment or holds state between calls.

#include <cstdint>
#include <string>

namespace philios {

/// @brief Writes an `Integer` as decimal text.
///
/// The text is base 10, has a leading `-` for a negative value only, has no `+`, no leading
/// zeros, and no separators. Every value is valid, including `INT64_MIN`.
///
/// @param value The `Integer` value.
/// @return The decimal text; for example `0` gives `"0"`, `42` gives `"42"`, and `INT64_MIN`
///         gives `"-9223372036854775808"`.
/// @throws std::bad_alloc if the returned string cannot be allocated.
[[nodiscard]] std::string integerToDecimalText(std::int64_t value);

/// @brief Writes a `Float` as the shortest decimal text that reads back to the same value, in
///        positional notation.
///
/// The text holds the shortest sequence of decimal digits that converts back to exactly
/// @p value. It never uses an exponent, always contains a `.` with at least one digit on each
/// side, and has a leading `-` for a negative value only. It is a valid `Float` literal that
/// reads back to @p value. Extreme magnitudes give long text, about 310 characters for
/// `DBL_MAX` and about 330 for the smallest subnormal. A text is never truncated.
///
/// @param value The `Float` value.
/// @pre @p value is finite and is not `-0.0`.
/// @return The text; for example `1.0` gives `"1.0"`, `-1.5` gives `"-1.5"`, `0.1 + 0.2` gives
///         `"0.30000000000000004"`, and `1e21` gives `"1000000000000000000000.0"`.
/// @throws InternalError if the text cannot be formatted completely.
/// @throws std::bad_alloc if the returned string cannot be allocated.
[[nodiscard]] std::string floatToDecimalText(double value);

/// @brief Converts an `Integer` to the nearest `double`, ties to even, for the `(Float)` cast.
///
/// This is the same conversion that mixed `Integer` and `Float` arithmetic uses. Magnitudes
/// above 2^53 may lose precision: 9007199254740993 gives 2^53, `INT64_MAX` gives 2^63, and
/// `INT64_MIN` gives -2^63. The result is always finite, and `0` gives `+0.0`, never `-0.0`.
///
/// @param value The `Integer` value.
/// @return The nearest `double`.
/// @throws Nothing.
[[nodiscard]] double integerToNearestDouble(std::int64_t value) noexcept;

} // namespace philios
