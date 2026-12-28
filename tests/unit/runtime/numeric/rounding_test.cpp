// Unit tests for src/runtime/numeric/rounding.hpp (plan 0004 sections 4.6, 4.7.2, 4.7.3, 4.7.4,
// 6.2; task 5, the rounding core: T4-RND-I-1, -2, -3 and T4-RND-F-1, -2, -3, -4, -6, -9 core
// values, and T4-RND-U-3).
//
// Integer results are compared exactly. Non-zero double results are compared bit-exactly with
// std::bit_cast (plan 0004 section 9 "Observability note"). The core may return a zero of either
// sign, because the Float factory stores every zero as +0.0 (plan 0004 section 4.6), so zero
// results are compared with == 0.0 here; task 8 checks the final Float bit-exactly. The
// round_float() default precision is a parser rule, so the core cases pass precision 0.
//
// T4-RND-U-3 changes the floating-point rounding mode, which is process-global. It is the only
// code that does so, and an RAII guard restores the mode before the test case ends.
//
// Plan 0004 task 17 (sections 4.7.3, 4.9, 6.2): floorToInteger and ceilToInteger, the T4-FC-1
// and T4-FC-2 core values; their rounding-mode test uses the same RAII guard.

#include "runtime/numeric/rounding.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cfenv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <vector>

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
constexpr double kInfinity = std::numeric_limits<double>::infinity();
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

/// 2^63, the first double above the Integer range.
constexpr double kTwoTo63 = 9223372036854775808.0;
/// The largest double below 2^63 (2^63 - 1024).
constexpr double kBelowTwoTo63 = 9223372036854774784.0;
/// The double next to -2^63 toward zero (-2^63 + 1024).
constexpr double kAboveNegativeTwoTo63 = -9223372036854774784.0;
/// The double next to -2^63 away from zero (-2^63 - 2048).
constexpr double kBelowNegativeTwoTo63 = -9223372036854777856.0;
/// The largest double below 0.5 (0.5 - 2^-54); not a tie.
constexpr double kBelowHalf = 0.49999999999999994;

// The literals the plan names round to the doubles the constants above describe.
static_assert(9223372036854775807.0 == kTwoTo63, "INT64_MAX as a double literal is 2^63");
static_assert(kBelowTwoTo63 < kTwoTo63 && kBelowTwoTo63 + 1024.0 == kTwoTo63);
static_assert(kBelowNegativeTwoTo63 + 2048.0 == -kTwoTo63);
static_assert(kAboveNegativeTwoTo63 - 1024.0 == -kTwoTo63);
static_assert(kBelowHalf < 0.5 && kBelowHalf + 0x1p-54 == 0.5);

// The rounding core is noexcept and returns std::optional (plan 0004 section 4.11).
static_assert(noexcept(roundHalfAwayFromZero(0.0)));
static_assert(noexcept(roundHalfToEven(0.0)));
static_assert(noexcept(roundToPrecision(0.0, TieRule::HalfAwayFromZero, 0)));
static_assert(std::is_same_v<decltype(roundHalfAwayFromZero(0.0)), std::optional<std::int64_t>>);
static_assert(std::is_same_v<decltype(roundHalfToEven(0.0)), std::optional<std::int64_t>>);
static_assert(std::is_same_v<decltype(roundToPrecision(0.0, TieRule::HalfToEven, 0)),
                             std::optional<double>>);

/// One input of a `Float` to `Integer` rounding function and its expected result.
struct IntegerCase {
    double value{0.0};
    /// No value means the result is outside the Integer range.
    std::optional<std::int64_t> expected;
};

/// Which `Float` to `Integer` rounding function a case table is for.
enum class IntegerFunction {
    HalfAwayFromZero,
    HalfToEven,
};

[[nodiscard]] std::optional<std::int64_t> callIntegerFunction(IntegerFunction function,
                                                              double value) noexcept {
    switch (function) {
    case IntegerFunction::HalfAwayFromZero:
        return roundHalfAwayFromZero(value);
    case IntegerFunction::HalfToEven:
        return roundHalfToEven(value);
    }
    return std::nullopt;
}

