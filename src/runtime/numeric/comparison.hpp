#pragma once

/// @file
/// @brief The exact comparison of an `Integer` with a `Float`, and the length check for joining
///        two strings, used by the comparison operators and the concatenation operator `.`.
///
/// Pure functions with no AST or object-model dependency. They take plain C++ values and return
/// plain C++ values; checking the operand classes, choosing the operator, and building the
/// resulting `Boolean` or `String` object are the caller's work. No function reads or changes the
/// floating-point environment, allocates, or holds state between calls.

#include <compare>
#include <cstddef>
#include <cstdint>

namespace philios {

/// @brief Compares an `Integer` with a `Float` by their exact mathematical values.
///
/// No operand is rounded: the `Integer` is never converted to `double`, so a difference that a
/// `double` cannot hold still decides the result. For example `9007199254740993` is greater
/// than `9007199254740992.0`, `INT64_MAX` is less than `9223372036854775808.0`, and `INT64_MIN`
/// is equal to `-9223372036854775808.0`.
///
/// The one result serves every comparison operator and both operand orders: `integer < value`
/// is `std::is_lt(result)`, `integer <= value` is `std::is_lteq(result)`, `integer > value` is
/// `std::is_gt(result)`, and `integer >= value` is `std::is_gteq(result)`; for the order
/// `value op integer`, `value < integer` is `std::is_gt(result)`, `value <= integer` is
/// `std::is_gteq(result)`, `value > integer` is `std::is_lt(result)`, and `value >= integer` is
/// `std::is_lteq(result)`.
///
/// @param integer The `Integer` operand.
/// @param value The `Float` operand. Every `Float` value is finite; a non-finite @p value is an
///        interpreter defect.
/// @return `std::strong_ordering::less`, `equal`, or `greater` for @p integer against @p value.
/// @throws InternalError if @p value is not finite (NaN or an infinity).
[[nodiscard]] std::strong_ordering compareIntegerToFloat(std::int64_t integer, double value);

/// @brief Gives the length of the string that joins two strings of the given lengths, after
///        checking that a `std::string` can hold it.
///
/// The check runs before any allocation, so the caller can size the result once and never
/// receives `std::length_error` or a length that has wrapped around. A length that does not fit
/// is reported as an allocation failure, like every other out-of-memory condition.
///
/// @param leftLength The length in bytes of the left operand.
/// @param rightLength The length in bytes of the right operand.
/// @pre @p leftLength and @p rightLength are each at most `std::string{}.max_size()`, as the
///      lengths of existing strings always are.
/// @return `leftLength + rightLength`, which is at most `std::string{}.max_size()`.
/// @throws std::bad_alloc if `leftLength + rightLength` exceeds `std::string{}.max_size()`.
[[nodiscard]] std::size_t concatenatedLength(std::size_t leftLength, std::size_t rightLength);

} // namespace philios
