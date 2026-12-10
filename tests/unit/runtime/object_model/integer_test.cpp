// Unit tests for src/runtime/object_model/integer.hpp (plan 0001 §3.8, D20; T-RUN-4, task 3).

#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/object.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace philios::test {

TEST_CASE("T-RUN-4 Integer exit-status conversion maps negatives and extremes") {
    CHECK(Integer(-1).exitStatus() == 255);
    CHECK(Integer(-255).exitStatus() == 1);
    CHECK(Integer(-256).exitStatus() == 0);
    CHECK(Integer(std::numeric_limits<std::int64_t>::min()).exitStatus() == 0);
    CHECK(Integer(std::numeric_limits<std::int64_t>::max()).exitStatus() == 255);
}

TEST_CASE("Integer exit status for the T-RUN-1 values 42, 256, 300 (unit supplement)") {
    CHECK(Integer(42).exitStatus() == 42);
    CHECK(Integer(256).exitStatus() == 0);
    CHECK(Integer(300).exitStatus() == 44);
    CHECK(Integer(0).exitStatus() == 0);
}

TEST_CASE("Integer reports its object type") {
    CHECK(Integer(7).objectType() == ObjectType::Integer);
}

TEST_CASE("T4-FLT-INV-U-2 Integer::value returns the stored value unchanged") {
    STATIC_CHECK(noexcept(std::declval<const Integer&>().value()));
    STATIC_CHECK(std::is_same_v<decltype(std::declval<const Integer&>().value()), std::int64_t>);

    CHECK(Integer(0).value() == 0);
    CHECK(Integer(-1).value() == -1);
    CHECK(Integer(300).value() == 300);
    CHECK(Integer(std::numeric_limits<std::int64_t>::min()).value() ==
          std::numeric_limits<std::int64_t>::min());
    CHECK(Integer(std::numeric_limits<std::int64_t>::max()).value() ==
          std::numeric_limits<std::int64_t>::max());
}

TEST_CASE("T4-FLT-INV-U-2 Integer::value does not change the object's other results") {
    const Integer integer(-1);
    CHECK(integer.value() == -1);
    CHECK(integer.value() == -1);
    CHECK(integer.exitStatus() == 255);
    CHECK(integer.objectType() == ObjectType::Integer);
}

TEST_CASE("T4-FLT-INV-U-2 Integers with equal value() results satisfy equals") {
    const std::int64_t values[] = {0,
                                   -1,
                                   300,
                                   std::numeric_limits<std::int64_t>::min(),
                                   std::numeric_limits<std::int64_t>::max()};
    for (const std::int64_t value : values) {
        const Integer first(value);
        const Integer second(value);
        CHECK(first.value() == value);
        CHECK(first.value() == second.value());
        CHECK(first.equals(second));
        CHECK(second.equals(first));
    }
    CHECK(Integer(1).value() != Integer(2).value());
    CHECK_FALSE(Integer(1).equals(Integer(2)));
}

} // namespace philios::test