/// One input of roundToPrecision and its expected result.
struct PrecisionCase {
    double value{0.0};
    std::int64_t precision{0};
    TieRule tieRule{TieRule::HalfAwayFromZero};
    /// No value means the result is not finite. A zero means a zero of either sign.
    std::optional<double> expected;
};

void checkIntegerCase(IntegerFunction function, const IntegerCase& testCase) {
    INFO("function " << static_cast<int>(function) << ", value bits " << bitsOf(testCase.value));
    const std::optional<std::int64_t> result = callIntegerFunction(function, testCase.value);
    CHECK(result == testCase.expected);
}

void checkPrecisionCase(const PrecisionCase& testCase) {
    INFO("value bits " << bitsOf(testCase.value) << ", precision " << testCase.precision
                       << ", tie rule " << static_cast<int>(testCase.tieRule));
    const std::optional<double> result =
        roundToPrecision(testCase.value, testCase.tieRule, testCase.precision);
    if (!testCase.expected.has_value()) {
        CHECK_FALSE(result.has_value());
        return;
    }
    const double expected = *testCase.expected;
    CHECK(result.has_value());
    if (!result.has_value()) {
        return;
    }
    const double actual = *result;
    if (expected == 0.0) {
        CHECK(actual == 0.0);
    } else {
        CHECK(bitsOf(actual) == bitsOf(expected));
    }
}

// T4-RND-I-1 (half away from zero), with extra ties near 2^52 where doubles are spaced 0.5 apart.
constexpr std::array kHalfAwayFromZeroCases{
    IntegerCase{2.5, 3},
    IntegerCase{-2.5, -3},
    IntegerCase{2.4, 2},
    IntegerCase{2.6, 3},
    IntegerCase{-2.6, -3},
    IntegerCase{0.5, 1},
    IntegerCase{-0.5, -1},
    IntegerCase{kBelowHalf, 0},
    IntegerCase{-kBelowHalf, 0},
    IntegerCase{0.0, 0},
    IntegerCase{-0.0, 0},
    IntegerCase{-0.4, 0},
    IntegerCase{1.5, 2},
    IntegerCase{-1.5, -2},
    IntegerCase{4503599627370497.0, 4503599627370497},
    IntegerCase{4503599627370495.5, 4503599627370496},
    IntegerCase{-4503599627370495.5, -4503599627370496},
    IntegerCase{4503599627370494.5, 4503599627370495},
    IntegerCase{kSmallestSubnormal, 0},
};

// T4-RND-I-2 (ties to even), with the same extra ties.
constexpr std::array kHalfToEvenCases{
    IntegerCase{2.5, 2},
    IntegerCase{3.5, 4},
    IntegerCase{-2.5, -2},
    IntegerCase{-3.5, -4},
    IntegerCase{0.5, 0},
    IntegerCase{-0.5, 0},
    IntegerCase{1.5, 2},
    IntegerCase{-1.5, -2},
    IntegerCase{2.6, 3},
    IntegerCase{kBelowHalf, 0},
    IntegerCase{0.0, 0},
    IntegerCase{-0.0, 0},
    IntegerCase{-0.4, 0},
    IntegerCase{4503599627370497.0, 4503599627370497},
    IntegerCase{4503599627370495.5, 4503599627370496},
    IntegerCase{-4503599627370495.5, -4503599627370496},
    IntegerCase{4503599627370494.5, 4503599627370494},
    IntegerCase{kSmallestSubnormal, 0},
};

// T4-RND-I-3 (Integer range); the same for both functions. The doubles next to +-2^63 and the
// exact bounds; 1e300 is the plan's "1 followed by 300 zeros and .0".
constexpr std::array kIntegerRangeCases{
    IntegerCase{kBelowTwoTo63, 9223372036854774784},
    IntegerCase{-kTwoTo63, kInt64Min},
    IntegerCase{-9223372036854775808.0, kInt64Min},
    IntegerCase{kAboveNegativeTwoTo63, -9223372036854774784},
    IntegerCase{9223372036854775807.0, std::nullopt},
    IntegerCase{kTwoTo63, std::nullopt},
    IntegerCase{kBelowNegativeTwoTo63, std::nullopt},
    IntegerCase{1e300, std::nullopt},
    IntegerCase{-1e300, std::nullopt},
    IntegerCase{kDblMax, std::nullopt},
    IntegerCase{-kDblMax, std::nullopt},
};

