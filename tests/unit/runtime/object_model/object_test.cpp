// Unit tests for src/runtime/object_model/object.hpp (plan 0002 §3.4, D19; T2-TYPE-7, task 3).
//
// The draft's inheritance requirements, checked at compile time: Integer and String derive from
// ImmutableObject; ImmutableObject, NullObject, and Function derive from Object; NullObject and
// Function do not derive from ImmutableObject; Object is abstract. No object-model class is added
// or changed by plan 0002.
//
// Plan 0003 task 4 (§4.3, §4.9, §4.14.2, §6.3) adds Boolean (immutable, compared by value; derives
// from ImmutableObject) and Symbol (pure identity with no state; derives from Object directly,
// like NullObject), with their ObjectType tags.
//
// Plan 0004 task 4 (§4.3, §4.6, §6.2; DR-2 (a); T4-FLT-INV-U-1, T4-FLT-INV-U-2 `Float` part) adds
// Float (immutable, finite, never negative zero; derives from ImmutableObject), its ObjectType
// tag, its factory, and its value() accessor. Values are compared bit-exactly with std::bit_cast.

#include "runtime/object_model/object.hpp"

#include "common/errors.hpp"
#include "runtime/object_model/boolean.hpp"
#include "runtime/object_model/float_object.hpp"
#include "runtime/object_model/function.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/null_object.hpp"
#include "runtime/object_model/string_object.hpp"
#include "runtime/object_model/symbol.hpp"

#include <catch2/catch_test_macros.hpp>

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

