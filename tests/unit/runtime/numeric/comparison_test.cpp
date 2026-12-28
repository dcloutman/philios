// Unit tests for src/runtime/numeric/comparison.hpp (plan 0005 §4.17, §4.18, §6.2, §6.3; the
// pure helpers of T5-CMP-6 and T5-CAT-4).
//
// T5-CMP-6: every pair has its expected result written as a literal (less, equal, or greater),
// never computed by a second conversion. Each pair checks the helper's three-way result and all
// four operators in both operand orders, derived from that one result. These tests run under
// UBSan in build-asan, which checks float-to-integer conversions (float-cast-overflow); an
// out-of-range conversion in the helper fails them there.
//
// T5-CAT-4: the length check is tested with plain lengths, so no string of that size is ever
// allocated.

#include "runtime/numeric/comparison.hpp"

#include "common/errors.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <ios>
#include <limits>
#include <new>
#include <span>
#include <string>
#include <type_traits>

namespace philios::test {
namespace {

constexpr std::int64_t kInt64Min = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kInt64Max = std::numeric_limits<std::int64_t>::max();
constexpr double kDblMax = std::numeric_limits<double>::max();
constexpr double kSmallestSubnormal = std::numeric_limits<double>::denorm_min();

/// 2^63, one above INT64_MAX and the exact magnitude of INT64_MIN.
constexpr double kTwoTo63 = 9223372036854775808.0;
/// The largest double below 2^63, std::nextafter(2^63, 0.0).
constexpr double kBelowTwoTo63 = 9223372036854774784.0;
/// The smallest double above 2^63, std::nextafter(2^63, +infinity).
constexpr double kAboveTwoTo63 = 9223372036854777856.0;

static_assert(kTwoTo63 == 0x1p63);
static_assert(kBelowTwoTo63 == 0x1p63 - 1024.0);
static_assert(kAboveTwoTo63 == 0x1p63 + 2048.0);

static_assert(
    std::is_same_v<decltype(compareIntegerToFloat(std::int64_t{0}, 0.0)), std::strong_ordering>);
static_assert(std::is_same_v<decltype(concatenatedLength(std::size_t{0}, std::size_t{0})),
                             std::size_t>);

constexpr std::strong_ordering kLess = std::strong_ordering::less;
constexpr std::strong_ordering kEqual = std::strong_ordering::equal;
constexpr std::strong_ordering kGreater = std::strong_ordering::greater;

/// One Integer, one Float, and the literal expected result of the Integer against the Float.
struct MixedCase {
    std::int64_t integer{0};
    double value{0.0};
    std::strong_ordering expected{std::strong_ordering::equal};
};

/// Checks the three-way result for @p testCase and all four operators in both operand orders.
void checkMixedCase(const MixedCase& testCase) {
    INFO("integer " << testCase.integer << ", value " << std::hexfloat << testCase.value);

    const bool expectLess = testCase.expected == kLess;
    const bool expectEqual = testCase.expected == kEqual;
    const bool expectGreater = testCase.expected == kGreater;
    REQUIRE((expectLess || expectEqual || expectGreater));

    const std::strong_ordering result = compareIntegerToFloat(testCase.integer, testCase.value);
    CHECK(result == testCase.expected);
    CHECK(std::is_eq(result) == expectEqual);

    // integer op value
    CHECK(std::is_lt(result) == expectLess);
    CHECK(std::is_lteq(result) == (expectLess || expectEqual));
    CHECK(std::is_gt(result) == expectGreater);
    CHECK(std::is_gteq(result) == (expectGreater || expectEqual));

    // value op integer, from the same result with the operands swapped
    const std::strong_ordering swapped = 0 <=> result;
    CHECK(std::is_lt(swapped) == expectGreater);
    CHECK(std::is_lteq(swapped) == (expectGreater || expectEqual));
    CHECK(std::is_gt(swapped) == expectLess);
    CHECK(std::is_gteq(swapped) == (expectLess || expectEqual));
}

/// Runs checkMixedCase for every pair in @p cases.
void checkMixedCases(std::span<const MixedCase> cases) {
    for (const MixedCase& testCase : cases) {
        checkMixedCase(testCase);
    }
}

} // namespace

TEST_CASE("T5-CMP-6 the Float neighbours of 2^63 are the IEEE-754 neighbours") {
    CHECK(std::nextafter(kTwoTo63, 0.0) == kBelowTwoTo63);
    CHECK(std::nextafter(kTwoTo63, std::numeric_limits<double>::infinity()) == kAboveTwoTo63);
    CHECK(std::nextafter(-kTwoTo63, 0.0) == -kBelowTwoTo63);
    CHECK(std::nextafter(-kTwoTo63, -std::numeric_limits<double>::infinity()) == -kAboveTwoTo63);
}

TEST_CASE("T5-CMP-6 an Integer compares exactly with a Float next to the upper bound 2^63") {
    constexpr std::array cases{
        // f = 2^63
        MixedCase{kInt64Max, kTwoTo63, kLess},
        MixedCase{kInt64Max - 1, kTwoTo63, kLess},
        MixedCase{9223372036854774783, kTwoTo63, kLess},
        MixedCase{9223372036854774784, kTwoTo63, kLess},
        MixedCase{9223372036854774785, kTwoTo63, kLess},
        // f = std::nextafter(2^63, 0.0) = 9223372036854774784.0
        MixedCase{kInt64Max, kBelowTwoTo63, kGreater},
        MixedCase{kInt64Max - 1, kBelowTwoTo63, kGreater},
        MixedCase{9223372036854774783, kBelowTwoTo63, kLess},
        MixedCase{9223372036854774784, kBelowTwoTo63, kEqual},
        MixedCase{9223372036854774785, kBelowTwoTo63, kGreater},
        // f = std::nextafter(2^63, +infinity) = 9223372036854777856.0
        MixedCase{kInt64Max, kAboveTwoTo63, kLess},
        MixedCase{kInt64Max - 1, kAboveTwoTo63, kLess},
        MixedCase{9223372036854774783, kAboveTwoTo63, kLess},
        MixedCase{9223372036854774784, kAboveTwoTo63, kLess},
        MixedCase{9223372036854774785, kAboveTwoTo63, kLess},
    };
    checkMixedCases(cases);
}

TEST_CASE("T5-CMP-6 an Integer compares exactly with a Float next to the lower bound -2^63") {
    constexpr std::array cases{
        // f = -2^63
        MixedCase{kInt64Min, -kTwoTo63, kEqual},
        MixedCase{kInt64Min + 1, -kTwoTo63, kGreater},
        MixedCase{-9223372036854774785, -kTwoTo63, kGreater},
        MixedCase{-9223372036854774784, -kTwoTo63, kGreater},
        MixedCase{-9223372036854774783, -kTwoTo63, kGreater},
        // f = std::nextafter(-2^63, 0.0) = -9223372036854774784.0
        MixedCase{kInt64Min, -kBelowTwoTo63, kLess},
        MixedCase{kInt64Min + 1, -kBelowTwoTo63, kLess},
        MixedCase{-9223372036854774785, -kBelowTwoTo63, kLess},
        MixedCase{-9223372036854774784, -kBelowTwoTo63, kEqual},
        MixedCase{-9223372036854774783, -kBelowTwoTo63, kGreater},
        // f = std::nextafter(-2^63, -infinity) = -9223372036854777856.0
        MixedCase{kInt64Min, -kAboveTwoTo63, kGreater},
        MixedCase{kInt64Min + 1, -kAboveTwoTo63, kGreater},
        MixedCase{-9223372036854774785, -kAboveTwoTo63, kGreater},
        MixedCase{-9223372036854774784, -kAboveTwoTo63, kGreater},
        MixedCase{-9223372036854774783, -kAboveTwoTo63, kGreater},
    };
    checkMixedCases(cases);
}

TEST_CASE("T5-CMP-6 an Integer compares exactly with a fractional Float of either sign") {
    constexpr std::array cases{
        // f = 0.5
        MixedCase{-3, 0.5, kLess},
        MixedCase{-2, 0.5, kLess},
        MixedCase{-1, 0.5, kLess},
        MixedCase{0, 0.5, kLess},
        MixedCase{1, 0.5, kGreater},
        MixedCase{2, 0.5, kGreater},
        MixedCase{3, 0.5, kGreater},
        // f = -0.5
        MixedCase{-3, -0.5, kLess},
        MixedCase{-2, -0.5, kLess},
        MixedCase{-1, -0.5, kLess},
        MixedCase{0, -0.5, kGreater},
        MixedCase{1, -0.5, kGreater},
        MixedCase{2, -0.5, kGreater},
        MixedCase{3, -0.5, kGreater},
        // f = 1.5
        MixedCase{-3, 1.5, kLess},
        MixedCase{-2, 1.5, kLess},
        MixedCase{-1, 1.5, kLess},
        MixedCase{0, 1.5, kLess},
        MixedCase{1, 1.5, kLess},
        MixedCase{2, 1.5, kGreater},
        MixedCase{3, 1.5, kGreater},
        // f = -1.5
        MixedCase{-3, -1.5, kLess},
        MixedCase{-2, -1.5, kLess},
        MixedCase{-1, -1.5, kGreater},
        MixedCase{0, -1.5, kGreater},
        MixedCase{1, -1.5, kGreater},
        MixedCase{2, -1.5, kGreater},
        MixedCase{3, -1.5, kGreater},
        // f = 2.5
        MixedCase{-3, 2.5, kLess},
        MixedCase{-2, 2.5, kLess},
        MixedCase{-1, 2.5, kLess},
        MixedCase{0, 2.5, kLess},
        MixedCase{1, 2.5, kLess},
        MixedCase{2, 2.5, kLess},
        MixedCase{3, 2.5, kGreater},
        // f = -2.5
        MixedCase{-3, -2.5, kLess},
        MixedCase{-2, -2.5, kGreater},
        MixedCase{-1, -2.5, kGreater},
        MixedCase{0, -2.5, kGreater},
        MixedCase{1, -2.5, kGreater},
        MixedCase{2, -2.5, kGreater},
        MixedCase{3, -2.5, kGreater},
    };
    checkMixedCases(cases);
}

TEST_CASE("T5-CMP-6 an Integer compares exactly with the smallest subnormal of either sign") {
    constexpr std::array cases{
        MixedCase{-1, kSmallestSubnormal, kLess},
        MixedCase{0, kSmallestSubnormal, kLess},
        MixedCase{1, kSmallestSubnormal, kGreater},
        MixedCase{-1, -kSmallestSubnormal, kLess},
        MixedCase{0, -kSmallestSubnormal, kGreater},
        MixedCase{1, -kSmallestSubnormal, kGreater},
    };
    checkMixedCases(cases);
}

TEST_CASE("T5-CMP-6 an Integer compares exactly with DBL_MAX and -DBL_MAX") {
    constexpr std::array cases{
        MixedCase{kInt64Min, kDblMax, kLess},
        MixedCase{0, kDblMax, kLess},
        MixedCase{kInt64Max, kDblMax, kLess},
        MixedCase{kInt64Min, -kDblMax, kGreater},
        MixedCase{0, -kDblMax, kGreater},
        MixedCase{kInt64Max, -kDblMax, kGreater},
    };
    checkMixedCases(cases);
}

TEST_CASE("The exact mixed comparison rejects a non-finite Float with InternalError") {
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    CHECK_THROWS_AS(compareIntegerToFloat(0, kInfinity), InternalError);
    CHECK_THROWS_AS(compareIntegerToFloat(0, -kInfinity), InternalError);
    CHECK_THROWS_AS(compareIntegerToFloat(0, kNaN), InternalError);
    CHECK_THROWS_AS(compareIntegerToFloat(kInt64Max, kInfinity), InternalError);
    CHECK_THROWS_AS(compareIntegerToFloat(kInt64Min, -kInfinity), InternalError);
}

TEST_CASE("T5-CAT-4 a combined length above max_size() is std::bad_alloc, not std::length_error") {
    const std::size_t maxSize = std::string{}.max_size();
    CHECK_THROWS_AS(concatenatedLength(maxSize, 1U), std::bad_alloc);
    CHECK_THROWS_AS(concatenatedLength(1U, maxSize), std::bad_alloc);
    CHECK_THROWS_AS(concatenatedLength(maxSize, maxSize), std::bad_alloc);
    CHECK_THROWS_AS(concatenatedLength((maxSize / 2U) + 1U, (maxSize / 2U) + 1U), std::bad_alloc);
}

TEST_CASE("T5-CAT-4 a combined length up to max_size() is the sum of the lengths") {
    const std::size_t maxSize = std::string{}.max_size();
    CHECK(concatenatedLength(0U, 0U) == 0U);
    CHECK(concatenatedLength(1U, 2U) == 3U);
    CHECK(concatenatedLength(maxSize, 0U) == maxSize);
    CHECK(concatenatedLength(0U, maxSize) == maxSize);
    CHECK(concatenatedLength(maxSize - 1U, 1U) == maxSize);
    CHECK(concatenatedLength(1U, maxSize - 1U) == maxSize);
}

} // namespace philios::test
