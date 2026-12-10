#pragma once

/// @file
/// @brief The built-in `Integer` type: 64-bit signed (plan 0001 §3.6, §3.8, D2, D20).

#include "runtime/object_model/object.hpp"

#include <cstdint>

namespace philios {

/// @brief An immutable 64-bit signed integer. Its storage is private to this class.
///
/// No arithmetic exists in this plan; literal parsing is in the frontend (parseDecimalInteger).
class Integer final : public ImmutableObject {
public:
    /// @brief Constructs an Integer holding @p value.
    /// @throws Nothing.
    explicit Integer(std::int64_t value) noexcept;

    /// @return ObjectType::Integer.
    /// @throws Nothing.
    [[nodiscard]] ObjectType objectType() const noexcept override;

    /// @brief The process exit status for this value when returned by `main` (§3.8, D20).
    ///
    /// Computes `r = v % 256; if (r < 0) r += 256;` which cannot overflow.
    /// @return A value in [0, 255]; for example -1 -> 255, INT64_MIN -> 0, 300 -> 44.
    /// @throws Nothing.
    [[nodiscard]] int exitStatus() const noexcept;

    /// @brief Whether this Integer holds the same exact `std::int64_t` value as @p other.
    /// @throws Nothing.
    [[nodiscard]] bool equals(const Integer& other) const noexcept;

    /// @brief The stored value, unchanged (plan 0004 section 4.3, "Reading the value").
    ///
    /// This read-only accessor exists because of developer decision DR-2 (a): the arithmetic,
    /// `round_float` precision, and `intdiv` code paths (plan 0004 sections 4.7.4, 4.8, and 4.10)
    /// must read an Integer's value. The storage member stays private and is never exposed by
    /// reference.
    /// @return The exact `std::int64_t` this Integer was constructed with, including
    ///         `INT64_MIN` and `INT64_MAX`.
    /// @throws Nothing.
    [[nodiscard]] std::int64_t value() const noexcept;

private:
    std::int64_t value_;
};

} // namespace philios
