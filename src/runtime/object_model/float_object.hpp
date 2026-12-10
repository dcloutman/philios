#pragma once

/// @file
/// @brief The built-in `Float` type: a finite IEEE-754 binary64 value (plan 0004 §4.3, §4.6, D2,
///        D9, D10, DQ-3, DR-2).

#include "runtime/object_model/object.hpp"

#include <limits>
#include <memory>

namespace philios {

/// @brief An immutable Philios `Float`. Its storage is private to this class.
///
/// **Invariants (plan 0004 §4.3, §4.6).** The stored value is finite (never NaN, `+Infinity`, or
/// `-Infinity`) and is never negative zero. Both are enforced by Float::create, the only way to
/// construct a Float; every zero a Float holds is `+0.0`, so equal Float values are
/// bit-identical.
///
/// Compares by value under IEEE-754 `==` (DQ-3; the comparison itself is `valuesEqual` in
/// `src/runtime/evaluator/type_check.hpp`). There is no canonical instance: each literal
/// evaluation or computation creates a new object owned by `std::shared_ptr`, like `Integer`. No
/// Float instance is process-global or `static` (AGENTS.md Core Architectural Constraint 1).
/// Not copyable or movable (inherited from Object).
class Float final : public ImmutableObject {
    /// @brief Construction key: only Float::create can name it, so only the factory constructs a
    ///        Float, while `std::make_shared` can still reach the public constructor.
    struct ConstructionKey {
        explicit ConstructionKey() = default;
    };

public:
    /// @brief Creates a Float holding @p value, enforcing the class invariants (plan 0004 §4.6).
    ///
    /// The single place where `-0.0` becomes `0.0`: the zero test is the comparison
    /// `value == 0.0`, never arithmetic such as `value + 0.0`, whose result depends on the
    /// rounding mode. Does not read or change the floating-point environment.
    ///
    /// Every producer must check its result with `std::isfinite` and raise the runtime error
    /// `NonFiniteResult` itself before calling this (§4.6); this check is defense in depth.
    /// @param value Any `double`.
    /// @return A new, uniquely owned Float. Its value() is @p value, except that `-0.0` is
    ///         stored as `+0.0`.
    /// @throws InternalError If @p value is NaN, `+Infinity`, or `-Infinity` (a producer missed
    ///         its check; exit 70, §5.4).
    /// @throws std::bad_alloc If the object cannot be allocated.
    [[nodiscard]] static std::shared_ptr<Float> create(double value);

    /// @brief Stores @p value unchanged. Reachable only through Float::create, which has
    ///        already validated and normalized @p value.
    /// @param key Proof that the caller is Float::create.
    /// @param value A finite value that is not negative zero (precondition).
    /// @throws Nothing.
    Float(ConstructionKey key, double value) noexcept;

    /// @return ObjectType::Float.
    /// @throws Nothing.
    [[nodiscard]] ObjectType objectType() const noexcept override;

    /// @brief The stored value, bit-exactly (DR-2 (a)). Never NaN, infinite, or `-0.0`.
    /// @throws Nothing.
    [[nodiscard]] double value() const noexcept;

private:
    /// @brief The storage type (plan 0004 §4.3, draft A.1). No other class depends on it.
    using FloatValue = double;
    static_assert(std::numeric_limits<FloatValue>::is_iec559 && sizeof(FloatValue) == 8,
                  "Interpreter requires 64-bit IEEE-754 double");

    FloatValue value_;
};

} // namespace philios