constexpr TieRule kAway = TieRule::HalfAwayFromZero;
constexpr TieRule kEven = TieRule::HalfToEven;

// T4-RND-F-1.
constexpr std::array kPrecisionF1Cases{
    PrecisionCase{3.6, 0, kAway, 4.0},
    PrecisionCase{3.14159, 2, kAway, 3.14},
    PrecisionCase{1234.5, -2, kAway, 1200.0},
    PrecisionCase{2.5, 0, kAway, 3.0},
    PrecisionCase{-2.5, 0, kAway, -3.0},
};

// T4-RND-F-2 (ties).
constexpr std::array kPrecisionF2Cases{
    PrecisionCase{0.125, 2, kAway, 0.13},
    PrecisionCase{-0.125, 2, kAway, -0.13},
    PrecisionCase{1250.0, -2, kAway, 1300.0},
    PrecisionCase{2.5, 0, kEven, 2.0},
    PrecisionCase{3.5, 0, kEven, 4.0},
    PrecisionCase{0.125, 2, kEven, 0.12},
    PrecisionCase{0.375, 2, kEven, 0.38},
    PrecisionCase{-0.125, 2, kEven, -0.12},
    PrecisionCase{1250.0, -2, kEven, 1200.0},
    PrecisionCase{1350.0, -2, kEven, 1400.0},
};

// T4-RND-F-3 (extreme precision), for both tie rules.
constexpr std::array kPrecisionF3Cases{
    PrecisionCase{1.5, 400, kAway, 1.5},
    PrecisionCase{1.5, 400, kEven, 1.5},
    PrecisionCase{1.5, kInt64Max, kAway, 1.5},
    PrecisionCase{1.5, kInt64Max, kEven, 1.5},
    PrecisionCase{1234.5, -400, kAway, 0.0},
    PrecisionCase{1234.5, -400, kEven, 0.0},
    PrecisionCase{1234.5, kInt64Min, kAway, 0.0},
    PrecisionCase{1234.5, kInt64Min, kEven, 0.0},
    PrecisionCase{-1234.5, -400, kAway, 0.0},
    PrecisionCase{-1234.5, -400, kEven, 0.0},
    PrecisionCase{-1234.5, kInt64Min, kAway, 0.0},
    PrecisionCase{kDblMax, kInt64Max, kAway, kDblMax},
    PrecisionCase{kDblMax, kInt64Min, kAway, 0.0},
    PrecisionCase{kSmallestSubnormal, kInt64Max, kEven, kSmallestSubnormal},
    PrecisionCase{kSmallestSubnormal, kInt64Min, kAway, 0.0},
};

// T4-RND-F-4 (overflow). DBL_MAX's shortest form is 17976931348623157 followed by 292 zeros.
constexpr std::array kPrecisionF4Cases{
    PrecisionCase{kDblMax, -308, kAway, std::nullopt},
    PrecisionCase{kDblMax, -308, kEven, std::nullopt},
    PrecisionCase{-kDblMax, -308, kAway, std::nullopt},
    PrecisionCase{-kDblMax, -308, kEven, std::nullopt},
    PrecisionCase{kDblMax, 0, kAway, kDblMax},
    PrecisionCase{kDblMax, 0, kEven, kDblMax},
    PrecisionCase{-kDblMax, 0, kAway, -kDblMax},
    PrecisionCase{kDblMax, -309, kAway, 0.0},
    PrecisionCase{kDblMax, -309, kEven, 0.0},
    PrecisionCase{-kDblMax, -309, kAway, 0.0},
    // Rounding at the last significant digit changes nothing. At -307 the digits round up to
    // 18 followed by 307 zeros, which is above DBL_MAX; at -303 the dropped digit is 3, so the
    // result (179769 followed by 303 zeros) is finite; at -293 the digits round up past DBL_MAX.
    PrecisionCase{kDblMax, -292, kAway, kDblMax},
    PrecisionCase{kDblMax, -307, kAway, std::nullopt},
    PrecisionCase{kDblMax, -307, kEven, std::nullopt},
    PrecisionCase{kDblMax, -303, kAway, 1.79769e308},
    PrecisionCase{kDblMax, -303, kEven, 1.79769e308},
    PrecisionCase{-kDblMax, -303, kAway, -1.79769e308},
    PrecisionCase{kDblMax, -293, kAway, std::nullopt},
};

