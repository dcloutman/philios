// Unit tests for src/runtime/numeric/arithmetic.hpp (plan 0004 sections 4.6, 4.8.3, 4.8.4,
// 4.8.5, 4.8.9, 6.2; the arithmetic core: T4-OP-INT-1, T4-OP-FLT-1, -2, T4-OP-DIV-1, -2,
// T4-OP-MOD-1, -2, T4-OP-POW-1 to -5 core values, and the T4-NEG-2 and T4-NEG-3 negation core).
// Plan 0004 task 18 (sections 4.10, 6.2): floorDivide, the `intdiv` core (T4-IDIV-1 values and
// T4-IDIV-3 error codes).
//
// Integer results are compared exactly. Non-zero double results are compared bit-exactly with
// std::bit_cast (plan 0004 section 9 "Observability note"). The core may return a zero of either
// sign, because the Float factory stores every zero as +0.0 (plan 0004 section 4.6), so zero
// results are compared with == 0.0 here; the end-to-end tests check the final Float bit-exactly.
//
// A mixed or `/` case converts its Integer operand with integerToFloat, as the evaluator does
// (plan 0004 section 4.8.3). These tests run under UBSan in build-asan; a signed overflow,
// float-cast overflow, or division by zero in the core fails them there.

#include "runtime/numeric/arithmetic.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string_view>
#include <type_traits>
#include <variant>

