// Unit tests for src/runtime/numeric/conversion.hpp (plan 0005 §4.10 semantics 2, 3, and 4;
// §6.3; the conversion values of T5-CAST-1, T5-CAST-2, and T5-CAST-3 at unit level).
//
// Float results are compared bit-exactly with std::bit_cast, so `-0.0` and `+0.0` differ. Every
// Float text is checked for the shape of a Float literal and read back through the lexer's Float
// literal conversion (parseDecimalFloat), which must give the same double. These tests run under
// UBSan in build-asan; a signed overflow while formatting INT64_MIN fails them there.

#include "runtime/numeric/conversion.hpp"

#include "frontend/lexer/float_literal.hpp"
#include "support/require_value.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

namespace philios::test {
namespace {

/// The IEEE-754 bit pattern of @p value, so `-0.0` and `+0.0` compare different.
[[nodiscard]] std::uint64_t bitsOf(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

/// Whether @p character is an ASCII decimal digit, independent of the locale.
[[nodiscard]] constexpr bool isAsciiDigit(char character) noexcept {
    return character >= '0' && character <= '9';
}

constexpr std::int64_t kInt64Min = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kInt64Max = std::numeric_limits<std::int64_t>::max();
constexpr double kDblMax = std::numeric_limits<double>::max();
constexpr double kSmallestSubnormal = std::numeric_limits<double>::denorm_min();

/// 2^53, the largest power of two below which every Integer is a double.
constexpr double kTwoTo53 = 9007199254740992.0;
/// 2^53 + 1, the smallest positive Integer a double cannot hold.
constexpr std::int64_t kTwoTo53PlusOne = 9007199254740993;
/// 2^63, the double nearest to INT64_MAX and the exact magnitude of INT64_MIN.
constexpr double kTwoTo63 = 9223372036854775808.0;

static_assert(kTwoTo53 == 0x1p53);
static_assert(kTwoTo63 == 0x1p63);

static_assert(std::is_same_v<decltype(integerToDecimalText(0)), std::string>);
static_assert(std::is_same_v<decltype(floatToDecimalText(0.0)), std::string>);
static_assert(std::is_same_v<decltype(integerToNearestDouble(0)), double>);
static_assert(noexcept(integerToNearestDouble(0)));

/// Checks that @p text has the shape of a Float literal: an optional `-`, whole digits with no
/// leading zero unless the whole part is `0`, one `.`, and at least one fraction digit, with
/// nothing else. Such a text has a `.` with a digit on each side and no exponent.
void checkFloatLiteralShape(std::string_view text) {
    INFO("text: " << text);
    CHECK(text.find_first_of("eE") == std::string_view::npos);

    std::size_t index = (!text.empty() && text.front() == '-') ? 1U : 0U;
    const std::size_t wholeStart = index;
    while (index < text.size() && isAsciiDigit(text[index])) {
        ++index;
    }
    const std::size_t wholeLength = index - wholeStart;
    REQUIRE(wholeLength >= 1U);
    CHECK((wholeLength == 1U || text[wholeStart] != '0'));

    REQUIRE(index < text.size());
    REQUIRE(text[index] == '.');
    ++index;

    const std::size_t fractionStart = index;
    while (index < text.size() && isAsciiDigit(text[index])) {
        ++index;
    }
    CHECK(index - fractionStart >= 1U);
    CHECK(index == text.size());
}

/// Checks every property the text of @p value must have: the shape of a Float literal, a leading
/// `-` exactly when @p value is negative, and a read-back to the same double.
void checkFloatText(double value, const std::string& text) {
    INFO("text: " << text);
    checkFloatLiteralShape(text);
    REQUIRE_FALSE(text.empty());
    CHECK((text.front() == '-') == (value < 0.0));
    CHECK(bitsOf(requireValue(parseDecimalFloat(text))) == bitsOf(value));
}

/// One Integer and its expected decimal text.
struct IntegerTextCase {
    std::int64_t value{0};
    std::string_view expected;
};

/// One Float and its expected text.
struct FloatTextCase {
    std::string_view label;
    double value{0.0};
    std::string_view expected;
};

/// One Integer and the double it must convert to, compared bit-exactly.
struct IntegerToDoubleCase {
    std::int64_t value{0};
    double expected{0.0};
};

} // namespace

TEST_CASE("T5-CAST-1 an Integer converts to base-10 decimal text") {
    constexpr std::array cases{
        IntegerTextCase{0, "0"},
        IntegerTextCase{1, "1"},
        IntegerTextCase{-1, "-1"},
        IntegerTextCase{42, "42"},
        IntegerTextCase{kInt64Max, "9223372036854775807"},
        IntegerTextCase{kInt64Min, "-9223372036854775808"},
    };
    for (const IntegerTextCase& testCase : cases) {
        INFO("value " << testCase.value);
        CHECK(integerToDecimalText(testCase.value) == testCase.expected);
    }
}

TEST_CASE("T5-CAST-2 a Float converts to the shortest round-trip positional text") {
    constexpr std::array cases{
        FloatTextCase{"0.0", 0.0, "0.0"},
        FloatTextCase{"1.0", 1.0, "1.0"},
        FloatTextCase{"-1.5", -1.5, "-1.5"},
        FloatTextCase{"0.1", 0.1, "0.1"},
        FloatTextCase{"0.1 + 0.2", 0.1 + 0.2, "0.30000000000000004"},
        FloatTextCase{"1.0 / 3.0", 1.0 / 3.0, "0.3333333333333333"},
        FloatTextCase{"2^53", kTwoTo53, "9007199254740992.0"},
        FloatTextCase{"1e21", 1e21, "1000000000000000000000.0"},
    };
    for (const FloatTextCase& testCase : cases) {
        INFO(testCase.label);
        const std::string text = floatToDecimalText(testCase.value);
        CHECK(text == testCase.expected);
        checkFloatText(testCase.value, text);
    }
}

TEST_CASE("T5-CAST-2 extreme Floats convert to positional text with no exponent") {
    SECTION("DBL_MAX") {
        checkFloatText(kDblMax, floatToDecimalText(kDblMax));
    }
    SECTION("-DBL_MAX") {
        checkFloatText(-kDblMax, floatToDecimalText(-kDblMax));
    }
    SECTION("the smallest subnormal") {
        checkFloatText(kSmallestSubnormal, floatToDecimalText(kSmallestSubnormal));
    }
}

TEST_CASE("T5-CAST-2 (Float) (2 ** 53) as text is 9007199254740992.0") {
    CHECK(floatToDecimalText(integerToNearestDouble(std::int64_t{1} << 53)) ==
          "9007199254740992.0");
}

TEST_CASE("T5-CAST-3 an Integer converts to the nearest double, ties to even") {
    constexpr std::array cases{
        IntegerToDoubleCase{0, 0.0},
        IntegerToDoubleCase{-3, -3.0},
        IntegerToDoubleCase{kTwoTo53PlusOne, kTwoTo53},
        IntegerToDoubleCase{kInt64Max, kTwoTo63},
        IntegerToDoubleCase{kInt64Min, -kTwoTo63},
    };
    for (const IntegerToDoubleCase& testCase : cases) {
        INFO("value " << testCase.value);
        CHECK(bitsOf(integerToNearestDouble(testCase.value)) == bitsOf(testCase.expected));
    }
}

TEST_CASE("T5-CAST-3 Integer 0 converts to +0.0 with the sign bit clear") {
    CHECK(bitsOf(integerToNearestDouble(0)) == std::uint64_t{0});
}

} // namespace philios::test