// T4-RND-F-6 (no negative zero at the Float level; the core may return either sign).
constexpr std::array kPrecisionF6Cases{
    PrecisionCase{-0.4, 0, kAway, 0.0},
    PrecisionCase{-0.5, 0, kEven, 0.0},
    PrecisionCase{0.0, 2, kAway, 0.0},
    PrecisionCase{0.0, -400, kEven, 0.0},
    PrecisionCase{-0.0, 0, kAway, 0.0},
};

// T4-RND-F-9 (shortest decimal form, DQ-1).
constexpr std::array kPrecisionF9Cases{
    PrecisionCase{2.675, 2, kAway, 2.68},
    PrecisionCase{2.675, 2, kEven, 2.68},
    PrecisionCase{1.005, 2, kAway, 1.01},
    PrecisionCase{1.005, 2, kEven, 1.0},
    PrecisionCase{2.665, 2, kAway, 2.67},
    PrecisionCase{2.665, 2, kEven, 2.66},
    PrecisionCase{0.285, 2, kAway, 0.29},
    PrecisionCase{1.45, 1, kAway, 1.5},
    PrecisionCase{1.45, 1, kEven, 1.4},
};

// Boundaries of plan 0004 section 4.7.4 that the IDs above do not pin: a tie needs no non-zero
// digit after the 5; a carry adds a digit; a precision equal to the number of fraction digits
// keeps the value; 10^(-precision) exactly twice |value| is a tie between zero and
// 10^(-precision); the smallest subnormal (shortest form: 323 zeros and 5 after the point).
constexpr std::array kPrecisionBoundaryCases{
    PrecisionCase{0.1251, 2, kEven, 0.13},
    PrecisionCase{1.4500000000000002, 1, kEven, 1.5},
    PrecisionCase{9.95, 1, kAway, 10.0},
    PrecisionCase{9.95, 1, kEven, 10.0},
    PrecisionCase{999.5, 0, kAway, 1000.0},
    PrecisionCase{999.5, 0, kEven, 1000.0},
    PrecisionCase{0.5, 0, kAway, 1.0},
    PrecisionCase{0.5, 0, kEven, 0.0},
    PrecisionCase{0.1, 1, kAway, 0.1},
    PrecisionCase{0.30000000000000004, 17, kAway, 0.30000000000000004},
    PrecisionCase{0.30000000000000004, 16, kAway, 0.3},
    PrecisionCase{0.30000000000000004, 2, kEven, 0.3},
    PrecisionCase{1234.5, -4, kAway, 0.0},
    PrecisionCase{5000.0, -4, kAway, 10000.0},
    PrecisionCase{-5000.0, -4, kAway, -10000.0},
    PrecisionCase{5000.0, -4, kEven, 0.0},
    PrecisionCase{5000.0, -5, kAway, 0.0},
    PrecisionCase{kSmallestSubnormal, 400, kAway, kSmallestSubnormal},
    PrecisionCase{kSmallestSubnormal, 324, kAway, kSmallestSubnormal},
    PrecisionCase{kSmallestSubnormal, 323, kAway, 1e-323},
    PrecisionCase{-kSmallestSubnormal, 323, kAway, -1e-323},
    PrecisionCase{kSmallestSubnormal, 323, kEven, 0.0},
    PrecisionCase{kSmallestSubnormal, 322, kAway, 0.0},
};

/// The number of cases in every precision table above.
constexpr std::size_t kPrecisionCaseCount =
    kPrecisionF1Cases.size() + kPrecisionF2Cases.size() + kPrecisionF3Cases.size() +
    kPrecisionF4Cases.size() + kPrecisionF6Cases.size() + kPrecisionF9Cases.size() +
    kPrecisionBoundaryCases.size();