namespace philios::test {
namespace {

static_assert(std::is_base_of_v<ImmutableObject, Integer>);
static_assert(std::is_base_of_v<ImmutableObject, String>);

static_assert(std::is_base_of_v<Object, ImmutableObject>);
static_assert(std::is_base_of_v<Object, NullObject>);
static_assert(std::is_base_of_v<Object, Function>);

static_assert(!std::is_base_of_v<ImmutableObject, NullObject>);
static_assert(!std::is_base_of_v<ImmutableObject, Function>);

static_assert(std::is_abstract_v<Object>);

} // namespace

TEST_CASE("T2-TYPE-7 the object-model inheritance requirements hold") {
    // The static_asserts above are the test; this case records it in the test report.
    STATIC_CHECK(std::is_base_of_v<ImmutableObject, Integer>);
    STATIC_CHECK(std::is_base_of_v<ImmutableObject, String>);
    STATIC_CHECK(std::is_base_of_v<Object, ImmutableObject>);
    STATIC_CHECK(std::is_base_of_v<Object, NullObject>);
    STATIC_CHECK(std::is_base_of_v<Object, Function>);
    STATIC_CHECK_FALSE(std::is_base_of_v<ImmutableObject, NullObject>);
    STATIC_CHECK_FALSE(std::is_base_of_v<ImmutableObject, Function>);
    STATIC_CHECK(std::is_abstract_v<Object>);
}

namespace {

// Plan 0003 task 4: inheritance, finality, and construction contracts of the new classes.
static_assert(std::is_base_of_v<ImmutableObject, Boolean>);
static_assert(std::is_base_of_v<Object, Symbol>);
static_assert(!std::is_base_of_v<ImmutableObject, Symbol>);
static_assert(std::is_final_v<Boolean>);
static_assert(std::is_final_v<Symbol>);

static_assert(std::is_nothrow_constructible_v<Boolean, bool>);
static_assert(!std::is_convertible_v<bool, Boolean>); // explicit
static_assert(!std::is_default_constructible_v<Boolean>);
static_assert(std::is_nothrow_default_constructible_v<Symbol>);

// Not copyable or movable, like Object (CERT OOP51).
template <typename T>
constexpr bool kNeitherCopyableNorMovable =
    !std::is_copy_constructible_v<T> && !std::is_copy_assignable_v<T> &&
    !std::is_move_constructible_v<T> && !std::is_move_assignable_v<T>;

static_assert(kNeitherCopyableNorMovable<Boolean>);
static_assert(kNeitherCopyableNorMovable<Symbol>);

// A Symbol is pure identity (§4.14.2): it carries no state beyond the Object base, so it is the
// same size as the stateless NullObject (no name, AST pointer, or source view).
static_assert(sizeof(Symbol) == sizeof(NullObject));

} // namespace

TEST_CASE("Plan 0003 Boolean and Symbol meet the object-model class requirements") {
    // The static_asserts above are the test; this case records it in the test report.
    STATIC_CHECK(std::is_base_of_v<ImmutableObject, Boolean>);
    STATIC_CHECK(std::is_base_of_v<Object, Symbol>);
    STATIC_CHECK_FALSE(std::is_base_of_v<ImmutableObject, Symbol>);
    STATIC_CHECK(kNeitherCopyableNorMovable<Boolean>);
    STATIC_CHECK(kNeitherCopyableNorMovable<Symbol>);
    STATIC_CHECK(sizeof(Symbol) == sizeof(NullObject));
}

TEST_CASE("Plan 0003 Boolean and Symbol report their object types") {
    SECTION("directly") {
        CHECK(Boolean(true).objectType() == ObjectType::Boolean);
        CHECK(Boolean(false).objectType() == ObjectType::Boolean);
        CHECK(Symbol().objectType() == ObjectType::Symbol);
    }

    SECTION("through an owning Object reference") {
        const std::shared_ptr<const Object> trueValue = std::make_shared<Boolean>(true);
        const std::shared_ptr<const Object> falseValue = std::make_shared<Boolean>(false);
        const std::shared_ptr<const Object> symbol = std::make_shared<Symbol>();
        CHECK(trueValue->objectType() == ObjectType::Boolean);
        CHECK(falseValue->objectType() == ObjectType::Boolean);
        CHECK(symbol->objectType() == ObjectType::Symbol);
    }

    SECTION("the new tags are distinct from every existing tag") {
        for (const ObjectType existing :
             {ObjectType::Integer, ObjectType::String, ObjectType::Null, ObjectType::Function}) {
            CHECK(existing != ObjectType::Boolean);
            CHECK(existing != ObjectType::Symbol);
        }
        CHECK(ObjectType::Boolean != ObjectType::Symbol);
    }
}

TEST_CASE("Plan 0003 Boolean holds the value it was constructed with") {
    const Boolean trueValue(true);
    const Boolean falseValue(false);
    CHECK(trueValue.value());
    CHECK_FALSE(falseValue.value());

    // Reading the value does not change it (immutable).
    CHECK(trueValue.value());
    CHECK_FALSE(falseValue.value());

    // Each construction is a separate object (no canonical instances); equal values stay equal.
    const auto first = std::make_shared<const Boolean>(true);
    const auto second = std::make_shared<const Boolean>(true);
    CHECK(first.get() != second.get());
    CHECK(first->value());
    CHECK(second->value());
}

TEST_CASE("Plan 0003 distinct Symbol objects are distinct instances") {
    const auto first = std::make_shared<const Symbol>();
    const auto second = std::make_shared<const Symbol>();
    REQUIRE(first != nullptr);
    REQUIRE(second != nullptr);
    CHECK(first.get() != second.get());

    // An owning copy refers to the same symbol (identity is preserved by copies).
    const std::shared_ptr<const Object> copy = first;
    CHECK(copy.get() == first.get());
    CHECK(copy.get() != second.get());

    // Symbols are owned by the references that hold them (§6.3): an owning copy keeps the symbol
    // alive after the original reference is released, and it expires with the last owner.
    std::shared_ptr<const Symbol> original = std::make_shared<const Symbol>();
    const std::weak_ptr<const Symbol> observer = original;
    std::shared_ptr<const Object> holder = original;
    original.reset();
    CHECK_FALSE(observer.expired());
    CHECK(holder->objectType() == ObjectType::Symbol);
    holder.reset();
    CHECK(observer.expired());
}

TEST_CASE("Plan 0003 Integer::equals compares exact stored values") {
    CHECK(Integer{1}.equals(Integer{1}));
    CHECK_FALSE(Integer{1}.equals(Integer{2}));

    constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    CHECK(Integer{kMin}.equals(Integer{kMin}));
    CHECK(Integer{kMax}.equals(Integer{kMax}));
    CHECK_FALSE(Integer{kMin}.equals(Integer{0}));
    CHECK_FALSE(Integer{kMax}.equals(Integer{-1}));
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 4: the Float class (§4.3, §4.6, §6.2; DR-2 (a); T4-FLT-INV-U-1, T4-FLT-INV-U-2).
// ---------------------------------------------------------------------------------------------

namespace {

// Including float_object.hpp compiles its storage static_assert (T4-FLT-INV-U-1).
static_assert(std::is_base_of_v<ImmutableObject, Float>);
static_assert(std::is_final_v<Float>);
static_assert(kNeitherCopyableNorMovable<Float>);
// Only the factory constructs a Float: no conversion from, or construction with, a bare double.
static_assert(!std::is_constructible_v<Float, double>);
static_assert(!std::is_convertible_v<double, Float>);
static_assert(!std::is_default_constructible_v<Float>);

/// The bit pattern of @p value, for bit-exact comparisons (distinguishes `0.0` from `-0.0`).
[[nodiscard]] std::uint64_t floatBits(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

constexpr double kDblMax = std::numeric_limits<double>::max();
constexpr double kSmallestSubnormal = std::numeric_limits<double>::denorm_min();

} // namespace

TEST_CASE("Plan 0004 Float meets the object-model class requirements") {
    // The static_asserts above are the test; this case records it in the test report.
    STATIC_CHECK(std::is_base_of_v<ImmutableObject, Float>);
    STATIC_CHECK(std::is_final_v<Float>);
    STATIC_CHECK(kNeitherCopyableNorMovable<Float>);
    STATIC_CHECK_FALSE(std::is_constructible_v<Float, double>);
}

TEST_CASE("T4-FLT-INV-U-1 the Float factory rejects non-finite values with InternalError") {
    CHECK_THROWS_AS(Float::create(std::numeric_limits<double>::quiet_NaN()), InternalError);
    CHECK_THROWS_AS(Float::create(std::numeric_limits<double>::infinity()), InternalError);
    CHECK_THROWS_AS(Float::create(-std::numeric_limits<double>::infinity()), InternalError);
}

TEST_CASE("T4-FLT-INV-U-1 the Float factory stores finite extremes unchanged") {
    const std::shared_ptr<const Float> largest = Float::create(kDblMax);
    REQUIRE(largest != nullptr);
    CHECK(floatBits(largest->value()) == floatBits(kDblMax));

    const std::shared_ptr<const Float> negativeLargest = Float::create(-kDblMax);
    REQUIRE(negativeLargest != nullptr);
    CHECK(floatBits(negativeLargest->value()) == floatBits(-kDblMax));

    const std::shared_ptr<const Float> tiny = Float::create(kSmallestSubnormal);
    REQUIRE(tiny != nullptr);
    CHECK(floatBits(tiny->value()) == floatBits(kSmallestSubnormal));
}

TEST_CASE("T4-FLT-INV-U-1 the Float factory stores -0.0 as 0.0") {
    const std::shared_ptr<const Float> fromNegativeZero = Float::create(-0.0);
    REQUIRE(fromNegativeZero != nullptr);
    CHECK(floatBits(fromNegativeZero->value()) == floatBits(0.0));
    CHECK_FALSE(std::signbit(fromNegativeZero->value()));

    const std::shared_ptr<const Float> fromZero = Float::create(0.0);
    REQUIRE(fromZero != nullptr);
    CHECK(floatBits(fromZero->value()) == floatBits(0.0));
    CHECK_FALSE(std::signbit(fromZero->value()));
}

TEST_CASE("T4-FLT-INV-U-2 Float::value returns the stored double bit-exactly") {
    STATIC_CHECK(noexcept(std::declval<const Float&>().value()));

    for (const double stored : {1.5, -1.5, kDblMax, kSmallestSubnormal}) {
        INFO("stored bits " << floatBits(stored));
        const std::shared_ptr<const Float> value = Float::create(stored);
        REQUIRE(value != nullptr);
        CHECK(floatBits(value->value()) == floatBits(stored));
        // Reading the value does not change it (immutable).
        CHECK(floatBits(value->value()) == floatBits(stored));
    }

    const std::shared_ptr<const Float> zero = Float::create(-0.0);
    REQUIRE(zero != nullptr);
    CHECK(floatBits(zero->value()) == floatBits(0.0));
    CHECK_FALSE(std::signbit(zero->value()));
}

TEST_CASE("Plan 0004 Float reports its object type") {
    SECTION("directly and through an owning Object reference") {
        const std::shared_ptr<const Float> value = Float::create(1.5);
        REQUIRE(value != nullptr);
        CHECK(value->objectType() == ObjectType::Float);
        const std::shared_ptr<const Object> asObject = value;
        CHECK(asObject->objectType() == ObjectType::Float);
    }

    SECTION("the new tag is distinct from every existing tag") {
        for (const ObjectType existing :
             {ObjectType::Integer, ObjectType::String, ObjectType::Null, ObjectType::Function,
              ObjectType::Boolean, ObjectType::Symbol}) {
            CHECK(existing != ObjectType::Float);
        }
    }

    SECTION("each creation is a separate object (no canonical instance)") {
        const std::shared_ptr<const Float> first = Float::create(1.5);
        const std::shared_ptr<const Float> second = Float::create(1.5);
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
    }
}

} // namespace philios::test
