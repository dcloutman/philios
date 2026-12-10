#include "runtime/numeric/rounding.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace philios {
namespace {

constexpr double kInt64MinAsDouble = -9223372036854775808.0;
constexpr double kInt64RangeUpperExclusive = 9223372036854775808.0;
constexpr std::int64_t kMinClampedPrecision = -400;
constexpr std::int64_t kMaxClampedPrecision = 400;

[[nodiscard]] bool isRoundedIntegerInRange(double roundedValue) noexcept {
    return roundedValue >= kInt64MinAsDouble && roundedValue < kInt64RangeUpperExclusive;
}

[[nodiscard]] std::int64_t clampPrecision(std::int64_t precision) noexcept {
    if (precision < kMinClampedPrecision) {
        return kMinClampedPrecision;
    }
    if (precision > kMaxClampedPrecision) {
        return kMaxClampedPrecision;
    }
    return precision;
}

[[nodiscard]] bool hasNonZeroDigit(std::string_view digits, std::size_t startIndex) noexcept {
    for (std::size_t index = startIndex; index < digits.size(); ++index) {
        if (digits[index] != '0') {
            return true;
        }
    }
    return false;
}

/// Capacity of the buffer that receives the shortest fixed form from `std::to_chars`. The longest
/// such form of a finite `double` is about 330 characters (a subnormal written with 324 fraction
/// digits), so this bound is never reached.
constexpr std::size_t kSourceBufferSize = 1024;

/// Capacity of the rebuilt decimal text: a sign, `0.`, up to kMaxClampedPrecision leading
/// fraction zeros or trailing whole zeros, every source digit, one carry digit, and a decimal
/// point, with spare room.
constexpr std::size_t kRoundedTextCapacity =
    kSourceBufferSize + static_cast<std::size_t>(kMaxClampedPrecision) + 8U;

/// Fixed-capacity character storage with checked writes. Every write reports whether it fit, so
/// the rounding path never allocates and never throws.
template <std::size_t Capacity>
class BoundedText {
public:
    [[nodiscard]] bool append(char character) noexcept {
        if (length_ >= storage_.size()) {
            return false;
        }
        storage_[length_] = character;
        ++length_;
        return true;
    }

    [[nodiscard]] bool append(std::string_view text) noexcept {
        if (text.size() > storage_.size() - length_) {
            return false;
        }
        for (const char character : text) {
            storage_[length_] = character;
            ++length_;
        }
        return true;
    }

    [[nodiscard]] bool appendZeros(std::size_t count) noexcept {
        if (count > storage_.size() - length_) {
            return false;
        }
        for (std::size_t written = 0; written < count; ++written) {
            storage_[length_] = '0';
            ++length_;
        }
        return true;
    }

    /// Inserts @p character before the first stored character.
    [[nodiscard]] bool prepend(char character) noexcept {
        if (length_ >= storage_.size()) {
            return false;
        }
        for (std::size_t index = length_; index > 0; --index) {
            storage_[index] = storage_[index - 1U];
        }
        storage_[0] = character;
        ++length_;
        return true;
    }

    /// Keeps only the first @p count characters; a larger @p count changes nothing.
    void truncate(std::size_t count) noexcept {
        if (count < length_) {
            length_ = count;
        }
    }

    /// Adds one to the stored decimal digit string, carrying into a new leading `1` when every
    /// digit is `9`. Returns false only if that new digit does not fit.
    [[nodiscard]] bool addOneToDigits() noexcept {
        for (std::size_t index = length_; index > 0; --index) {
            char& current = storage_[index - 1U];
            if (current == '9') {
                current = '0';
                continue;
            }
            ++current;
            return true;
        }
        return prepend('1');
    }

    [[nodiscard]] std::size_t size() const noexcept { return length_; }

    [[nodiscard]] bool empty() const noexcept { return length_ == 0; }

