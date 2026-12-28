#pragma once

/// @file
/// @brief The lexer: bytes to tokens, including UTF-8 validation, line breaks, comments,
///        `;` continuation, and indentation (plan 0001 §3.3, D8, D23, D27, D28, D40), plus the
///        39 reserved words, the `-` and `?` tokens, and contextual negative integer literals
///        (plan 0002 §3.2, D2, D4–D7, D20–D22; plan 0003 §4.2), and `Float` literals (plan 0004
///        §4.4, §4.7.1, §5.1; DQ-2, DQ-4, DQ-5 d), and the arithmetic operator tokens,
///        including the reserved `--` token (plan 0004 sections 4.8.1 and 4.8.2; DQ-21), and
///        the `.` concatenation token.

#include "common/errors.hpp"
#include "frontend/lexer/token.hpp"

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace philios {

/// @brief Converts one source buffer into a token stream.
///
/// Ownership: the Lexer borrows the source. The buffer must outlive the Lexer and every token it
/// produces, and must not be mutated or moved while any of them exists (§3.9). The Lexer reads
/// bytes only through the private bounds-checked accessor peek(); no other member indexes the view
/// or dereferences an iterator into it, and nothing relies on a terminator byte (T-LEX-12).
///
/// Not copyable or movable: it is a short-lived local of the load pipeline.
class Lexer final {
public:
    /// @brief Prepares to lex @p source.
    /// @param source The whole file; borrowed (see class documentation).
    /// @throws Nothing.
    explicit Lexer(std::string_view source) noexcept;

    Lexer(const Lexer&) = delete;
    Lexer& operator=(const Lexer&) = delete;
    Lexer(Lexer&&) = delete;
    Lexer& operator=(Lexer&&) = delete;
    ~Lexer() = default;

    /// @brief Lexes the whole source.
    ///
    /// @pre Called at most once per Lexer.
    /// @return The tokens in source order. Blank and comment-only lines produce no tokens. At end
    ///         of input a pending NEWLINE and one DEDENT per open level are emitted, followed by
    ///         exactly one TokenKind::EndOfInput token.
    ///         In expression-start context (the previous emitted token is `(`, `,`, `return`,
    ///         `=`, `==`, `!=`, or `!`, or, from plan 0004 section 4.8.2 (CH12), `+`, `-`,
    ///         `*`, `/`, `%`, or `**`), a `-` immediately followed by `1`-`9` and the following
    ///         digit run form
    ///         one TokenKind::IntegerLiteral located at the `-`; every other `-` is a
    ///         TokenKind::Minus token (plan 0002 §3.2; plan 0003 §4.2.4).
    ///         The expression-start context also follows `<`, `<=`, `>`, `>=`, `.`, and
    ///         the keywords `if`, `elseif`, `while`, `then`, and `else`, so `a < -1` and
    ///         `if c then -9223372036854775808 else 0` each hold one negative IntegerLiteral.
    ///         Two adjacent `-` are one TokenKind::MinusMinus token at the first `-`, checked
    ///         before the negative-literal rule, whatever the previous token is (plan 0004
    ///         section 4.8.2, DQ-21); MinusMinus is not an expression-start token, so `---1`
    ///         is MinusMinus, Minus, `1`. `)` is not an expression-start token either.
    ///         `+`, `*`, `**`, `/`, and `%` are TokenKind::Plus, Star, StarStar, Slash, and
    ///         Percent by maximal munch; `//` and `/*` are checked before Slash, so they still
    ///         start comments (plan 0004 section 4.8.1, CH10).
    ///         `<=` and `>=` are TokenKind::LessEqual and GreaterEqual by maximal munch, read
    ///         with one byte of lookahead; any other `<` or `>` is TokenKind::Less or Greater,
    ///         including one that is the last byte of the input. `< =` is Less followed by
    ///         Assign.
    ///         A digit run (or, in the same context, `-` and a digit run) followed by `.` is one
    ///         TokenKind::FloatLiteral, `[ '-' ] wholeDigits '.' fractionDigits`, whose
    ///         Token::floatValue is the correctly rounded binary64 value (plan 0004 §4.4); with no
    ///         `.` the Integer rules apply unchanged. The Float rules are checked first: a `.`
    ///         directly after a digit run always belongs to that literal, so `1.5.2` is
    ///         FloatLiteral, Dot, IntegerLiteral and `1.-2` is a Float literal with no fraction
    ///         digits. Every other `.`, including one that is the last byte of the input, is one
    ///         TokenKind::Dot token, so `.5` is Dot, IntegerLiteral. Lexing is one linear pass
    ///         with no recursion (plan 0004 §6.1).
    /// @throws LexicalError at the location given by §4 for the first lexical error (processing
    ///         stops there). A negative literal with a leading `0`, a magnitude above 2^63, or a
    ///         following identifier character is a LexicalError at its `-` (plan 0002 §4).
    ///         A malformed or out-of-range Float literal is a LexicalError at its first byte (its
    ///         `-` if negative); a negative Float literal whose digits are all zero is
    ///         `negative zero literal` at the `-`; a digit run and `.` that are not followed by
    ///         a fraction digit (`1.x`, `1. 5`, `1.-2`) are a LexicalError at the literal's
    ///         first byte (plan 0004 §5.1). These rules apply unchanged
    ///         to a negative literal after an arithmetic operator (`1 - -0` fails at the second
    ///         `-`; plan 0004 section 5.1, last row).
    ///         InternalError if called a second time. std::bad_alloc on exhaustion. On a throw no
    ///         tokens are returned.
    [[nodiscard]] std::vector<Token> tokenize();

private:
    /// @brief The only byte accessor (§3.3 "Reading the input").
    /// @param offset Distance from the current position.
    /// @return The byte at `position_ + offset` if that index (checked arithmetic) is less than
    ///         the source size; otherwise no value.
    /// @throws Nothing.
    [[nodiscard]] std::optional<unsigned char> peek(std::size_t offset) const noexcept;

    std::string_view source_;
    std::size_t position_{0};
    SourceLocation location_{};
    bool consumed_{false};
};

} // namespace philios
