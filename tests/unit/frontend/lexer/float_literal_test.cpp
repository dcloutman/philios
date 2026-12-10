// Unit tests for src/frontend/lexer/float_literal.hpp (plan 0004 §4.4, §6.1; task 1:
// T4-FLT-LEX-7 and T4-FLT-LEX-8 conversion and range, T4-FLT-LEX-U-12 correct rounding).
//
// Values are compared bit-exactly (plan 0004 §9 "Observability note"). The long boundary
// literals are built here from exact powers of two and five, so no 300- to 1,000-digit constant
// is typed by hand; the helpers' results are checked against known leading digits and lengths.

#include "frontend/lexer/float_literal.hpp"

#include "support/require_value.hpp"

#include <catch2/catch_test_macros.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace philios::test {
namespace {

/// The IEEE-754 bit pattern of @p value, so `-0.0` and `+0.0` compare different.
[[nodiscard]] std::uint64_t bitsOf(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

/// An exact product `start * factor^count`, named by field so arguments can't be swapped.
struct Product {
    std::uint64_t start{0};
    unsigned factor{1};
    unsigned count{0};
};

/// Exact decimal digits of @p product.
[[nodiscard]] std::string decimalProduct(Product product) {
    std::uint64_t start = product.start;
    // Little-endian base-10 digits.
    std::vector<unsigned> digits;
    if (start == 0U) {
        digits.push_back(0U);
    }
    while (start != 0U) {
        digits.push_back(static_cast<unsigned>(start % 10U));
        start /= 10U;
    }
    for (unsigned step = 0; step < product.count; ++step) {
        unsigned carry = 0;
        for (unsigned& digit : digits) {
            const unsigned value = (digit * product.factor) + carry;
            digit = value % 10U;
            carry = value / 10U;
        }
        while (carry != 0U) {
            digits.push_back(carry % 10U);
            carry /= 10U;
        }
    }
    std::string text;
    text.reserve(digits.size());
    for (auto digit = digits.rbegin(); digit != digits.rend(); ++digit) {
        text.push_back(static_cast<char>('0' + *digit));
    }
    return text;
}

/// @p digits (no leading zero, not "0") minus one.
[[nodiscard]] std::string decrementDecimal(std::string digits) {
    std::size_t index = digits.size();
    while (index > 0U) {
        --index;
        if (digits[index] != '0') {
            digits[index] = static_cast<char>(digits[index] - 1);
            break;
        }
        digits[index] = '9';
    }
    if (digits.size() > 1U && digits.front() == '0') {
        digits.erase(0, 1);
    }
    return digits;
}

/// The exact decimal of `DBL_MAX` = (2^53 - 1) * 2^971, followed by `.0` (plan 0004 §9).
[[nodiscard]] std::string dblMaxLiteral() {
    return decimalProduct({.start = (std::uint64_t{1} << 53U) - 1U, .factor = 2U, .count = 971U}) +
           ".0";
}

/// The digits of the overflow midpoint 2^1024 - 2^970 = (2^54 - 1) * 2^970.
[[nodiscard]] std::string overflowMidpointDigits() {
    return decimalProduct({.start = (std::uint64_t{1} << 54U) - 1U, .factor = 2U, .count = 970U});
}

/// The exact fixed decimal of 2^-1075 = 5^1075 / 10^1075, half the smallest subnormal.
[[nodiscard]] std::string halfSmallestSubnormalLiteral() {
    const std::string digits = decimalProduct({.start = 1U, .factor = 5U, .count = 1075U});
    return "0." + std::string(1075U - digits.size(), '0') + digits;
}

} // namespace

TEST_CASE("T4-FLT-LEX-7 boundary literal helpers build the exact decimals") {
    const std::string dblMax = dblMaxLiteral();
    CHECK(dblMax.size() == 311U); // 309 digits and ".0"
    CHECK(dblMax.rfind("179769313486231570", 0) == 0U);

    const std::string midpoint = overflowMidpointDigits();
    CHECK(midpoint.size() == 309U);
    CHECK(midpoint.rfind("179769313486231580", 0) == 0U);

    const std::string half = halfSmallestSubnormalLiteral();
    CHECK(half.size() == 1077U); // "0." and 1075 fraction digits
    CHECK(half.rfind("0." + std::string(323U, '0') + "24703282292062327", 0) == 0U);
}

TEST_CASE("T4-FLT-LEX-7 the overflow boundary") {
    constexpr double kMax = std::numeric_limits<double>::max();
    const std::string dblMax = dblMaxLiteral();
    const std::string midpoint = overflowMidpointDigits();
    const std::string tenTo309 = "1" + std::string(309U, '0') + ".0";

    SECTION("DBL_MAX and its negation are accepted") {
        CHECK(bitsOf(requireValue(parseDecimalFloat(dblMax))) == bitsOf(kMax));
        CHECK(bitsOf(requireValue(parseDecimalFloat("-" + dblMax))) == bitsOf(-kMax));
    }
    SECTION("one unit in the last fraction digit below the midpoint is DBL_MAX") {
        const std::string belowMidpoint = decrementDecimal(midpoint) + ".9";
        CHECK(bitsOf(requireValue(parseDecimalFloat(belowMidpoint))) == bitsOf(kMax));
        CHECK(bitsOf(requireValue(parseDecimalFloat("-" + belowMidpoint))) == bitsOf(-kMax));
    }
    SECTION("the midpoint, 10^309, and their negations are out of range") {
        CHECK_FALSE(parseDecimalFloat(midpoint + ".0").has_value());
        CHECK_FALSE(parseDecimalFloat("-" + midpoint + ".0").has_value());
        CHECK_FALSE(parseDecimalFloat(tenTo309).has_value());
        CHECK_FALSE(parseDecimalFloat("-" + tenTo309).has_value());
    }
}

TEST_CASE("T4-FLT-LEX-8 the underflow boundary (DQ-4)") {
    constexpr double kSmallestSubnormal = std::numeric_limits<double>::denorm_min();
    const std::string tinyNonZero = "0." + std::string(400U, '0') + "1";
    const std::string half = halfSmallestSubnormalLiteral();

    SECTION("a non-zero literal that rounds to zero is out of range") {
        CHECK_FALSE(parseDecimalFloat(tinyNonZero).has_value());
        CHECK_FALSE(parseDecimalFloat("-" + tinyNonZero).has_value());
    }
    SECTION("exactly 2^-1075 rounds to even, which is zero, so it is out of range") {
        CHECK_FALSE(parseDecimalFloat(half).has_value());
    }
    SECTION("just above 2^-1075 is the smallest subnormal") {
        CHECK(bitsOf(requireValue(parseDecimalFloat(half + "1"))) ==
              bitsOf(kSmallestSubnormal));
    }
    SECTION("the shortest fixed decimal of the smallest subnormal is accepted") {
        const std::string shortest = "0." + std::string(323U, '0') + "5";
        CHECK(bitsOf(requireValue(parseDecimalFloat(shortest))) ==
              bitsOf(kSmallestSubnormal));
        CHECK(bitsOf(requireValue(parseDecimalFloat("-" + shortest))) ==
              bitsOf(-kSmallestSubnormal));
    }
    SECTION("all-zero literals are +0.0") {
        CHECK(bitsOf(requireValue(parseDecimalFloat("0.0"))) == bitsOf(0.0));
        CHECK(bitsOf(requireValue(parseDecimalFloat("0.000"))) == bitsOf(0.0));
        CHECK(bitsOf(requireValue(parseDecimalFloat("0." + std::string(400U, '0')))) ==
              bitsOf(0.0));
    }
}

TEST_CASE("T4-FLT-LEX-U-12 conversion is correctly rounded, bit-exact") {
    CHECK(bitsOf(requireValue(parseDecimalFloat("0.1"))) == bitsOf(0.1));
    CHECK(bitsOf(requireValue(parseDecimalFloat("0.30000000000000004"))) ==
          bitsOf(0.30000000000000004));
    // 2^53 + 1 is a tie between 2^53 and 2^53 + 2; ties go to even.
    CHECK(bitsOf(requireValue(parseDecimalFloat("9007199254740993.0"))) ==
          bitsOf(9007199254740992.0));
    // 2^53 + 3 is a tie between 2^53 + 2 and 2^53 + 4; ties go to even.
    CHECK(bitsOf(requireValue(parseDecimalFloat("9007199254740995.0"))) ==
          bitsOf(9007199254740996.0));
    CHECK(bitsOf(requireValue(parseDecimalFloat("-0.5"))) == bitsOf(-0.5));
    CHECK(bitsOf(requireValue(parseDecimalFloat("100.25"))) == bitsOf(100.25));
}

} // namespace philios::test