namespace philios::test {
namespace {

/// The IEEE-754 bit pattern of @p value, so `-0.0` and `+0.0` compare different.
[[nodiscard]] std::uint64_t bitsOf(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

constexpr std::int64_t kInt64Min = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kInt64Max = std::numeric_limits<std::int64_t>::max();
constexpr double kDblMax = std::numeric_limits<double>::max();
constexpr double kSmallestSubnormal = std::numeric_limits<double>::denorm_min();

/// 2^63, the double nearest to INT64_MAX and the exact magnitude of INT64_MIN.
constexpr double kTwoTo63 = 9223372036854775808.0;
/// 2^53 + 1, the smallest positive Integer a double cannot hold.
constexpr std::int64_t kTwoTo53PlusOne = 9007199254740993;
/// 0.1 + 0.2 in binary64.
constexpr double kPointOnePlusPointTwo = 0.30000000000000004;

static_assert(kTwoTo63 == 0x1p63);
static_assert(kPointOnePlusPointTwo != 0.3);

// The arithmetic core is noexcept and returns a value or an error code (plan 0004 section 4.11).
static_assert(noexcept(wrappingAdd(0, 0)));
static_assert(noexcept(wrappingSubtract(0, 0)));
static_assert(noexcept(wrappingMultiply(0, 0)));
static_assert(noexcept(wrappingNegate(0)));
static_assert(noexcept(integerRemainder(0, 1)));
static_assert(noexcept(integerPower(0, 0)));
static_assert(noexcept(integerToFloat(0)));
static_assert(noexcept(floatAdd(0.0, 0.0)));
static_assert(noexcept(floatSubtract(0.0, 0.0)));
static_assert(noexcept(floatMultiply(0.0, 0.0)));
static_assert(noexcept(floatDivide(0.0, 1.0)));
static_assert(noexcept(floatPower(0.0, 0.0)));
static_assert(noexcept(floatNegate(0.0)));
static_assert(std::is_same_v<decltype(wrappingAdd(0, 0)), std::int64_t>);
static_assert(std::is_same_v<decltype(wrappingNegate(0)), std::int64_t>);
static_assert(std::is_same_v<decltype(integerRemainder(0, 1)), IntegerResult>);
static_assert(std::is_same_v<decltype(integerPower(0, 0)), IntegerPowerResult>);
static_assert(std::is_same_v<decltype(integerToFloat(0)), double>);
static_assert(std::is_same_v<decltype(floatAdd(0.0, 0.0)), FloatResult>);
static_assert(std::is_same_v<decltype(floatDivide(0.0, 1.0)), FloatResult>);
static_assert(std::is_same_v<decltype(floatPower(0.0, 0.0)), FloatResult>);
static_assert(std::is_same_v<decltype(floatNegate(0.0)), double>);

/// Checks @p actual against @p expected: bit-exactly, or with == 0.0 for a zero.
void checkDouble(double actual, double expected) {
    INFO("actual bits " << bitsOf(actual) << ", expected bits " << bitsOf(expected));
    if (expected == 0.0) {
        CHECK(actual == 0.0);
    } else {
        CHECK(bitsOf(actual) == bitsOf(expected));
    }
}

/// Requires that @p result holds a `double` and checks it with checkDouble.
template <typename Result>
void checkFloatValue(const Result& result, double expected) {
    const double* actual = std::get_if<double>(&result);
    REQUIRE(actual != nullptr);
    checkDouble(*actual, expected);
}

/// Requires that @p result holds an `std::int64_t` equal to @p expected.
template <typename Result>
void checkIntegerValue(const Result& result, std::int64_t expected) {
    const std::int64_t* actual = std::get_if<std::int64_t>(&result);
    REQUIRE(actual != nullptr);
    CHECK(*actual == expected);
}

/// Requires that @p result holds the error @p expected.
template <typename Result>
void checkError(const Result& result, ArithmeticError expected) {
    const ArithmeticError* actual = std::get_if<ArithmeticError>(&result);
    REQUIRE(actual != nullptr);
    CHECK(*actual == expected);
}

/// One wrapping Integer operation and its expected result.
struct IntegerCase {
    std::string_view label;
    std::int64_t lhs{0};
    std::int64_t rhs{0};
    std::int64_t expected{0};
};

/// One Float operation with a value result.
struct FloatCase {
    std::string_view label;
    double lhs{0.0};
    double rhs{0.0};
    double expected{0.0};
};

/// One operation with an error result.
struct FloatErrorCase {
    std::string_view label;
    double lhs{0.0};
    double rhs{0.0};
    ArithmeticError expected{ArithmeticError::NonFiniteResult};
};

} // namespace

TEST_CASE("T4-OP-INT-1 Integer +, -, and * wrap modulo 2^64", "[arithmetic]") {
    SECTION("+") {
        constexpr std::array cases{
            IntegerCase{"INT64_MAX + 1", kInt64Max, 1, kInt64Min},
            IntegerCase{"INT64_MIN + -1", kInt64Min, -1, kInt64Max},
            IntegerCase{"INT64_MAX + INT64_MAX", kInt64Max, kInt64Max, -2},
            IntegerCase{"INT64_MIN + INT64_MIN", kInt64Min, kInt64Min, 0},
            IntegerCase{"1 + 1", 1, 1, 2},
            IntegerCase{"-5 + 3", -5, 3, -2},
        };
        for (const IntegerCase& testCase : cases) {
            INFO(testCase.label);
            CHECK(wrappingAdd(testCase.lhs, testCase.rhs) == testCase.expected);
        }
    }
    SECTION("-") {
        constexpr std::array cases{
            IntegerCase{"INT64_MIN - 1", kInt64Min, 1, kInt64Max},
            IntegerCase{"0 - INT64_MIN", 0, kInt64Min, kInt64Min},
            IntegerCase{"INT64_MAX - -1", kInt64Max, -1, kInt64Min},
            IntegerCase{"-1 - INT64_MAX", -1, kInt64Max, kInt64Min},
            IntegerCase{"7 - 10", 7, 10, -3},
            IntegerCase{"0 - 5", 0, 5, -5},
        };
        for (const IntegerCase& testCase : cases) {
            INFO(testCase.label);
            CHECK(wrappingSubtract(testCase.lhs, testCase.rhs) == testCase.expected);
        }
    }
    SECTION("*") {
        constexpr std::array cases{
            IntegerCase{"INT64_MAX * 2", kInt64Max, 2, -2},
            IntegerCase{"INT64_MIN * -1", kInt64Min, -1, kInt64Min},
            IntegerCase{"-1 * INT64_MIN", -1, kInt64Min, kInt64Min},
            IntegerCase{"INT64_MIN * INT64_MIN", kInt64Min, kInt64Min, 0},
            IntegerCase{"INT64_MAX * INT64_MAX", kInt64Max, kInt64Max, 1},
            IntegerCase{"3 * -4", 3, -4, -12},
            IntegerCase{"-3 * -4", -3, -4, 12},
            IntegerCase{"0 * INT64_MIN", 0, kInt64Min, 0},
        };
        for (const IntegerCase& testCase : cases) {
            INFO(testCase.label);
            CHECK(wrappingMultiply(testCase.lhs, testCase.rhs) == testCase.expected);
        }
    }
}

TEST_CASE("T4-NEG-2 Integer unary minus wraps; INT64_MIN negates to itself", "[arithmetic]") {
    CHECK(wrappingNegate(kInt64Min) == kInt64Min);
    CHECK(wrappingNegate(kInt64Max) == -9223372036854775807);
    CHECK(wrappingNegate(-9223372036854775807) == kInt64Max);
    CHECK(wrappingNegate(5) == -5);
    CHECK(wrappingNegate(-5) == 5);
    CHECK(wrappingNegate(0) == 0);

    SECTION("negation equals 0 - v") {
        constexpr std::array<std::int64_t, 7> values{kInt64Min, kInt64Min + 1, -5, 0, 5,
                                                     kInt64Max - 1, kInt64Max};
        for (const std::int64_t value : values) {
            INFO("value " << value);
            CHECK(wrappingNegate(value) == wrappingSubtract(0, value));
        }
    }
}

TEST_CASE("T4-OP-MOD-1 Integer % has the sign of the dividend", "[arithmetic]") {
    constexpr std::array cases{
        IntegerCase{"-7 % 3", -7, 3, -1},
        IntegerCase{"7 % -3", 7, -3, 1},
        IntegerCase{"-7 % -3", -7, -3, -1},
        IntegerCase{"7 % 3", 7, 3, 1},
        IntegerCase{"0 % 5", 0, 5, 0},
        IntegerCase{"INT64_MIN % -1", kInt64Min, -1, 0},
        IntegerCase{"INT64_MIN % INT64_MAX", kInt64Min, kInt64Max, -1},
        IntegerCase{"INT64_MAX % INT64_MIN", kInt64Max, kInt64Min, kInt64Max},
        IntegerCase{"5 % -1", 5, -1, 0},
        IntegerCase{"INT64_MIN % 1", kInt64Min, 1, 0},
        IntegerCase{"INT64_MIN % INT64_MIN", kInt64Min, kInt64Min, 0},
    };
    for (const IntegerCase& testCase : cases) {
        INFO(testCase.label);
        checkIntegerValue(integerRemainder(testCase.lhs, testCase.rhs), testCase.expected);
    }
}

TEST_CASE("T4-OP-MOD-2 Integer % by zero is DivisionByZero", "[arithmetic]") {
    constexpr std::array<std::int64_t, 4> dividends{5, 0, kInt64Min, kInt64Max};
    for (const std::int64_t dividend : dividends) {
        INFO("dividend " << dividend);
        checkError(integerRemainder(dividend, 0), ArithmeticError::DivisionByZero);
    }
}

TEST_CASE("T4-OP-FLT-1 Float and mixed +, -, * are IEEE-754 operations", "[arithmetic]") {
    SECTION("values") {
        checkFloatValue(floatAdd(0.5, 0.25), 0.75);
        checkFloatValue(floatMultiply(1.5, integerToFloat(2)), 3.0);
        checkFloatValue(floatSubtract(integerToFloat(2), 0.5), 1.5);
        checkFloatValue(floatAdd(integerToFloat(kTwoTo53PlusOne), 0.0), 9007199254740992.0);
    }
    SECTION("0.1 + 0.2 is 0.30000000000000004, not 0.3") {
        const FloatResult sum = floatAdd(0.1, 0.2);
        checkFloatValue(sum, kPointOnePlusPointTwo);
        const double* actual = std::get_if<double>(&sum);
        REQUIRE(actual != nullptr);
        CHECK(bitsOf(*actual) != bitsOf(0.3));
    }
    SECTION("zero results are values, not errors") {
        checkFloatValue(floatMultiply(0.0, -1.0), 0.0);
        checkFloatValue(floatSubtract(1.5, 1.5), 0.0);
        checkFloatValue(floatAdd(kSmallestSubnormal, -kSmallestSubnormal), 0.0);
    }
    SECTION("underflow to a subnormal or to zero is not an error") {
        checkFloatValue(floatMultiply(0x1p-600, 0x1p-600), 0.0);
        checkFloatValue(floatMultiply(kSmallestSubnormal, 0.5), 0.0);
        checkFloatValue(floatMultiply(kSmallestSubnormal, kSmallestSubnormal), 0.0);
        checkFloatValue(floatMultiply(0x1p-1000, 0x1p-74), kSmallestSubnormal);
    }
    SECTION("the largest finite results stay values") {
        checkFloatValue(floatAdd(kDblMax, 0x1p969), kDblMax);
        checkFloatValue(floatSubtract(-kDblMax, 0x1p969), -kDblMax);
        checkFloatValue(floatMultiply(kDblMax, 1.0), kDblMax);
        checkFloatValue(floatMultiply(kDblMax, -1.0), -kDblMax);
    }
}

TEST_CASE("T4-OP-FLT-2 a non-finite +, -, *, or / result is NonFiniteResult", "[arithmetic]") {
    SECTION("+") {
        checkError(floatAdd(kDblMax, kDblMax), ArithmeticError::NonFiniteResult);
        checkError(floatAdd(-kDblMax, -kDblMax), ArithmeticError::NonFiniteResult);
        // DBL_MAX + 2^970 is the overflow midpoint 2^1024 - 2^970; it rounds to Infinity.
        checkError(floatAdd(kDblMax, 0x1p970), ArithmeticError::NonFiniteResult);
    }
    SECTION("-") {
        // 0 - DBL_MAX - DBL_MAX: the first step is finite, the second overflows.
        const FloatResult first = floatSubtract(integerToFloat(0), kDblMax);
        checkFloatValue(first, -kDblMax);
        checkError(floatSubtract(-kDblMax, kDblMax), ArithmeticError::NonFiniteResult);
        checkError(floatSubtract(kDblMax, -kDblMax), ArithmeticError::NonFiniteResult);
    }
    SECTION("*") {
        checkError(floatMultiply(kDblMax, integerToFloat(2)), ArithmeticError::NonFiniteResult);
        checkError(floatMultiply(kDblMax, -2.0), ArithmeticError::NonFiniteResult);
        checkError(floatMultiply(0x1p600, 0x1p600), ArithmeticError::NonFiniteResult);
    }
    SECTION("/") {
        checkError(floatDivide(kDblMax, 0.5), ArithmeticError::NonFiniteResult);
        checkError(floatDivide(-kDblMax, 0.5), ArithmeticError::NonFiniteResult);
        checkError(floatDivide(1.0, kSmallestSubnormal), ArithmeticError::NonFiniteResult);
    }
}

TEST_CASE("T4-OP-DIV-1 / gives the IEEE-754 quotient of the converted operands",
          "[arithmetic]") {
    constexpr std::array cases{
        FloatCase{"7 / 2", 7.0, 2.0, 3.5},
        FloatCase{"6 / 3", 6.0, 3.0, 2.0},
        FloatCase{"-7 / 2", -7.0, 2.0, -3.5},
        FloatCase{"1 / 4", 1.0, 4.0, 0.25},
        FloatCase{"1.5 / -0.5", 1.5, -0.5, -3.0},
        FloatCase{"0.0 / 5.0", 0.0, 5.0, 0.0},
        FloatCase{"smallest subnormal / 2", kSmallestSubnormal, 2.0, 0.0},
    };
    for (const FloatCase& testCase : cases) {
        INFO(testCase.label);
        checkFloatValue(floatDivide(testCase.lhs, testCase.rhs), testCase.expected);
    }

    SECTION("Integer operands are converted first") {
        checkFloatValue(floatDivide(integerToFloat(7), integerToFloat(2)), 3.5);
        checkFloatValue(floatDivide(integerToFloat(6), integerToFloat(3)), 2.0);
        checkFloatValue(floatDivide(integerToFloat(-7), integerToFloat(2)), -3.5);
        checkFloatValue(floatDivide(integerToFloat(kInt64Min), integerToFloat(-1)), kTwoTo63);
        checkFloatValue(floatDivide(integerToFloat(kTwoTo53PlusOne), integerToFloat(1)),
                        9007199254740992.0);
    }
}

TEST_CASE("T4-OP-DIV-2 a zero divisor of / is DivisionByZero before dividing", "[arithmetic]") {
    constexpr std::array cases{
        FloatErrorCase{"1 / 0", 1.0, 0.0, ArithmeticError::DivisionByZero},
        FloatErrorCase{"0 / 0", 0.0, 0.0, ArithmeticError::DivisionByZero},
        FloatErrorCase{"1.0 / 0.0", 1.0, 0.0, ArithmeticError::DivisionByZero},
        FloatErrorCase{"0.0 / 0.0", 0.0, 0.0, ArithmeticError::DivisionByZero},
        FloatErrorCase{"1 / 0.0", 1.0, 0.0, ArithmeticError::DivisionByZero},
        FloatErrorCase{"DBL_MAX / 0.0", kDblMax, 0.0, ArithmeticError::DivisionByZero},
        // A zero from the rounding core may be -0.0 before the Float factory normalizes it
        // (round_float(-0.4)); it is still a zero divisor.
        FloatErrorCase{"1.5 / -0.0", 1.5, -0.0, ArithmeticError::DivisionByZero},
    };
    for (const FloatErrorCase& testCase : cases) {
        INFO(testCase.label);
        checkError(floatDivide(testCase.lhs, testCase.rhs), testCase.expected);
    }

    SECTION("Integer zero divisors are converted first") {
        checkError(floatDivide(integerToFloat(1), integerToFloat(0)),
                   ArithmeticError::DivisionByZero);
        checkError(floatDivide(integerToFloat(0), integerToFloat(0)),
                   ArithmeticError::DivisionByZero);
        checkError(floatDivide(integerToFloat(1), 0.0), ArithmeticError::DivisionByZero);
    }
}

TEST_CASE("Plan 0004 section 4.8.3 an Integer converts to the nearest double, ties to even",
          "[arithmetic]") {
    checkDouble(integerToFloat(0), 0.0);
    CHECK(bitsOf(integerToFloat(0)) == bitsOf(0.0));
    checkDouble(integerToFloat(1), 1.0);
    checkDouble(integerToFloat(-1), -1.0);
    checkDouble(integerToFloat(kTwoTo53PlusOne), 9007199254740992.0);
    checkDouble(integerToFloat(9007199254740995), 9007199254740996.0);
    checkDouble(integerToFloat(kInt64Max), kTwoTo63);
    checkDouble(integerToFloat(kInt64Min), -kTwoTo63);
}

TEST_CASE("T4-OP-POW-1 Integer ** with a non-negative exponent wraps modulo 2^64",
          "[arithmetic]") {
    constexpr std::array cases{
        IntegerCase{"0 ** 0", 0, 0, 1},
        IntegerCase{"2 ** 10", 2, 10, 1024},
        IntegerCase{"2 ** 62", 2, 62, 4611686018427387904},
        IntegerCase{"2 ** 63", 2, 63, kInt64Min},
        IntegerCase{"2 ** 64", 2, 64, 0},
        IntegerCase{"3 ** 2", 3, 2, 9},
        IntegerCase{"1 ** INT64_MAX", 1, kInt64Max, 1},
        IntegerCase{"-2 ** 63", -2, 63, kInt64Min},
        IntegerCase{"-2 ** 3", -2, 3, -8},
        IntegerCase{"-1 ** INT64_MAX", -1, kInt64Max, -1},
        IntegerCase{"-1 ** 0", -1, 0, 1},
        IntegerCase{"0 ** 1", 0, 1, 0},
        IntegerCase{"0 ** INT64_MAX", 0, kInt64Max, 0},
        IntegerCase{"INT64_MIN ** 1", kInt64Min, 1, kInt64Min},
        IntegerCase{"INT64_MIN ** 2", kInt64Min, 2, 0},
        IntegerCase{"INT64_MAX ** 2", kInt64Max, 2, 1},
        IntegerCase{"3 ** 64", 3, 64, 8733086111712066817},
    };
    for (const IntegerCase& testCase : cases) {
        INFO(testCase.label);
        checkIntegerValue(integerPower(testCase.lhs, testCase.rhs), testCase.expected);
    }

    SECTION("huge exponents finish (the work is bounded by the exponent's 64 bits)") {
        // A loop that ran once per unit of the exponent would not finish these calls.
        checkIntegerValue(integerPower(2, kInt64Max), 0);
        checkIntegerValue(integerPower(3, kInt64Max), -6148914691236517205);
        checkIntegerValue(integerPower(-3, kInt64Max), 6148914691236517205);
        checkIntegerValue(integerPower(7, std::int64_t{1} << 62), 1);
    }
}

TEST_CASE("T4-OP-POW-2 Integer ** with a negative exponent is a Float", "[arithmetic]") {
    SECTION("base of magnitude 2 or more") {
        checkFloatValue(integerPower(2, -3), 0.125);
        checkFloatValue(integerPower(4, -2), 0.0625);
        checkFloatValue(integerPower(-2, -3), -0.125);
        checkFloatValue(integerPower(-2, -2), 0.25);
        checkFloatValue(integerPower(2, -1074), kSmallestSubnormal);
        checkFloatValue(integerPower(2, -1100), 0.0);
        checkFloatValue(integerPower(2, kInt64Min), 0.0);
        checkFloatValue(integerPower(-2, kInt64Min), 0.0);
        checkFloatValue(integerPower(-2, -9223372036854775807), 0.0);
        checkFloatValue(integerPower(kInt64Max, -1), 1.0 / kTwoTo63);
        checkFloatValue(integerPower(kInt64Min, -1), -1.0 / kTwoTo63);
    }
    SECTION("base 1 and -1 by the parity of the Integer exponent") {
        checkFloatValue(integerPower(1, -1), 1.0);
        checkFloatValue(integerPower(1, kInt64Min), 1.0);
        checkFloatValue(integerPower(-1, -9223372036854775807), -1.0);
        checkFloatValue(integerPower(-1, -2), 1.0);
        checkFloatValue(integerPower(-1, -1), -1.0);
        checkFloatValue(integerPower(-1, kInt64Min), 1.0);
    }
}

TEST_CASE("T4-OP-POW-3 a zero base with a negative exponent is DivisionByZero",
          "[arithmetic]") {
    SECTION("Integer ** Integer") {
        checkError(integerPower(0, -1), ArithmeticError::DivisionByZero);
        checkError(integerPower(0, kInt64Min), ArithmeticError::DivisionByZero);
    }
    SECTION("either operand a Float") {
        checkError(floatPower(0.0, integerToFloat(-1)), ArithmeticError::DivisionByZero);
        checkError(floatPower(integerToFloat(0), -1.5), ArithmeticError::DivisionByZero);
        checkError(floatPower(0.0, -kDblMax), ArithmeticError::DivisionByZero);
    }
}

TEST_CASE("T4-OP-POW-4 Float ** is the double power", "[arithmetic]") {
    constexpr std::array cases{
        FloatCase{"2.0 ** 3", 2.0, 3.0, 8.0},
        FloatCase{"4.0 ** 0.5", 4.0, 0.5, 2.0},
        FloatCase{"0.0 ** 0.0", 0.0, 0.0, 1.0},
        FloatCase{"0.0 ** 0", 0.0, 0.0, 1.0},
        FloatCase{"0.0 ** 2", 0.0, 2.0, 0.0},
        FloatCase{"-8.0 ** 3.0", -8.0, 3.0, -512.0},
        FloatCase{"2.0 ** -1", 2.0, -1.0, 0.5},
        FloatCase{"2.0 ** -1100", 2.0, -1100.0, 0.0},
    };
    for (const FloatCase& testCase : cases) {
        INFO(testCase.label);
        checkFloatValue(floatPower(testCase.lhs, testCase.rhs), testCase.expected);
    }

    SECTION("an Integer exponent converts first: -1.0 ** INT64_MAX is 1.0 (2^63 is even)") {
        checkFloatValue(floatPower(-1.0, integerToFloat(kInt64Max)), 1.0);
    }
    SECTION("2 ** 0.5 is finite and within one ulp of the square root of 2") {
        const FloatResult result = floatPower(integerToFloat(2), 0.5);
        const double* actual = std::get_if<double>(&result);
        REQUIRE(actual != nullptr);
        const double root = std::sqrt(2.0);
        CHECK(std::isfinite(*actual));
        CHECK(*actual >= std::nextafter(root, 0.0));
        CHECK(*actual <= std::nextafter(root, 2.0));
    }
}

TEST_CASE("T4-OP-POW-5 a non-finite Float ** result is NonFiniteResult", "[arithmetic]") {
    constexpr std::array cases{
        FloatErrorCase{"-8.0 ** 0.5", -8.0, 0.5, ArithmeticError::NonFiniteResult},
        FloatErrorCase{"10.0 ** 309", 10.0, 309.0, ArithmeticError::NonFiniteResult},
        FloatErrorCase{"DBL_MAX ** 2", kDblMax, 2.0, ArithmeticError::NonFiniteResult},
        FloatErrorCase{"-DBL_MAX ** 3.0", -kDblMax, 3.0, ArithmeticError::NonFiniteResult},
        FloatErrorCase{"0.5 ** -1100.0", 0.5, -1100.0, ArithmeticError::NonFiniteResult},
    };
    for (const FloatErrorCase& testCase : cases) {
        INFO(testCase.label);
        checkError(floatPower(testCase.lhs, testCase.rhs), testCase.expected);
    }
    checkError(floatPower(10.0, integerToFloat(309)), ArithmeticError::NonFiniteResult);
}

TEST_CASE("T4-NEG-2 Float unary minus flips only the sign bit", "[arithmetic]") {
    CHECK(bitsOf(floatNegate(kDblMax)) == bitsOf(-kDblMax));
    CHECK(bitsOf(floatNegate(-kDblMax)) == bitsOf(kDblMax));
    CHECK(bitsOf(floatNegate(kSmallestSubnormal)) == bitsOf(-kSmallestSubnormal));
    CHECK(bitsOf(floatNegate(-kSmallestSubnormal)) == bitsOf(kSmallestSubnormal));
    CHECK(bitsOf(floatNegate(1.5)) == bitsOf(-1.5));
    CHECK(bitsOf(floatNegate(-1.5)) == bitsOf(1.5));
}

TEST_CASE("T4-NEG-3 Float unary minus of 0.0 is a zero", "[arithmetic]") {
    // The Float factory clears the sign bit; the end-to-end tests check -(0.0) bit-exactly.
    checkDouble(floatNegate(0.0), 0.0);
    checkDouble(floatNegate(floatNegate(0.0)), 0.0);
    checkDouble(floatNegate(1.0), -1.0);
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 18: floorDivide, the `intdiv` core (sections 4.10, 6.2; T4-IDIV-1 values and
// T4-IDIV-3 error codes). Run under UBSan in build-asan, where a signed overflow or a division
// by zero in the core fails the test.
// ---------------------------------------------------------------------------------------------

static_assert(noexcept(floorDivide(0, 1)));
static_assert(std::is_same_v<decltype(floorDivide(0, 1)), IntegerResult>);

TEST_CASE("T4-IDIV-1 floorDivide is exact floor division", "[arithmetic]") {
    constexpr std::array cases{
        IntegerCase{"intdiv(10, 3)", 10, 3, 3},
        IntegerCase{"intdiv(-7, 2)", -7, 2, -4},
        IntegerCase{"intdiv(7, -2)", 7, -2, -4},
        IntegerCase{"intdiv(-7, -2)", -7, -2, 3},
        IntegerCase{"intdiv(6, -3)", 6, -3, -2},
        IntegerCase{"intdiv(0, 5)", 0, 5, 0},
        IntegerCase{"intdiv(INT64_MIN, 1)", kInt64Min, 1, kInt64Min},
        IntegerCase{"intdiv(INT64_MIN, 2)", kInt64Min, 2, -4611686018427387904},
        IntegerCase{"intdiv(INT64_MAX, -1)", kInt64Max, -1, -9223372036854775807},
        IntegerCase{"intdiv(INT64_MIN, INT64_MAX)", kInt64Min, kInt64Max, -2},
        IntegerCase{"intdiv(INT64_MAX, INT64_MIN)", kInt64Max, kInt64Min, -1},
    };
    for (const IntegerCase& testCase : cases) {
        INFO(testCase.label);
        checkIntegerValue(floorDivide(testCase.lhs, testCase.rhs), testCase.expected);
    }
    SECTION("boundary operands") {
        constexpr std::array boundaryCases{
            IntegerCase{"intdiv(INT64_MAX, 1)", kInt64Max, 1, kInt64Max},
            IntegerCase{"intdiv(INT64_MAX, INT64_MAX)", kInt64Max, kInt64Max, 1},
            IntegerCase{"intdiv(INT64_MIN, INT64_MIN)", kInt64Min, kInt64Min, 1},
            IntegerCase{"intdiv(INT64_MIN + 1, -1)", kInt64Min + 1, -1, kInt64Max},
            IntegerCase{"intdiv(INT64_MIN, -2)", kInt64Min, -2, 4611686018427387904},
            IntegerCase{"intdiv(INT64_MAX, 2)", kInt64Max, 2, 4611686018427387903},
            IntegerCase{"intdiv(INT64_MAX, -2)", kInt64Max, -2, -4611686018427387904},
            IntegerCase{"intdiv(-1, INT64_MAX)", -1, kInt64Max, -1},
            IntegerCase{"intdiv(1, INT64_MIN)", 1, kInt64Min, -1},
            IntegerCase{"intdiv(-1, INT64_MIN)", -1, kInt64Min, 0},
            IntegerCase{"intdiv(0, INT64_MIN)", 0, kInt64Min, 0},
            IntegerCase{"intdiv(0, -1)", 0, -1, 0},
            IntegerCase{"intdiv(5, -1)", 5, -1, -5},
            IntegerCase{"intdiv(-5, 1)", -5, 1, -5},
        };
        for (const IntegerCase& testCase : boundaryCases) {
            INFO(testCase.label);
            checkIntegerValue(floorDivide(testCase.lhs, testCase.rhs), testCase.expected);
        }
    }
    SECTION("every small pair matches q * b <= a < (q + 1) * b, or the reverse for b < 0") {
        for (std::int64_t dividend = -40; dividend <= 40; ++dividend) {
            for (std::int64_t divisor = -9; divisor <= 9; ++divisor) {
                if (divisor == 0) {
                    continue;
                }
                INFO("intdiv(" << dividend << ", " << divisor << ")");
                const IntegerResult result = floorDivide(dividend, divisor);
                const std::int64_t* quotient = std::get_if<std::int64_t>(&result);
                REQUIRE(quotient != nullptr);
                const std::int64_t remainder = dividend - (*quotient * divisor);
                if (divisor > 0) {
                    CHECK(remainder >= 0);
                    CHECK(remainder < divisor);
                } else {
                    CHECK(remainder <= 0);
                    CHECK(remainder > divisor);
                }
            }
        }
    }
}

TEST_CASE("T4-IDIV-3 floorDivide by zero is DivisionByZero; INT64_MIN by -1 is IntegerRange",
          "[arithmetic]") {
    SECTION("a zero divisor whatever the dividend") {
        constexpr std::array<std::int64_t, 6> dividends{5, 0, -5, 1, kInt64Min, kInt64Max};
        for (const std::int64_t dividend : dividends) {
            INFO("dividend " << dividend);
            checkError(floorDivide(dividend, 0), ArithmeticError::DivisionByZero);
        }
    }
    SECTION("intdiv(INT64_MIN, -1) does not wrap (DQ-13)") {
        checkError(floorDivide(kInt64Min, -1), ArithmeticError::IntegerRange);
    }
}

} // namespace philios::test
