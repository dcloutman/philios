#pragma once

/// @file
/// @brief Token kinds and the token record produced by the lexer (plan 0001 §3.3, D27; plan 0002
///        §3.2; plan 0003 §4.2; plan 0004 §4.4, §4.7.1; operator tokens: plan 0004 sections
///        4.8.1 and 4.8.2).

#include "common/errors.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace philios {

/// @brief Every token kind. Each of the 39 reserved words (plan 0002 §3.2; plan 0003 §4.2.2;
///        plan 0004 §4.7.1) has its own keyword kind (plan 0001 D27); the lexer never emits a
///        reserved word as TokenKind::Identifier.
enum class TokenKind {
    Identifier,     ///< `[A-Za-z_][A-Za-z0-9_]*` that is not a reserved word and matches
                    ///< `_*[A-Za-z][A-Za-z0-9_]*` (plan 0003 §4.2.1). Any other such word is
                    ///< the lexical error `invalid identifier` at its first byte.
    IntegerLiteral, ///< Decimal literal, positive or negative (plan 0002 §3.2); value in
                    ///< Token::integerValue. A negative literal's text and location include
                    ///< its `-`.
    FloatLiteral,   ///< `[ '-' ] wholeDigits '.' fractionDigits` (plan 0004 §4.4); the correctly
                    ///< rounded value (finite, never `-0.0`) is in Token::floatValue. A
                    ///< negative literal's text and location include its `-`; it is allowed
                    ///< exactly where a negative IntegerLiteral is.
    StringLiteral,  ///< Double-quoted literal; escape-processed bytes in Token::stringValue.
    LeftParen,      ///< `(`
    RightParen,     ///< `)`
    Colon,          ///< `:`
    Comma,          ///< `,`
    Minus,          ///< `-` that does not begin a negative literal (plan 0002 section 3.2) and
                    ///< is not the first byte of a MinusMinus pair (plan 0004 section 4.8.2).
                    ///< Binary subtraction after an operand; unary minus where an operand is
                    ///< expected.
    MinusMinus,     ///< Two adjacent `-` outside strings and comments, one token by maximal
                    ///< munch, in every position (plan 0004 section 4.8.2, DQ-21); located at
                    ///< the first `-`. Reserved for a future decrement operator; no grammar
                    ///< rule accepts it. It is never a negative-literal position.
    Plus,           ///< `+` (plan 0004 section 4.8.1, CH10). There is no unary plus.
    Star,           ///< `*` not immediately followed by `*` (plan 0004 section 4.8.1).
    StarStar,       ///< `**`, one token by maximal munch: `***` is StarStar then Star (plan
                    ///< 0004 section 4.8.1).
    Slash,          ///< `/` that does not begin a `//` or `/*` comment, including a `/` that is
                    ///< the last byte of the source (plan 0004 section 4.8.1).
    Percent,        ///< `%` (plan 0004 section 4.8.1).
    Question,       ///< `?`; used only as the nullable prefix of a type name (plan 0002 §3.3).
    Bang,           ///< `!` not immediately followed by `=`; prefix logical NOT (plan 0003
                    ///< §4.2.3).
    Assign,         ///< `=` not immediately followed by `=`; declaration initializer and
                    ///< assignment statement only (plan 0003 §4.2.3).
    EqualEqual,     ///< `==`, one token by maximal munch (plan 0003 §4.2.3).
    BangEqual,      ///< `!=`, one token by maximal munch (plan 0003 §4.2.3).
    Less,           ///< `<` not immediately followed by `=`; the less-than comparison operator.
                    ///< `< =` is Less followed by Assign.
    LessEqual,      ///< `<=`, one token by maximal munch; the less-than-or-equal comparison
                    ///< operator.
    Greater,        ///< `>` not immediately followed by `=`; the greater-than comparison
                    ///< operator.
    GreaterEqual,   ///< `>=`, one token by maximal munch; the greater-than-or-equal comparison
                    ///< operator.
    Dot,            ///< `.` that is not part of a FloatLiteral; the string concatenation
                    ///< operator. A digit run directly followed by `.` always starts a
                    ///< FloatLiteral instead, so `1.5.2` is FloatLiteral, Dot, IntegerLiteral.
    Newline,        ///< End of a logical line.
    Indent,         ///< Indentation increased by one level (4 spaces).
    Dedent,         ///< Indentation decreased by one level.
    EndOfInput,     ///< Always the last token.