/// Every precision case above, in one list (used by T4-RND-U-3).
[[nodiscard]] std::vector<PrecisionCase> allPrecisionCases() {
    std::vector<PrecisionCase> cases;
    // Plan 0005 task 17 (final review F-9): reserving the total first means no append
    // reallocates. Without it, GCC 13 at -O3 reports a false -Wstringop-overflow inside the
    // inlined std::vector::insert reallocation path.
    cases.reserve(kPrecisionCaseCount);
    const auto append = [&cases](const auto& table) {
        cases.insert(cases.end(), table.begin(), table.end());
    };
    append(kPrecisionF1Cases);
    append(kPrecisionF2Cases);
    append(kPrecisionF3Cases);
    append(kPrecisionF4Cases);
    append(kPrecisionF6Cases);
    append(kPrecisionF9Cases);
    append(kPrecisionBoundaryCases);
    return cases;
}

/// Runs every T4-RND-I and T4-RND-F core case against its expected value.
void checkEveryCase() {
    for (const IntegerCase& testCase : kHalfAwayFromZeroCases) {
        checkIntegerCase(IntegerFunction::HalfAwayFromZero, testCase);
    }
    for (const IntegerCase& testCase : kHalfToEvenCases) {
        checkIntegerCase(IntegerFunction::HalfToEven, testCase);
    }
    for (const IntegerCase& testCase : kIntegerRangeCases) {
        checkIntegerCase(IntegerFunction::HalfAwayFromZero, testCase);
        checkIntegerCase(IntegerFunction::HalfToEven, testCase);
    }
    for (const PrecisionCase& testCase : allPrecisionCases()) {
        checkPrecisionCase(testCase);
    }
}

/// Every result the core gives for the case tables, as bit patterns, so that two runs can be
/// compared exactly (including the sign of a zero). An empty result is recorded as a flag.
struct RecordedResult {
    bool hasValue{false};
    std::uint64_t bits{0};
};

[[nodiscard]] std::vector<RecordedResult> recordEveryResult() {
    std::vector<RecordedResult> results;
    const auto recordInteger = [&results](std::optional<std::int64_t> result) {
        results.push_back(RecordedResult{result.has_value(),
                                         static_cast<std::uint64_t>(result.value_or(0))});
    };
    for (const IntegerCase& testCase : kHalfAwayFromZeroCases) {
        recordInteger(roundHalfAwayFromZero(testCase.value));
    }
    for (const IntegerCase& testCase : kHalfToEvenCases) {
        recordInteger(roundHalfToEven(testCase.value));
    }
    for (const IntegerCase& testCase : kIntegerRangeCases) {
        recordInteger(roundHalfAwayFromZero(testCase.value));
        recordInteger(roundHalfToEven(testCase.value));
    }
    for (const PrecisionCase& testCase : allPrecisionCases()) {
        const std::optional<double> result =
            roundToPrecision(testCase.value, testCase.tieRule, testCase.precision);
        results.push_back(RecordedResult{result.has_value(), bitsOf(result.value_or(0.0))});
    }
    return results;
}

/// Restores the floating-point rounding mode that was active when it was constructed.
class RoundingModeGuard final {
public:
    RoundingModeGuard() noexcept : saved_(std::fegetround()) {}
    ~RoundingModeGuard() {
        [[maybe_unused]] const int status = std::fesetround(saved_);
    }
    RoundingModeGuard(const RoundingModeGuard&) = delete;
    RoundingModeGuard& operator=(const RoundingModeGuard&) = delete;
    RoundingModeGuard(RoundingModeGuard&&) = delete;
    RoundingModeGuard& operator=(RoundingModeGuard&&) = delete;

private:
    int saved_;
};

} // namespace

TEST_CASE("T4-RND-I-1 roundHalfAwayFromZero rounds ties away from zero", "[rounding]") {
    for (const IntegerCase& testCase : kHalfAwayFromZeroCases) {
        checkIntegerCase(IntegerFunction::HalfAwayFromZero, testCase);
    }
}

TEST_CASE("T4-RND-I-2 roundHalfToEven rounds ties to even", "[rounding]") {
    for (const IntegerCase& testCase : kHalfToEvenCases) {
        checkIntegerCase(IntegerFunction::HalfToEven, testCase);
    }
}