    [[nodiscard]] std::string_view view() const noexcept {
        return std::string_view(storage_.data(), length_);
    }

private:
    std::array<char, Capacity> storage_{};
    std::size_t length_ = 0;
};

[[nodiscard]] bool shouldRoundUp(std::string_view magnitudeDigits, std::size_t firstDroppedIndex,
                                 TieRule tieRule) noexcept {
    const char firstDropped = magnitudeDigits[firstDroppedIndex];
    if (firstDropped > '5') {
        return true;
    }
    if (firstDropped < '5') {
        return false;
    }

    const bool sticky = hasNonZeroDigit(magnitudeDigits, firstDroppedIndex + 1U);
    if (sticky) {
        return true;
    }
    if (tieRule == TieRule::HalfAwayFromZero) {
        return true;
    }
    if (firstDroppedIndex == 0) {
        return false;
    }

    const int lastKeptDigit = magnitudeDigits[firstDroppedIndex - 1U] - '0';
    return (lastKeptDigit % 2) != 0;
}

[[nodiscard]] std::optional<double> parseRoundedFixed(std::string_view text) noexcept {
    double parsed = 0.0;
    const auto [endPointer, error] =
        std::from_chars(text.data(), text.data() + text.size(), parsed, std::chars_format::fixed);
    if (endPointer != text.data() + text.size()) {
        return std::nullopt;
    }
    if (error != std::errc{} && error != std::errc::result_out_of_range) {
        return std::nullopt;
    }

    const std::size_t signLength =
        (!text.empty() && (text.front() == '-' || text.front() == '+')) ? 1U : 0U;
    const std::size_t decimalPointIndex = text.find('.');
    const std::size_t wholeDigitsCount =
        (decimalPointIndex == std::string_view::npos) ? (text.size() - signLength)
                                                      : (decimalPointIndex - signLength);

    if (error == std::errc::result_out_of_range && wholeDigitsCount >= 309U) {
        return std::nullopt;
    }
    if (!std::isfinite(parsed)) {
        return std::nullopt;
    }
    return parsed;
}

} // namespace

std::optional<std::int64_t> roundHalfAwayFromZero(double value) noexcept {
    if (!std::isfinite(value)) {
        return std::nullopt;
    }

    const double rounded = std::round(value);
    if (!isRoundedIntegerInRange(rounded)) {
        return std::nullopt;
    }

    return static_cast<std::int64_t>(rounded);
}

std::optional<std::int64_t> roundHalfToEven(double value) noexcept {
    if (!std::isfinite(value)) {
        return std::nullopt;
    }

    double rounded = std::round(value);
    if (std::fabs(value - std::trunc(value)) == 0.5 && std::fmod(rounded, 2.0) != 0.0) {
        rounded -= std::copysign(1.0, rounded);
    }

    if (!isRoundedIntegerInRange(rounded)) {
        return std::nullopt;
    }

    return static_cast<std::int64_t>(rounded);
}