    // Reserved words with a meaning in this plan's grammar (§3.4).
    KeywordFunction, ///< `function`
    KeywordReturn,   ///< `return`
    KeywordNull,     ///< `null`
    KeywordPass,     ///< `pass`
    TypeInteger,     ///< `Integer`
    TypeString,      ///< `String`
    TypeFunction,    ///< `Function`

    // Reserved for later features; always a syntax error where the grammar needs IDENT.
    TypeObject,          ///< `Object`
    TypeImmutableObject, ///< `ImmutableObject`
    TypeNullObject,      ///< `NullObject`
    TypeUnsignedInteger, ///< `UnsignedInteger`
    TypeFloat,           ///< `Float`
    KeywordIf,           ///< `if`
    KeywordElseif,       ///< `elseif`
    KeywordElse,         ///< `else`
    KeywordClass,        ///< `class`
    KeywordExtends,      ///< `extends`
    KeywordImplements,   ///< `implements`
    KeywordInterface,    ///< `interface`
    KeywordMixin,        ///< `mixin`
    KeywordWith,         ///< `with`
    KeywordExport,       ///< `export`
    KeywordImport,       ///< `import`

    // Reserved by plan 0002 (§3.2, D2, D20). `echo` and `typeof` begin pseudo-calls (plan 0002
    // §3.3); `not`, `goto`, and `isa` have no meaning.
    KeywordNot,    ///< `not`
    KeywordGoto,   ///< `goto`
    KeywordIsa,    ///< `isa`
    KeywordEcho,   ///< `echo`
    KeywordTypeof, ///< `typeof`

    // Reserved by plan 0003 (§4.2.2, D9, D20). `true` and `false` are reserved literal keywords,
    // not bindings; `Boolean` and `Symbol` are type names (OQ-15: `Symbol` is reserved).
    KeywordLet,    ///< `let`
    KeywordConst,  ///< `const`
    KeywordTrue,   ///< `true`
    KeywordFalse,  ///< `false`
    KeywordSymbol, ///< `symbol`
    TypeBoolean,   ///< `Boolean`
    TypeSymbol,    ///< `Symbol`

    // Reserved by plan 0004 Part 1 (§4.7.1, CH5). Each begins a rounding pseudo-call; a bare
    // word or a word in a name position is a syntax error at the word.
    KeywordRound,            ///< `round`
    KeywordRoundBanker,      ///< `round_banker`
    KeywordRoundFloat,       ///< `round_float`
    KeywordRoundFloatBanker, ///< `round_float_banker`

    // Reserved by plan 0004 Part 3 (§4.9, CH5, DQ-6). Each begins a `Float` to `Integer`
    // pseudo-call; a bare word or a word in a name position is a syntax error at the word. The
    // misspelling `ciel` is not reserved.
    KeywordFloor, ///< `floor`
    KeywordCeil,  ///< `ceil`

    // Reserved by plan 0004 Part 4 (§4.10, CH5). Begins the `Integer` floor-division pseudo-call;
    // a bare word or a word in a name position is a syntax error at the word.
    KeywordIntdiv, ///< `intdiv`

    // Control-flow reserved words. A word in a name position is a syntax error at the word.
    KeywordThen,  ///< `then`; separates a ternary's condition from its first branch.
    KeywordWhile, ///< `while`; begins a `while` loop.
    KeywordBound, ///< `bound`; begins a `bound` block.
};

/// @brief One token.
///
/// Plain aggregate. Ownership: `text` is a non-owning view into the source buffer passed to the
/// Lexer; the buffer must outlive the token and must not be mutated or moved while the token
/// exists (§3.9). `stringValue` is owned. `floatValue` is last so that existing positional
/// initializers keep their meaning.
struct Token {
    TokenKind kind{TokenKind::EndOfInput}; ///< The token kind.
    SourceLocation location{};             ///< Location of the token's first byte.
    std::string_view text{};               ///< The token's source bytes (empty for synthetic
                                           ///< NEWLINE/INDENT/DEDENT/EndOfInput tokens).
    std::int64_t integerValue{0};          ///< Value of an IntegerLiteral; 0 otherwise.
    std::string stringValue{};             ///< Escape-processed bytes of a StringLiteral.
    double floatValue{0.0};                ///< Value of a FloatLiteral (plan 0004 §4.4): finite,
                                           ///< never `-0.0`; 0.0 otherwise.
};

} // namespace philios