TEST_CASE("T4-RND-I-3 Float to Integer rounding checks the Integer range exactly",
          "[rounding]") {
    SECTION("roundHalfAwayFromZero") {
        for (const IntegerCase& testCase : kIntegerRangeCases) {
            checkIntegerCase(IntegerFunction::HalfAwayFromZero, testCase);
        }
    }
    SECTION("roundHalfToEven") {
        for (const IntegerCase& testCase : kIntegerRangeCases) {
            checkIntegerCase(IntegerFunction::HalfToEven, testCase);
        }
    }
}

TEST_CASE("Float to Integer rounding gives no value for a non-finite input", "[rounding]") {
    for (const double value : {kNaN, kInfinity, -kInfinity}) {
        INFO("value bits " << bitsOf(value));
        CHECK_FALSE(roundHalfAwayFromZero(value).has_value());
        CHECK_FALSE(roundHalfToEven(value).has_value());
    }
}

TEST_CASE("T4-RND-F-1 roundToPrecision rounds to a power of ten", "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionF1Cases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("T4-RND-F-2 roundToPrecision breaks ties by the tie rule", "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionF2Cases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("T4-RND-F-3 roundToPrecision accepts every Integer precision", "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionF3Cases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("T4-RND-F-4 roundToPrecision gives no value when the result is not finite",
          "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionF4Cases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("T4-RND-F-6 roundToPrecision gives a zero for zero results", "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionF6Cases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("T4-RND-F-9 roundToPrecision rounds the shortest decimal form", "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionF9Cases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("roundToPrecision boundaries: ties, carries, kept digits, subnormals",
          "[rounding]") {
    for (const PrecisionCase& testCase : kPrecisionBoundaryCases) {
        checkPrecisionCase(testCase);
    }
}

TEST_CASE("roundToPrecision gives no value for a non-finite input", "[rounding]") {
    for (const double value : {kNaN, kInfinity, -kInfinity}) {
        for (const std::int64_t precision : {kInt64Min, std::int64_t{-2}, std::int64_t{0},
                                             std::int64_t{2}, kInt64Max}) {
            INFO("value bits " << bitsOf(value) << ", precision " << precision);
            CHECK_FALSE(roundToPrecision(value, kAway, precision).has_value());
            CHECK_FALSE(roundToPrecision(value, kEven, precision).has_value());
        }
    }
}

TEST_CASE("roundToPrecision at precision 0 makes the same tie decision as the Integer functions",
          "[rounding]") {
    // Plan 0004 section 4.7.4: with precision 0, round_float(v) and round(v) agree for every v.
    const std::array values{2.5,  -2.5, 0.5, -0.5, 1.5, 3.5, kBelowHalf, -kBelowHalf, 2.4, 2.6,
                            4503599627370495.5, 4503599627370494.5, -4503599627370494.5};
    for (const double value : values) {
        INFO("value bits " << bitsOf(value));
        const std::optional<std::int64_t> away = roundHalfAwayFromZero(value);
        const std::optional<double> awayFloat = roundToPrecision(value, kAway, 0);
        CHECK(away.has_value());
        CHECK(awayFloat.has_value());
        if (away.has_value() && awayFloat.has_value()) {
            CHECK(*awayFloat == static_cast<double>(*away));
        }
        const std::optional<std::int64_t> even = roundHalfToEven(value);
        const std::optional<double> evenFloat = roundToPrecision(value, kEven, 0);
        CHECK(even.has_value());
        CHECK(evenFloat.has_value());
        if (even.has_value() && evenFloat.has_value()) {
            CHECK(*evenFloat == static_cast<double>(*even));
        }
    }
}

TEST_CASE("T4-RND-U-3 the rounding core does not depend on the rounding mode", "[rounding]") {
    const RoundingModeGuard guard;
    REQUIRE(std::fesetround(FE_TONEAREST) == 0);
    const std::vector<RecordedResult> baseline = recordEveryResult();

    for (const int mode : {FE_UPWARD, FE_DOWNWARD}) {
        INFO("rounding mode " << mode);
        REQUIRE(std::fesetround(mode) == 0);
        checkEveryCase();
        const std::vector<RecordedResult> results = recordEveryResult();
        REQUIRE(results.size() == baseline.size());
        for (std::size_t index = 0; index < results.size(); ++index) {
            INFO("result " << index);
            CHECK(results.at(index).hasValue == baseline.at(index).hasValue);
            CHECK(results.at(index).bits == baseline.at(index).bits);
        }
    }
    REQUIRE(std::fesetround(FE_TONEAREST) == 0);
}

// Plan 0005 task 17 (final review F-9): T4-RND-U-3 depends on allPrecisionCases() listing every
// case of every precision table exactly once, in table order.
TEST_CASE("allPrecisionCases lists every precision table case once, in table order",
          "[rounding]") {
    const std::vector<PrecisionCase> cases = allPrecisionCases();
    REQUIRE(cases.size() == kPrecisionCaseCount);

    std::size_t index = 0;
    const auto checkTable = [&cases, &index](const auto& table) {
        for (const PrecisionCase& expected : table) {
            INFO("case " << index);
            const PrecisionCase& actual = cases.at(index);
            CHECK(bitsOf(actual.value) == bitsOf(expected.value));
            CHECK(actual.precision == expected.precision);
            CHECK(actual.tieRule == expected.tieRule);
            CHECK(actual.expected.has_value() == expected.expected.has_value());
            CHECK(bitsOf(actual.expected.value_or(0.0)) ==
                  bitsOf(expected.expected.value_or(0.0)));
            ++index;
        }
    };
    checkTable(kPrecisionF1Cases);
    checkTable(kPrecisionF2Cases);
    checkTable(kPrecisionF3Cases);
    checkTable(kPrecisionF4Cases);
    checkTable(kPrecisionF6Cases);
    checkTable(kPrecisionF9Cases);
    checkTable(kPrecisionBoundaryCases);
    CHECK(index == cases.size());

    // The first case of kPrecisionF1Cases and the last case of kPrecisionBoundaryCases.
    const PrecisionCase& first = kPrecisionF1Cases.front();
    const PrecisionCase& last = kPrecisionBoundaryCases.back();
    CHECK(bitsOf(cases.front().value) == bitsOf(first.value));
    CHECK(cases.front().precision == first.precision);
    CHECK(cases.front().tieRule == first.tieRule);
    CHECK(cases.front().expected.has_value() == first.expected.has_value());
    CHECK(bitsOf(cases.front().expected.value_or(0.0)) == bitsOf(first.expected.value_or(0.0)));
    CHECK(bitsOf(cases.back().value) == bitsOf(last.value));
    CHECK(cases.back().precision == last.precision);
    CHECK(cases.back().tieRule == last.tieRule);
    CHECK(cases.back().expected.has_value() == last.expected.has_value());
    CHECK(bitsOf(cases.back().expected.value_or(0.0)) == bitsOf(last.expected.value_or(0.0)));
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 17 (sections 4.7.3, 4.9, 6.2; P3-T1): floorToInteger and ceilToInteger, the
// T4-FC-1 and T4-FC-2 core values. The range check is the exact check of section 4.7.3 on the
// floored or ceiled double. The build-asan run of these cases is the UBSan check that no
// out-of-range double to std::int64_t conversion happens (CERT FLP34).
// ---------------------------------------------------------------------------------------------

namespace {

static_assert(noexcept(floorToInteger(0.0)));
static_assert(noexcept(ceilToInteger(0.0)));
static_assert(std::is_same_v<decltype(floorToInteger(0.0)), std::optional<std::int64_t>>);
static_assert(std::is_same_v<decltype(ceilToInteger(0.0)), std::optional<std::int64_t>>);

// T4-FC-1 (`floor`), with extra cases at zero, at 2^52, and at the smallest subnormal.
constexpr std::array kFloorCases{
    IntegerCase{2.7, 2},
    IntegerCase{-2.1, -3},
    IntegerCase{-0.5, -1},
    IntegerCase{0.0, 0},
    IntegerCase{-0.0, 0},
    IntegerCase{2.0, 2},
    IntegerCase{-2.0, -2},
    IntegerCase{10.0 / 3.0, 3},
    IntegerCase{kBelowHalf, 0},
    IntegerCase{-kBelowHalf, -1},
    IntegerCase{2.5, 2},
    IntegerCase{-2.5, -3},
    IntegerCase{4503599627370495.5, 4503599627370495},
    IntegerCase{-4503599627370495.5, -4503599627370496},
    IntegerCase{kSmallestSubnormal, 0},
    IntegerCase{-kSmallestSubnormal, -1},
};

// T4-FC-1 (`ceil`), with the same extra cases.
constexpr std::array kCeilCases{
    IntegerCase{2.1, 3},
    IntegerCase{-2.7, -2},
    IntegerCase{-0.5, 0},
    IntegerCase{2.0, 2},
    IntegerCase{-2.0, -2},
    IntegerCase{0.0, 0},
    IntegerCase{-0.0, 0},
    IntegerCase{kBelowHalf, 1},
    IntegerCase{-kBelowHalf, 0},
    IntegerCase{2.5, 3},
    IntegerCase{-2.5, -2},
    IntegerCase{4503599627370495.5, 4503599627370496},
    IntegerCase{-4503599627370495.5, -4503599627370495},
    IntegerCase{kSmallestSubnormal, 1},
    IntegerCase{-kSmallestSubnormal, 0},
};

// T4-FC-2 (Integer range). Every double at or above 2^52 in magnitude is a whole number, so
// floor and ceil give the same result for each of these.
constexpr std::array kFloorCeilRangeCases{
    IntegerCase{kBelowTwoTo63, 9223372036854774784},
    IntegerCase{-9223372036854775808.0, kInt64Min},
    IntegerCase{kAboveNegativeTwoTo63, -9223372036854774784},
    IntegerCase{9223372036854775807.0, std::nullopt},
    IntegerCase{kTwoTo63, std::nullopt},
    IntegerCase{kBelowNegativeTwoTo63, std::nullopt},
    IntegerCase{1e300, std::nullopt},
    IntegerCase{-1e300, std::nullopt},
    IntegerCase{kDblMax, std::nullopt},
    IntegerCase{-kDblMax, std::nullopt},
};

void checkFloorCase(const IntegerCase& testCase) {
    INFO("floor, value bits " << bitsOf(testCase.value));
    CHECK(floorToInteger(testCase.value) == testCase.expected);
}

void checkCeilCase(const IntegerCase& testCase) {
    INFO("ceil, value bits " << bitsOf(testCase.value));
    CHECK(ceilToInteger(testCase.value) == testCase.expected);
}

} // namespace

TEST_CASE("T4-FC-1 floorToInteger gives the greatest integer not above the value", "[rounding]") {
    for (const IntegerCase& testCase : kFloorCases) {
        checkFloorCase(testCase);
    }
}

TEST_CASE("T4-FC-1 ceilToInteger gives the least integer not below the value", "[rounding]") {
    for (const IntegerCase& testCase : kCeilCases) {
        checkCeilCase(testCase);
    }
}

TEST_CASE("T4-FC-2 floorToInteger and ceilToInteger check the Integer range exactly",
          "[rounding]") {
    SECTION("floorToInteger") {
        for (const IntegerCase& testCase : kFloorCeilRangeCases) {
            checkFloorCase(testCase);
        }
    }
    SECTION("ceilToInteger") {
        for (const IntegerCase& testCase : kFloorCeilRangeCases) {
            checkCeilCase(testCase);
        }
    }
}

TEST_CASE("floorToInteger and ceilToInteger give no value for a non-finite input",
          "[rounding]") {
    for (const double value : {kNaN, kInfinity, -kInfinity}) {
        INFO("value bits " << bitsOf(value));
        CHECK_FALSE(floorToInteger(value).has_value());
        CHECK_FALSE(ceilToInteger(value).has_value());
    }
}

TEST_CASE("floorToInteger and ceilToInteger do not depend on the rounding mode", "[rounding]") {
    const RoundingModeGuard guard;
    for (const int mode : {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        INFO("rounding mode " << mode);
        REQUIRE(std::fesetround(mode) == 0);
        for (const IntegerCase& testCase : kFloorCases) {
            checkFloorCase(testCase);
        }
        for (const IntegerCase& testCase : kCeilCases) {
            checkCeilCase(testCase);
        }
        for (const IntegerCase& testCase : kFloorCeilRangeCases) {
            checkFloorCase(testCase);
            checkCeilCase(testCase);
        }
    }
    REQUIRE(std::fesetround(FE_TONEAREST) == 0);
}

} // namespace philios::test