std::optional<double> roundToPrecision(double value, TieRule tieRule,
                                       std::int64_t precision) noexcept {
    if (!std::isfinite(value)) {
        return std::nullopt;
    }

    const std::int64_t clampedPrecision = clampPrecision(precision);

    std::array<char, kSourceBufferSize> sourceBuffer{};
    const auto [sourceEnd, sourceError] = std::to_chars(sourceBuffer.data(),
                                                         sourceBuffer.data() + sourceBuffer.size(),
                                                         value, std::chars_format::fixed);
    if (sourceError != std::errc{}) {
        return std::nullopt;
    }

    const std::string_view sourceText(sourceBuffer.data(),
                                      static_cast<std::size_t>(sourceEnd - sourceBuffer.data()));

    std::size_t startIndex = 0;
    bool negative = false;
    if (!sourceText.empty() && sourceText.front() == '-') {
        negative = true;
        startIndex = 1;
    }

    std::string_view unsignedText = sourceText;
    unsignedText.remove_prefix(startIndex);
    const std::size_t decimalPointIndex = unsignedText.find('.');
    const std::size_t wholeDigitsCount =
        (decimalPointIndex == std::string_view::npos) ? unsignedText.size() : decimalPointIndex;
    const std::size_t fractionDigitsCount =
        (decimalPointIndex == std::string_view::npos)
            ? 0U
            : unsignedText.size() - decimalPointIndex - 1U;

    if (clampedPrecision >= 0
        && static_cast<std::size_t>(clampedPrecision) >= fractionDigitsCount) {
        return value;
    }

    BoundedText<kSourceBufferSize> magnitudeDigits;
    if (!magnitudeDigits.append(std::string_view(unsignedText.data(), wholeDigitsCount))) {
        return std::nullopt;
    }
    if (fractionDigitsCount > 0) {
        std::string_view fractionText = unsignedText;
        fractionText.remove_prefix(decimalPointIndex + 1U);
        if (!magnitudeDigits.append(fractionText)) {
            return std::nullopt;
        }
    }

    const std::int64_t keepCountSigned =
        static_cast<std::int64_t>(wholeDigitsCount) + clampedPrecision;
    if (keepCountSigned < 0) {
        return negative ? -0.0 : 0.0;
    }

    const std::size_t keepCount = static_cast<std::size_t>(keepCountSigned);
    if (keepCount >= magnitudeDigits.size()) {
        return value;
    }

    const bool roundUp = shouldRoundUp(magnitudeDigits.view(), keepCount, tieRule);
    BoundedText<kSourceBufferSize>& keptDigits = magnitudeDigits;
    keptDigits.truncate(keepCount);
    if (roundUp && !keptDigits.addOneToDigits()) {
        return std::nullopt;
    }

    if (keptDigits.empty()) {
        return negative ? -0.0 : 0.0;
    }

    const std::string_view keptText = keptDigits.view();
    BoundedText<kRoundedTextCapacity> roundedText;
    bool fits = true;
    if (negative) {
        fits = roundedText.append('-');
    }

    if (clampedPrecision >= 0) {
        const std::size_t fractionDigits = static_cast<std::size_t>(clampedPrecision);
        if (fractionDigits == 0U) {
            fits = fits && roundedText.append(keptText);
        } else if (keptText.size() <= fractionDigits) {
            fits = fits && roundedText.append(std::string_view("0."));
            fits = fits && roundedText.appendZeros(fractionDigits - keptText.size());
            fits = fits && roundedText.append(keptText);
        } else {
            const std::size_t decimalIndex = keptText.size() - fractionDigits;
            std::string_view keptFraction = keptText;
            keptFraction.remove_prefix(decimalIndex);
            fits = fits && roundedText.append(std::string_view(keptText.data(), decimalIndex));
            fits = fits && roundedText.append('.');
            fits = fits && roundedText.append(keptFraction);
        }
    } else {
        const std::size_t zerosToAppend = static_cast<std::size_t>(-clampedPrecision);
        fits = fits && roundedText.append(keptText);
        fits = fits && roundedText.appendZeros(zerosToAppend);
    }

    if (!fits) {
        return std::nullopt;
    }
    return parseRoundedFixed(roundedText.view());
}

std::optional<std::int64_t> floorToInteger(double value) noexcept {
    if (!std::isfinite(value)) {
        return std::nullopt;
    }

    const double rounded = std::floor(value);
    if (!isRoundedIntegerInRange(rounded)) {
        return std::nullopt;
    }

    return static_cast<std::int64_t>(rounded);
}

std::optional<std::int64_t> ceilToInteger(double value) noexcept {
    if (!std::isfinite(value)) {
        return std::nullopt;
    }

    const double rounded = std::ceil(value);
    if (!isRoundedIntegerInRange(rounded)) {
        return std::nullopt;
    }

    return static_cast<std::int64_t>(rounded);
}

} // namespace philios
