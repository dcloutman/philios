// Unit tests for src/frontend/lexer/lexer.hpp (plan 0001 §3.3, D8, D23, D27, D28, D40; task 5;
// plan 0002 §3.2, D2, D4-D7, D20-D22; task 2).
//
// Per §8, error cases of T-LEX-1 and T-LEX-3..8 are CLI golden tests; this file checks their
// accepted cases on the token stream. T-LEX-2, T-LEX-9, and T-LEX-12 run whole here (T-LEX-9's
// line-break and end-of-file location cases are also CLI tests), plus T-LEX-11 part (a). Plan 0002
// T2-LEX-5 and T2-LEX-6 run here; T2-LEX-1 to T2-LEX-3 and T2-LEX-7 are CLI golden tests.
// Plan 0003 task 1 (§4.2, §5.1): the lexer-level parts of T3-LEX-1 to T3-LEX-6 run here; their
// name-position, syntax, and declaration parts are parser, validator, and CLI tests.
// Plan 0004 task 1 (§4.4, §4.7.1, §5.1, §6.1): the lexer-level parts of T4-FLT-LEX-1, -2
// (`1,000.0`), -3 to -6, and -9 to -11, T4-RND-A-4, and the `-0.0` part of T4-NEG-7 run here;
// conversion and range (T4-FLT-LEX-7, -8, -U-12) are float_literal_test.cpp.
// Plan 0004 task 10 (sections 4.8.1, 4.8.2, 5.1, 6.1; CH10, CH12, DQ-21): T4-OP-LEX-1 to -3, the
// lexing parts of T4-GRP-2, T4-NEG-7, and T4-NEG-10, and the two AC-2 updates (T2-LEX-5
// `return --1` and T-LEX-12 final `/`).
// Plan 0004 task 17 (sections 4.9, 5.2; CH5, DQ-6): the lexer part of T4-FC-3 (`floor` and
// `ceil` are reserved; `ciel` is an identifier).
// Plan 0004 task 18 (sections 4.10, 5.2; CH5): the lexer part of T4-IDIV-4 (`intdiv` is
// reserved with its own token kind).
// Plan 0005 task 1 (sections 4.2, 5.1, 5.2; CH2): the lexer part of T5-LEX-1 (`then`, `while`,
// and `bound` are reserved with their own token kinds) and the AC-2 update of T-LEX-10.
// Plan 0005 task 13 (sections 4.2, 6.1; OQ-13, OQ-17): the comparison parts of T5-LEX-2 and
// T5-LEX-3 (the `<`, `<=`, `>`, and `>=` tokens, `< =`, the negative-literal positions after
// those tokens and after `if`, `elseif`, `while`, `then`, and `else`, and `<` and `>` as the last
// input byte on exact-size storage).
// Plan 0005 task 14 (sections 4.2, 4.18, 5.1): the `.` parts of T5-LEX-2 and T5-LEX-3 (the Dot
// token, the Float rules checked first, the negative-literal position after `.`, and `.` as the
// last input byte on exact-size storage) and the AC-2 update of T4-FLT-LEX-6.

#include "frontend/lexer/lexer.hpp"
#include "common/errors.hpp"
#include "frontend/lexer/token.hpp"
#include "support/source_pipeline.hpp"

#include "support/require_value.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace philios::test {
namespace {

using Kinds = std::vector<TokenKind>;

[[nodiscard]] Kinds kindsOf(const std::vector<Token>& tokens) {
    Kinds kinds;
    kinds.reserve(tokens.size());
    for (const Token& token : tokens) {
        kinds.push_back(token.kind);
    }
    return kinds;
}

/// The location of the LexicalError raised for @p source, or no value if lexing succeeds.
[[nodiscard]] std::optional<SourceLocation> lexicalErrorAt(std::string_view source) {
    try {
        [[maybe_unused]] const std::vector<Token> tokens = lexSource(source);
    } catch (const LexicalError& error) {
        return error.location();
    }
    return std::nullopt;
}

/// Index of the first token of @p kind, or no value.
[[nodiscard]] std::optional<std::size_t> indexOf(const std::vector<Token>& tokens,
                                                 TokenKind kind) {
    for (std::size_t index = 0; index < tokens.size(); ++index) {
        if (tokens[index].kind == kind) {
            return index;
        }
    }
    return std::nullopt;
}

/// The line-break styles T-LEX-4 converts an LF-only program to.
enum class LineBreakStyle { CrLf, LoneCr };

/// Replaces every LF in @p text with the line break of @p style.
[[nodiscard]] std::string withLineBreaks(std::string_view text, LineBreakStyle style) {
    const std::string_view lineBreak = style == LineBreakStyle::CrLf ? "\r\n" : "\r";
    std::string result;
    for (const char byte : text) {
        if (byte == '\n') {
            result.append(lineBreak);
        } else {
            result.push_back(byte);
        }
    }
    return result;
}

/// Calls Lexer::tokenize and discards the tokens (for throw checks).
void tokenizeAndDiscard(Lexer& lexer) {
    [[maybe_unused]] const std::vector<Token> tokens = lexer.tokenize();
}

/// Copies @p bytes into heap storage of exactly their size (no terminator, no spare capacity)
/// and passes a view over it to @p check, so ASan reports any over-read (T-LEX-12).
template <typename Check>
void withExactStorage(std::string_view bytes, Check check) {
    const auto storage = std::make_unique<char[]>(bytes.size());
    std::copy(bytes.begin(), bytes.end(), storage.get());
    check(std::string_view(storage.get(), bytes.size()));
}

const Kinds kMinimalProgramKinds = {
    TokenKind::KeywordFunction, TokenKind::Identifier, TokenKind::LeftParen,
    TokenKind::RightParen,      TokenKind::Colon,      TokenKind::Newline,
    TokenKind::Indent,          TokenKind::KeywordPass, TokenKind::Newline,
    TokenKind::Dedent,          TokenKind::EndOfInput,
};

/// Lexes the one-line @p source (which must end in its LF and have static storage, since tokens
/// view it) and returns its tokens without the final NEWLINE and EndOfInput (plan 0002 T2-LEX-5).
[[nodiscard]] std::vector<Token> lineTokens(std::string_view source) {
    std::vector<Token> tokens = lexSource(source);
    REQUIRE(tokens.size() >= 2);
    CHECK(tokens[tokens.size() - 1].kind == TokenKind::EndOfInput);
    CHECK(tokens[tokens.size() - 2].kind == TokenKind::Newline);
    tokens.resize(tokens.size() - 2);
    return tokens;
}

} // namespace

TEST_CASE("Token stream of a minimal program") {
    const std::vector<Token> tokens = lexSource("function main():\n    pass\n");
    CHECK(kindsOf(tokens) == kMinimalProgramKinds);
    REQUIRE(tokens.size() == kMinimalProgramKinds.size());
    CHECK(tokens[0].location == SourceLocation{1, 1});
    CHECK(tokens[1].text == "main");
    CHECK(tokens[1].location == SourceLocation{1, 10});
    CHECK(tokens[2].location == SourceLocation{1, 14});
    CHECK(tokens[4].location == SourceLocation{1, 16});
    CHECK(tokens[7].location == SourceLocation{2, 5});
}

TEST_CASE("T-LEX-1 valid multi-byte UTF-8 in a string and a comment is accepted") {
    const std::string text = "h\xC3\xA9"
                             "llo \xE2\x82\xAC\xF0\x9D\x84\x9E";
    const std::string source =
        "function main():\n    // " + text + "\n    f(\"" + text + "\")\n";
    const std::vector<Token> tokens = lexSource(source);
    const std::size_t literal = requireValue(indexOf(tokens, TokenKind::StringLiteral));
    CHECK(tokens[literal].stringValue == text);
}

TEST_CASE("T-LEX-2 columns count bytes, not characters") {
    // Line 2: `"` at 12, two bytes of U+00E9 at 13-14, `"` at 15, `@` at 17. Plan 0002 T-UPD-1:
    // `@` replaces `-`, which is now a token.
    CHECK(lexicalErrorAt("function main():\n    return \"\xC3\xA9\" @\n") == SourceLocation{2, 17});
}

TEST_CASE("T-LEX-3 accepted characters") {
    SECTION("tab between tokens") {
        CHECK(kindsOf(lexSource("function\tmain():\n    pass\n")) == kMinimalProgramKinds);
    }
    SECTION("tab in a string and in a comment") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    f(\"a\tb\") // c\td\n");
        const std::size_t literal = requireValue(indexOf(tokens, TokenKind::StringLiteral));
        CHECK(tokens[literal].stringValue == "a\tb");
    }
    SECTION("U+202F and U+206A (bidi neighbours) in a string and in a comment") {
        const std::string neighbours = "\xE2\x80\xAF\xE2\x81\xAA";
        const std::string source =
            "function main():\n    f(\"" + neighbours + "\") // " + neighbours + "\n";
        CHECK_FALSE(lexicalErrorAt(source).has_value());
    }
}

TEST_CASE("T-LEX-4 LF, CR LF, lone CR, and mixed line breaks give the same tokens") {
    const std::string_view program = "function main():\n    pass\nfunction f(): null:\n    pass\n";
    const Kinds expected = kindsOf(lexSource(program));
    CHECK(kindsOf(lexSource(withLineBreaks(program, LineBreakStyle::CrLf))) == expected);
    CHECK(kindsOf(lexSource(withLineBreaks(program, LineBreakStyle::LoneCr))) == expected);
    CHECK(kindsOf(lexSource("function main():\r\n    pass\rfunction f(): null:\n    pass\r\n")) ==
          expected);
}

TEST_CASE("T-LEX-4 line-break details") {
    SECTION("LF CR is two line breaks") {
        const std::vector<Token> tokens = lexSource("function main():\n\r    pass\n");
        const std::size_t pass = requireValue(indexOf(tokens, TokenKind::KeywordPass));
        CHECK(tokens[pass].location == SourceLocation{3, 5});
    }
    SECTION("a lone CR ends a // comment") {
        const std::vector<Token> tokens = lexSource("function main(): // c\r    pass\n");
        CHECK(kindsOf(tokens) == kMinimalProgramKinds);
        CHECK(tokens[7].location == SourceLocation{2, 5});
    }
    SECTION("a lone CR inside /* */ advances the line number") {
        const std::vector<Token> tokens = lexSource("function main():\n    /* a\r b */\n    pass\n");
        const std::size_t pass = requireValue(indexOf(tokens, TokenKind::KeywordPass));
        CHECK(tokens[pass].location == SourceLocation{4, 5});
    }
    SECTION("a ; followed by a lone CR continues the statement") {
        const std::vector<Token> tokens = lexSource("function main():\n    f(1,;\r      2)\n");
        const std::size_t comma = requireValue(indexOf(tokens, TokenKind::Comma));
        REQUIRE(comma + 1 < tokens.size());
        CHECK(tokens[comma + 1].kind == TokenKind::IntegerLiteral);
        CHECK(tokens[comma + 1].integerValue == 2);
        CHECK(tokens[comma + 1].location == SourceLocation{3, 7});
    }
}

TEST_CASE("T-LEX-5 accepted comments") {
    SECTION("// after code") {
        CHECK(kindsOf(lexSource("function main(): // note\n    pass\n")) == kMinimalProgramKinds);
    }
    SECTION("/* */ on one line mid-statement") {
        const Kinds kinds = kindsOf(lexSource("function main():\n    f(/* c */ 1)\n"));
        const Kinds expected = {
            TokenKind::KeywordFunction, TokenKind::Identifier,     TokenKind::LeftParen,
            TokenKind::RightParen,      TokenKind::Colon,          TokenKind::Newline,
            TokenKind::Indent,          TokenKind::Identifier,     TokenKind::LeftParen,
            TokenKind::IntegerLiteral,  TokenKind::RightParen,     TokenKind::Newline,
            TokenKind::Dedent,          TokenKind::EndOfInput,
        };
        CHECK(kinds == expected);
    }
    SECTION("// and /* inside a string are string content") {
        const std::vector<Token> tokens = lexSource("function main():\n    f(\"// x /* y\")\n");
        const std::size_t literal = requireValue(indexOf(tokens, TokenKind::StringLiteral));
        CHECK(tokens[literal].stringValue == "// x /* y");
    }
    SECTION("whitespace and // note after the closing */ of a multi-line comment") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    /* a\n    b */   // note\n    pass\n");
        const std::size_t pass = requireValue(indexOf(tokens, TokenKind::KeywordPass));
        CHECK(tokens[pass].location == SourceLocation{4, 5});
    }
}

TEST_CASE("T-LEX-6 accepted continuations produce no NEWLINE, INDENT, or DEDENT at the join") {
    const Kinds expectedCall = {
        TokenKind::Identifier, TokenKind::LeftParen,      TokenKind::IntegerLiteral,
        TokenKind::Comma,      TokenKind::IntegerLiteral, TokenKind::RightParen,
        TokenKind::Newline,
    };
    const auto sources = std::to_array<std::string_view>({
        "function main():\n    f(1,;\n            2)\n",
        "function main():\n    f(1,; // note\n 2)\n",
        "function main():\n    f(1,; /* c */\n 2)\n",
    });
    for (const std::string_view source : sources) {
        const std::vector<Token> tokens = lexSource(source);
        const Kinds all = kindsOf(tokens);
        const std::size_t indent = requireValue(indexOf(tokens, TokenKind::Indent));
        REQUIRE(indent + 1 + expectedCall.size() <= all.size());
        const auto first = all.begin() + static_cast<std::ptrdiff_t>(indent + 1);
        const Kinds call(first, first + static_cast<std::ptrdiff_t>(expectedCall.size()));
        CHECK(call == expectedCall);
    }
}

TEST_CASE("T-LEX-7 a last line without a trailing line break closes its blocks") {
    CHECK(kindsOf(lexSource("function main():\n    pass")) == kMinimalProgramKinds);
}

TEST_CASE("T-LEX-8 accepted integer literals") {
    const std::vector<Token> maximum =
        lexSource("function main():\n    return 9223372036854775807\n");
    const std::size_t maxIndex = requireValue(indexOf(maximum, TokenKind::IntegerLiteral));
    CHECK(maximum[maxIndex].integerValue == std::numeric_limits<std::int64_t>::max());

    const std::vector<Token> zero = lexSource("function main():\n    return 0\n");
    const std::size_t zeroIndex = requireValue(indexOf(zero, TokenKind::IntegerLiteral));
    CHECK(zero[zeroIndex].integerValue == 0);
}

TEST_CASE("T-LEX-9 escapes produce the expected bytes") {
    const std::vector<Token> tokens = lexSource("function main():\n    f(\"\\\\ \\\" \\n \\t\")\n");
    const std::size_t literal = requireValue(indexOf(tokens, TokenKind::StringLiteral));
    CHECK(tokens[literal].stringValue == "\\ \" \n \t");
}

TEST_CASE("T-LEX-9 a backslash before a line break is the raw-line-break error at the break") {
    // Line 2: `"` at 12, `a` at 13, `\` at 14, the line break at 15.
    CHECK(lexicalErrorAt("function main():\n    return \"a\\\n") == SourceLocation{2, 15});
    CHECK(lexicalErrorAt("function main():\n    return \"a\\\r\n") == SourceLocation{2, 15});
    CHECK(lexicalErrorAt("function main():\n    return \"a\\\r") == SourceLocation{2, 15});
}

TEST_CASE("T-LEX-9 a backslash before end of file is the unterminated-string error at the quote") {
    CHECK(lexicalErrorAt("function main():\n    return \"a\\") == SourceLocation{2, 12});
}

TEST_CASE("T-LEX-10 every reserved word lexes as its keyword, never as an identifier") {
    const auto reserved = std::to_array<std::pair<std::string_view, TokenKind>>({
        {"function", TokenKind::KeywordFunction},
        {"return", TokenKind::KeywordReturn},
        {"null", TokenKind::KeywordNull},
        {"pass", TokenKind::KeywordPass},
        {"Integer", TokenKind::TypeInteger},
        {"String", TokenKind::TypeString},
        {"Function", TokenKind::TypeFunction},
        {"Object", TokenKind::TypeObject},
        {"ImmutableObject", TokenKind::TypeImmutableObject},
        {"NullObject", TokenKind::TypeNullObject},
        {"UnsignedInteger", TokenKind::TypeUnsignedInteger},
        {"Float", TokenKind::TypeFloat},
        {"if", TokenKind::KeywordIf},
        {"elseif", TokenKind::KeywordElseif},
        {"else", TokenKind::KeywordElse},
        {"class", TokenKind::KeywordClass},
        {"extends", TokenKind::KeywordExtends},
        {"implements", TokenKind::KeywordImplements},
        {"interface", TokenKind::KeywordInterface},
        {"mixin", TokenKind::KeywordMixin},
        {"with", TokenKind::KeywordWith},
        {"export", TokenKind::KeywordExport},
        {"import", TokenKind::KeywordImport},
        {"then", TokenKind::KeywordThen},
        {"while", TokenKind::KeywordWhile},
        {"bound", TokenKind::KeywordBound},
    });
    static_assert(reserved.size() == 26);
    for (const auto& [word, kind] : reserved) {
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == kind);
    }
    for (const std::string_view word : {"Integer2", "integer", "_if"}) {
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == TokenKind::Identifier);
        CHECK(tokens[0].text == word);
    }
}

TEST_CASE("T-LEX-11 (a) comments separate tokens and are never indentation") {
    SECTION("return/*c*/42") {
        const std::vector<Token> tokens = lexSource("function h(): Integer:\n    return/*c*/42\n");
        const std::size_t keyword = requireValue(indexOf(tokens, TokenKind::KeywordReturn));
        REQUIRE(keyword + 1 < tokens.size());
        CHECK(tokens[keyword + 1].kind == TokenKind::IntegerLiteral);
        CHECK(tokens[keyword + 1].integerValue == 42);
        CHECK(tokens[keyword + 1].location == SourceLocation{2, 16});
    }
    SECTION("fo/*c*/o is two identifiers") {
        const std::vector<Token> tokens = lexSource("function main():\n    fo/*c*/o()\n");
        const std::size_t indent = requireValue(indexOf(tokens, TokenKind::Indent));
        REQUIRE(indent + 2 < tokens.size());
        CHECK(tokens[indent + 1].kind == TokenKind::Identifier);
        CHECK(tokens[indent + 1].text == "fo");
        CHECK(tokens[indent + 2].kind == TokenKind::Identifier);
        CHECK(tokens[indent + 2].text == "o");
        CHECK(tokens[indent + 2].location == SourceLocation{2, 12});
    }
    SECTION("12/*c*/abc is a literal then an identifier, not a lexical error") {
        const std::vector<Token> tokens = lexSource("function main():\n    return 12/*c*/abc\n");
        const std::size_t literal = requireValue(indexOf(tokens, TokenKind::IntegerLiteral));
        REQUIRE(literal + 1 < tokens.size());
        CHECK(tokens[literal].integerValue == 12);
        CHECK(tokens[literal + 1].kind == TokenKind::Identifier);
        CHECK(tokens[literal + 1].text == "abc");
        CHECK(tokens[literal + 1].location == SourceLocation{2, 19});
    }
    SECTION("a comment before the spaces leaves indentation 0") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    pass\n/*c*/    return 1\n");
        const std::size_t pass = requireValue(indexOf(tokens, TokenKind::KeywordPass));
        REQUIRE(pass + 3 < tokens.size());
        CHECK(tokens[pass + 1].kind == TokenKind::Newline);
        CHECK(tokens[pass + 2].kind == TokenKind::Dedent);
        CHECK(tokens[pass + 3].kind == TokenKind::KeywordReturn);
        CHECK(tokens[pass + 3].location == SourceLocation{3, 10});
    }
    SECTION("a comment after the spaces keeps indentation 4") {
        const Kinds expected = {
            TokenKind::KeywordFunction, TokenKind::Identifier,     TokenKind::LeftParen,
            TokenKind::RightParen,      TokenKind::Colon,          TokenKind::Newline,
            TokenKind::Indent,          TokenKind::KeywordReturn,  TokenKind::IntegerLiteral,
            TokenKind::Newline,         TokenKind::Dedent,         TokenKind::EndOfInput,
        };
        const std::vector<Token> tokens = lexSource("function main():\n    /*c*/return 1\n");
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[7].location == SourceLocation{2, 10});
    }
}

TEST_CASE("T-LEX-12 end-of-input lookahead on exact-size storage") {
    SECTION("a lone CR as the last byte is a line break") {
        withExactStorage("function main():\r    pass\r", [](std::string_view source) {
            CHECK(kindsOf(lexSource(source)) == kMinimalProgramKinds);
        });
    }
    SECTION("a final / is a Slash token") {
        // Plan 0004 AC-2 (P2-T1): a final / is a Slash, so the program is a syntax error at
        // 3:1, not a lexical error. The lookahead past the / still runs on exact-size storage.
        withExactStorage("function main():\n    pass\n/", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t slash = requireValue(indexOf(tokens, TokenKind::Slash));
            CHECK(tokens[slash].location == SourceLocation{3, 1});
            CHECK(tokens[slash].text == "/");
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("an unterminated /* whose last byte is *") {
        withExactStorage("function main():\n    pass\n/* c *", [](std::string_view source) {
            CHECK(lexicalErrorAt(source) == SourceLocation{3, 1});
        });
    }
    SECTION("an unterminated string ending in a backslash") {
        withExactStorage("function main():\n    f(\"a\\", [](std::string_view source) {
            CHECK(lexicalErrorAt(source) == SourceLocation{2, 7});
        });
    }
    SECTION("an unterminated string ending in $") {
        withExactStorage("function main():\n    f(\"a$", [](std::string_view source) {
            CHECK(lexicalErrorAt(source) == SourceLocation{2, 7});
        });
    }
    SECTION("a final ; is a continuation followed by end of file") {
        withExactStorage("function main():\n    pass;", [](std::string_view source) {
            CHECK(lexicalErrorAt(source) == SourceLocation{2, 9});
        });
    }
    SECTION("a final digit") {
        withExactStorage("function main():\n    return 7", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t literal = requireValue(indexOf(tokens, TokenKind::IntegerLiteral));
            CHECK(tokens[literal].integerValue == 7);
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("a final UTF-8 lead byte without continuation bytes, in a comment") {
        withExactStorage("function main():\n    pass\n// \xE2", [](std::string_view source) {
            CHECK(lexicalErrorAt(source) == SourceLocation{3, 4});
        });
    }
}

TEST_CASE("T2-LEX-5 negative literals in expression-start context") {
    SECTION("return -1 is return and the literal -1 at the -") {
        const std::vector<Token> tokens = lineTokens("return -1\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::KeywordReturn, TokenKind::IntegerLiteral});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[1].integerValue == -1);
        CHECK(tokens[1].text == "-1");
        CHECK(tokens[1].location == SourceLocation{1, 8});
    }
    SECTION("f(-1, -2) gives two negative literals") {
        const std::vector<Token> tokens = lineTokens("f(-1, -2)\n");
        const Kinds expected = {
            TokenKind::Identifier, TokenKind::LeftParen,      TokenKind::IntegerLiteral,
            TokenKind::Comma,      TokenKind::IntegerLiteral, TokenKind::RightParen,
        };
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].integerValue == -1);
        CHECK(tokens[2].text == "-1");
        CHECK(tokens[2].location == SourceLocation{1, 3});
        CHECK(tokens[4].integerValue == -2);
        CHECK(tokens[4].text == "-2");
        CHECK(tokens[4].location == SourceLocation{1, 7});
    }
    SECTION("-9223372036854775808 is INT64_MIN") {
        const std::vector<Token> tokens = lineTokens("return -9223372036854775808\n");
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[1].kind == TokenKind::IntegerLiteral);
        CHECK(tokens[1].integerValue == std::numeric_limits<std::int64_t>::min());
        CHECK(tokens[1].text == "-9223372036854775808");
    }
    SECTION("a comment between return and the literal keeps expression-start context") {
        const std::vector<Token> tokens = lineTokens("return /*c*/ -1\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::KeywordReturn, TokenKind::IntegerLiteral});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[1].integerValue == -1);
        CHECK(tokens[1].location == SourceLocation{1, 14});
    }
    SECTION("a ; continuation after return keeps expression-start context") {
        const std::vector<Token> tokens = lexSource("function main():\n    return;\n        -1\n");
        const std::size_t keyword = requireValue(indexOf(tokens, TokenKind::KeywordReturn));
        REQUIRE(keyword + 2 < tokens.size());
        CHECK(tokens[keyword + 1].kind == TokenKind::IntegerLiteral);
        CHECK(tokens[keyword + 1].integerValue == -1);
        CHECK(tokens[keyword + 1].location == SourceLocation{3, 9});
        CHECK(tokens[keyword + 2].kind == TokenKind::Newline);
    }
    SECTION("-1/*c*/abc is the literal -1 then an identifier, not a lexical error") {
        const std::vector<Token> tokens = lineTokens("return -1/*c*/abc\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::IntegerLiteral,
                                TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].integerValue == -1);
        CHECK(tokens[2].text == "abc");
        CHECK(tokens[2].location == SourceLocation{1, 15});
    }
}

TEST_CASE("T2-LEX-5 every other - is its own Minus token") {
    SECTION("a-1 is an identifier, Minus, and the literal 1") {
        const std::vector<Token> tokens = lineTokens("a-1\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Minus,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].text == "-");
        CHECK(tokens[1].location == SourceLocation{1, 2});
        CHECK(tokens[2].integerValue == 1);
        CHECK(tokens[2].location == SourceLocation{1, 3});
    }
    SECTION("return --1 is MinusMinus, 1") {
        // Plan 0004 AC-2 (P2-T1, DQ-21): two adjacent - are one MinusMinus token.
        const std::vector<Token> tokens = lineTokens("return --1\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::MinusMinus,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 8});
        CHECK(tokens[2].location == SourceLocation{1, 10});
        CHECK(tokens[2].integerValue == 1);
    }
    SECTION("return - 1 is Minus, 1") {
        const std::vector<Token> tokens = lineTokens("return - 1\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::Minus,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 8});
        CHECK(tokens[2].integerValue == 1);
    }
    SECTION("a - in expression-start context not followed by a digit") {
        CHECK(kindsOf(lineTokens("return -abc\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::Minus, TokenKind::Identifier});
        CHECK(kindsOf(lineTokens("return -/*c*/1\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::Minus, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("return -\t1\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::Minus, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("return -(\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::Minus, TokenKind::LeftParen});
        CHECK(kindsOf(lineTokens("return -\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::Minus});
    }
    SECTION("a - outside expression-start context") {
        CHECK(kindsOf(lineTokens("pass -1\n")) ==
              Kinds{TokenKind::KeywordPass, TokenKind::Minus, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("-1\n")) ==
              Kinds{TokenKind::Minus, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("a -1\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Minus, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("null -1\n")) ==
              Kinds{TokenKind::KeywordNull, TokenKind::Minus, TokenKind::IntegerLiteral});
        const Kinds callMinus = {TokenKind::Identifier, TokenKind::LeftParen,
                                 TokenKind::IntegerLiteral, TokenKind::RightParen,
                                 TokenKind::Minus, TokenKind::IntegerLiteral};
        CHECK(kindsOf(lineTokens("f(1)-1\n")) == callMinus);
        // f(1)-0 is a Minus then 0, not the leading-zero lexical error.
        CHECK(kindsOf(lineTokens("f(1)-0\n")) == callMinus);
    }
}

TEST_CASE("T2-LEX-5 ? is a Question token") {
    const std::vector<Token> tokens = lineTokens("?Integer\n");
    CHECK(kindsOf(tokens) == Kinds{TokenKind::Question, TokenKind::TypeInteger});
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].text == "?");
    CHECK(tokens[0].location == SourceLocation{1, 1});
    CHECK(tokens[1].location == SourceLocation{1, 2});
}

TEST_CASE("T2-LEX-5 Object and the words reserved by plan 0002 lex as keywords") {
    const auto reserved = std::to_array<std::pair<std::string_view, TokenKind>>({
        {"Object", TokenKind::TypeObject},
        {"not", TokenKind::KeywordNot},
        {"goto", TokenKind::KeywordGoto},
        {"isa", TokenKind::KeywordIsa},
        {"echo", TokenKind::KeywordEcho},
        {"typeof", TokenKind::KeywordTypeof},
    });
    for (const auto& [word, kind] : reserved) {
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == kind);
        CHECK(tokens[0].kind != TokenKind::Identifier);
        CHECK(tokens[0].text == word);
    }
}

TEST_CASE("T2-LEX-6 end-of-input lookahead for - and ? on exact-size storage") {
    SECTION("a final - after return is a Minus token, not a lexical error") {
        withExactStorage("function main():\n    return -", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t minus = requireValue(indexOf(tokens, TokenKind::Minus));
            CHECK(tokens[minus].location == SourceLocation{2, 12});
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("final bytes return -9 give the literal -9") {
        withExactStorage("function main():\n    return -9", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t literal = requireValue(indexOf(tokens, TokenKind::IntegerLiteral));
            CHECK(tokens[literal].integerValue == -9);
            CHECK(tokens[literal].location == SourceLocation{2, 12});
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("a final ? is a Question token") {
        withExactStorage("function main():\n    return ?", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t question = requireValue(indexOf(tokens, TokenKind::Question));
            CHECK(tokens[question].location == SourceLocation{2, 12});
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("final bytes return -0 are the lexical error at the -") {
        withExactStorage("function main():\n    return -0", [](std::string_view source) {
            CHECK(lexicalErrorAt(source) == SourceLocation{2, 12});
        });
    }
}

TEST_CASE("Lexer::tokenize may be called only once") {
    Lexer lexer("function main():\n    pass\n");
    tokenizeAndDiscard(lexer);
    CHECK_THROWS_AS(tokenizeAndDiscard(lexer), InternalError);
}

namespace {

/// A LexicalError's location and message.
struct LexicalFailure {
    SourceLocation location{};
    std::string message{};
};

/// The LexicalError raised for @p source, or no value if lexing succeeds (plan 0003 §5.1).
[[nodiscard]] std::optional<LexicalFailure> lexicalFailure(std::string_view source) {
    try {
        [[maybe_unused]] const std::vector<Token> tokens = lexSource(source);
    } catch (const LexicalError& error) {
        return LexicalFailure{error.location(), error.what()};
    }
    return std::nullopt;
}

/// Kinds of the tokens from the first token of @p first through the next NEWLINE, inclusive.
[[nodiscard]] Kinds statementKinds(const std::vector<Token>& tokens, TokenKind first) {
    const std::size_t start = requireValue(indexOf(tokens, first));
    Kinds kinds;
    for (std::size_t index = start; index < tokens.size(); ++index) {
        kinds.push_back(tokens[index].kind);
        if (tokens[index].kind == TokenKind::Newline) {
            break;
        }
    }
    return kinds;
}

} // namespace

TEST_CASE("T3-LEX-1 names that match the identifier rule lex as identifiers") {
    for (const std::string_view name :
         {"count", "_count", "__count", "count_2", "a1b2", "A", "_a"}) {
        const std::string source = std::string(name) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE(tokens.size() == 3);
        CHECK(tokens[0].kind == TokenKind::Identifier);
        CHECK(tokens[0].text == name);
        CHECK(tokens[0].location == SourceLocation{1, 1});
    }
    SECTION("in let, const, and symbol name positions") {
        const std::vector<Token> tokens = lineTokens("let _count: Integer = __count\n");
        const Kinds expected = {TokenKind::KeywordLet, TokenKind::Identifier, TokenKind::Colon,
                                TokenKind::TypeInteger, TokenKind::Assign,
                                TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].text == "_count");
        CHECK(tokens[5].text == "__count");
        CHECK(kindsOf(lineTokens("const count_2: Integer = 1\n")) ==
              Kinds{TokenKind::KeywordConst, TokenKind::Identifier, TokenKind::Colon,
                    TokenKind::TypeInteger, TokenKind::Assign, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("symbol a1b2\n")) ==
              Kinds{TokenKind::KeywordSymbol, TokenKind::Identifier});
    }
}

TEST_CASE("T3-LEX-2 a word with no letter before its first digit is invalid identifier") {
    SECTION("alone, at the word's first byte") {
        for (const std::string_view name : {"_", "__", "_1count", "__9a"}) {
            const std::string source = std::string(name) + "\n";
            const LexicalFailure failure = requireValue(lexicalFailure(source));
            CHECK(failure.location == SourceLocation{1, 1});
            CHECK(failure.message == "invalid identifier");
        }
    }
    SECTION("as a function name") {
        const LexicalFailure failure =
            requireValue(lexicalFailure("function _():\n    pass\n"));
        CHECK(failure.location == SourceLocation{1, 10});
        CHECK(failure.message == "invalid identifier");
    }
    SECTION("as a parameter name") {
        const LexicalFailure failure =
            requireValue(lexicalFailure("function f(__: Integer):\n    pass\n"));
        CHECK(failure.location == SourceLocation{1, 12});
        CHECK(failure.message == "invalid identifier");
    }
    SECTION("as a let name") {
        const LexicalFailure failure = requireValue(lexicalFailure("let _1count: Integer = 1\n"));
        CHECK(failure.location == SourceLocation{1, 5});
        CHECK(failure.message == "invalid identifier");
    }
    SECTION("as an expression operand") {
        const LexicalFailure failure = requireValue(lexicalFailure("x = a == __9a\n"));
        CHECK(failure.location == SourceLocation{1, 10});
        CHECK(failure.message == "invalid identifier");
    }
    SECTION("1count keeps the existing literal-then-identifier error") {
        const LexicalFailure failure = requireValue(lexicalFailure("1count\n"));
        CHECK(failure.location == SourceLocation{1, 1});
        CHECK(failure.message == "digit sequence immediately followed by an identifier");
    }
}

TEST_CASE("T3-LEX-3 the plan 0003 reserved words lex as their own kinds") {
    const auto reserved = std::to_array<std::pair<std::string_view, TokenKind>>({
        {"let", TokenKind::KeywordLet},
        {"const", TokenKind::KeywordConst},
        {"true", TokenKind::KeywordTrue},
        {"false", TokenKind::KeywordFalse},
        {"symbol", TokenKind::KeywordSymbol},
        {"Boolean", TokenKind::TypeBoolean},
        {"Symbol", TokenKind::TypeSymbol},
    });
    static_assert(reserved.size() == 7);
    for (const auto& [word, kind] : reserved) {
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == kind);
        CHECK(tokens[0].kind != TokenKind::Identifier);
        CHECK(tokens[0].text == word);
        CHECK(tokens[0].location == SourceLocation{1, 1});
    }
    SECTION("near words are identifiers") {
        for (const std::string_view word : {"Let", "TRUE", "symbols", "boolean", "letx", "_true"}) {
            const std::string source = std::string(word) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE_FALSE(tokens.empty());
            CHECK(tokens[0].kind == TokenKind::Identifier);
            CHECK(tokens[0].text == word);
        }
    }
    SECTION("?Boolean and ?Symbol are Question then the type word") {
        CHECK(kindsOf(lineTokens("?Boolean\n")) ==
              Kinds{TokenKind::Question, TokenKind::TypeBoolean});
        CHECK(kindsOf(lineTokens("?Symbol\n")) ==
              Kinds{TokenKind::Question, TokenKind::TypeSymbol});
    }
}

TEST_CASE("T3-LEX-4 !, =, ==, and != use maximal munch with byte columns") {
    SECTION("a==b") {
        const std::vector<Token> tokens = lineTokens("a==b\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::EqualEqual,
                                TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].text == "==");
        CHECK(tokens[1].location == SourceLocation{1, 2});
        CHECK(tokens[2].location == SourceLocation{1, 4});
    }
    SECTION("a == b") {
        const std::vector<Token> tokens = lineTokens("a == b\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::EqualEqual,
                                TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 3});
        CHECK(tokens[2].location == SourceLocation{1, 6});
    }
    SECTION("a!=b") {
        const std::vector<Token> tokens = lineTokens("a!=b\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::BangEqual,
                                TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].text == "!=");
        CHECK(tokens[1].location == SourceLocation{1, 2});
        CHECK(tokens[2].location == SourceLocation{1, 4});
    }
    SECTION("!a") {
        const std::vector<Token> tokens = lineTokens("!a\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::Bang, TokenKind::Identifier});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[0].text == "!");
        CHECK(tokens[0].location == SourceLocation{1, 1});
        CHECK(tokens[1].location == SourceLocation{1, 2});
    }
    SECTION("a=b") {
        const std::vector<Token> tokens = lineTokens("a=b\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Assign, TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].text == "=");
        CHECK(tokens[1].location == SourceLocation{1, 2});
        CHECK(tokens[2].location == SourceLocation{1, 3});
    }
    SECTION("=== is == then =") {
        const std::vector<Token> tokens = lineTokens("===\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::EqualEqual, TokenKind::Assign});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[0].location == SourceLocation{1, 1});
        CHECK(tokens[1].location == SourceLocation{1, 3});
    }
    SECTION("!== is != then =") {
        const std::vector<Token> tokens = lineTokens("!==\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::BangEqual, TokenKind::Assign});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[0].location == SourceLocation{1, 1});
        CHECK(tokens[1].location == SourceLocation{1, 3});
    }
    SECTION("= = is two =") {
        const std::vector<Token> tokens = lineTokens("= =\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::Assign, TokenKind::Assign});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[0].location == SourceLocation{1, 1});
        CHECK(tokens[1].location == SourceLocation{1, 3});
    }
    SECTION("! = is ! then =") {
        const std::vector<Token> tokens = lineTokens("! =\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::Bang, TokenKind::Assign});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[0].location == SourceLocation{1, 1});
        CHECK(tokens[1].location == SourceLocation{1, 3});
    }
    SECTION("! at end of file on exact-size storage") {
        withExactStorage("function main():\n    return !", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t bang = requireValue(indexOf(tokens, TokenKind::Bang));
            CHECK(tokens[bang].text == "!");
            CHECK(tokens[bang].location == SourceLocation{2, 12});
            REQUIRE(bang + 1 < tokens.size());
            CHECK(tokens[bang + 1].kind == TokenKind::Newline);
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
        withExactStorage("!", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            CHECK(kindsOf(tokens) ==
                  Kinds{TokenKind::Bang, TokenKind::Newline, TokenKind::EndOfInput});
        });
    }
    SECTION("= at end of file on exact-size storage") {
        withExactStorage("a =", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const Kinds expected = {TokenKind::Identifier, TokenKind::Assign, TokenKind::Newline,
                                    TokenKind::EndOfInput};
            CHECK(kindsOf(tokens) == expected);
            REQUIRE(tokens.size() == expected.size());
            CHECK(tokens[1].location == SourceLocation{1, 3});
        });
    }
}

TEST_CASE("T3-LEX-5 negative literals after =, ==, !=, and !") {
    SECTION("let x: Integer = -1") {
        const std::vector<Token> tokens = lineTokens("let x: Integer = -1\n");
        const Kinds expected = {TokenKind::KeywordLet,  TokenKind::Identifier,
                                TokenKind::Colon,       TokenKind::TypeInteger,
                                TokenKind::Assign,      TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[5].integerValue == -1);
        CHECK(tokens[5].text == "-1");
        CHECK(tokens[5].location == SourceLocation{1, 18});
    }
    SECTION("x = -9223372036854775808 is INT64_MIN") {
        const std::vector<Token> tokens = lineTokens("x = -9223372036854775808\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Assign,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].integerValue == std::numeric_limits<std::int64_t>::min());
        CHECK(tokens[2].location == SourceLocation{1, 5});
    }
    SECTION("a == -1 and a != -1") {
        const std::vector<Token> equal = lineTokens("a == -1\n");
        CHECK(kindsOf(equal) == Kinds{TokenKind::Identifier, TokenKind::EqualEqual,
                                      TokenKind::IntegerLiteral});
        REQUIRE(equal.size() == 3);
        CHECK(equal[2].integerValue == -1);
        CHECK(equal[2].location == SourceLocation{1, 6});

        const std::vector<Token> notEqual = lineTokens("a != -1\n");
        CHECK(kindsOf(notEqual) == Kinds{TokenKind::Identifier, TokenKind::BangEqual,
                                         TokenKind::IntegerLiteral});
        REQUIRE(notEqual.size() == 3);
        CHECK(notEqual[2].integerValue == -1);
        CHECK(notEqual[2].location == SourceLocation{1, 6});
    }
    SECTION("!-1") {
        const std::vector<Token> tokens = lineTokens("!-1\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::Bang, TokenKind::IntegerLiteral});
        REQUIRE(tokens.size() == 2);
        CHECK(tokens[1].integerValue == -1);
        CHECK(tokens[1].location == SourceLocation{1, 2});
    }
    SECTION("x = - 1 lexes - as Minus") {
        const std::vector<Token> tokens = lineTokens("x = - 1\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Assign, TokenKind::Minus,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].location == SourceLocation{1, 5});
        CHECK(tokens[3].integerValue == 1);
    }
    SECTION("plan 0002 negative-literal errors apply at the - in the new contexts") {
        CHECK(lexicalErrorAt("x = -0\n") == SourceLocation{1, 5});
        CHECK(lexicalErrorAt("a == -007\n") == SourceLocation{1, 6});
        CHECK(lexicalErrorAt("a != -9223372036854775809\n") == SourceLocation{1, 6});
        CHECK(lexicalErrorAt("!-1abc\n") == SourceLocation{1, 2});
    }
}

TEST_CASE("T3-LEX-6 ; continuation after =, after ==, and between let x: and the type") {
    SECTION("after =") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    let x: Integer =;\n        -1\n");
        const Kinds expected = {TokenKind::KeywordLet,     TokenKind::Identifier,
                                TokenKind::Colon,          TokenKind::TypeInteger,
                                TokenKind::Assign,         TokenKind::IntegerLiteral,
                                TokenKind::Newline};
        CHECK(statementKinds(tokens, TokenKind::KeywordLet) == expected);
        const std::size_t literal = requireValue(indexOf(tokens, TokenKind::IntegerLiteral));
        CHECK(tokens[literal].integerValue == -1);
        CHECK(tokens[literal].location == SourceLocation{3, 9});
    }
    SECTION("after ==") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    return a ==;\n        b\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::Identifier,
                                TokenKind::EqualEqual, TokenKind::Identifier,
                                TokenKind::Newline};
        CHECK(statementKinds(tokens, TokenKind::KeywordReturn) == expected);
        const std::size_t equal = requireValue(indexOf(tokens, TokenKind::EqualEqual));
        REQUIRE(equal + 1 < tokens.size());
        CHECK(tokens[equal + 1].location == SourceLocation{3, 9});
    }
    SECTION("between let x: and the type") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    let x:;\n        Integer = 1\n");
        const Kinds expected = {TokenKind::KeywordLet,     TokenKind::Identifier,
                                TokenKind::Colon,          TokenKind::TypeInteger,
                                TokenKind::Assign,         TokenKind::IntegerLiteral,
                                TokenKind::Newline};
        CHECK(statementKinds(tokens, TokenKind::KeywordLet) == expected);
        const std::size_t type = requireValue(indexOf(tokens, TokenKind::TypeInteger));
        CHECK(tokens[type].location == SourceLocation{3, 9});
    }
}

namespace {

constexpr std::string_view kNeedsFractionDigit =
    "float literal requires a digit after the decimal point";
constexpr std::string_view kFloatLeadingZero = "float literal has a leading zero";
constexpr std::string_view kIntegerLeadingZero = "integer literal has a leading zero";
constexpr std::string_view kFollowedByIdentifier =
    "digit sequence immediately followed by an identifier";
constexpr std::string_view kNegativeZero = "negative zero literal";

/// The IEEE-754 bit pattern of @p value, so values compare bit-exactly (plan 0004 §9).
[[nodiscard]] std::uint64_t floatBits(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

/// Checks that lexing @p source fails with @p message at @p location (plan 0004 §5.1).
void checkLexicalFailure(std::string_view source, SourceLocation location,
                         std::string_view message) {
    INFO(source);
    const LexicalFailure failure = requireValue(lexicalFailure(source));
    CHECK(failure.location == location);
    CHECK(failure.message == message);
}

} // namespace

TEST_CASE("T4-FLT-LEX-1 Float literals lex with correctly rounded values and byte columns") {
    SECTION("each legal literal alone") {
        const auto literals = std::to_array<std::pair<std::string_view, double>>({
            {"0.0", 0.0},
            {"1.0", 1.0},
            {"1.1", 1.1},
            {"3.14159", 3.14159},
            {"0.5", 0.5},
            {"1.000", 1.0},
            {"100.25", 100.25},
        });
        for (const auto& [text, value] : literals) {
            INFO(text);
            const std::string source = std::string(text) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE(tokens.size() == 3);
            CHECK(tokens[0].kind == TokenKind::FloatLiteral);
            CHECK(tokens[0].text == text);
            CHECK(tokens[0].location == SourceLocation{1, 1});
            CHECK(floatBits(tokens[0].floatValue) == floatBits(value));
        }
    }
    SECTION("-4.0 and -0.5 are negative literals after return") {
        const std::vector<Token> minusFour = lineTokens("return -4.0\n");
        CHECK(kindsOf(minusFour) == Kinds{TokenKind::KeywordReturn, TokenKind::FloatLiteral});
        REQUIRE(minusFour.size() == 2);
        CHECK(minusFour[1].text == "-4.0");
        CHECK(minusFour[1].location == SourceLocation{1, 8});
        CHECK(floatBits(minusFour[1].floatValue) == floatBits(-4.0));

        const std::vector<Token> minusHalf = lineTokens("return -0.5\n");
        CHECK(kindsOf(minusHalf) == Kinds{TokenKind::KeywordReturn, TokenKind::FloatLiteral});
        REQUIRE(minusHalf.size() == 2);
        CHECK(minusHalf[1].text == "-0.5");
        CHECK(minusHalf[1].location == SourceLocation{1, 8});
        CHECK(floatBits(minusHalf[1].floatValue) == floatBits(-0.5));
    }
    SECTION("byte columns in an argument list") {
        const std::vector<Token> tokens = lineTokens("f(1.1, 100.25, -0.5)\n");
        const Kinds expected = {TokenKind::Identifier,   TokenKind::LeftParen,
                                TokenKind::FloatLiteral, TokenKind::Comma,
                                TokenKind::FloatLiteral, TokenKind::Comma,
                                TokenKind::FloatLiteral, TokenKind::RightParen};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].location == SourceLocation{1, 3});
        CHECK(tokens[2].text == "1.1");
        CHECK(tokens[4].location == SourceLocation{1, 8});
        CHECK(tokens[4].text == "100.25");
        CHECK(tokens[6].location == SourceLocation{1, 16});
        CHECK(tokens[6].text == "-0.5");
        CHECK(floatBits(tokens[6].floatValue) == floatBits(-0.5));
        CHECK(tokens[7].location == SourceLocation{1, 20});
    }
    SECTION("const PI: Float = 3.14159") {
        const std::vector<Token> tokens = lineTokens("const PI: Float = 3.14159\n");
        const Kinds expected = {TokenKind::KeywordConst, TokenKind::Identifier,
                                TokenKind::Colon,        TokenKind::TypeFloat,
                                TokenKind::Assign,       TokenKind::FloatLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[5].location == SourceLocation{1, 19});
        CHECK(floatBits(tokens[5].floatValue) == floatBits(3.14159));
    }
    SECTION("a digit run without . is still an IntegerLiteral") {
        const std::vector<Token> tokens = lineTokens("1.5 == 1\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::FloatLiteral, TokenKind::EqualEqual,
                                       TokenKind::IntegerLiteral});
        REQUIRE(tokens.size() == 3);
        CHECK(tokens[2].integerValue == 1);
        CHECK(tokens[2].location == SourceLocation{1, 8});
    }
    SECTION("a literal at end of file on exact-size storage") {
        withExactStorage("return 1.5", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const Kinds expected = {TokenKind::KeywordReturn, TokenKind::FloatLiteral,
                                    TokenKind::Newline, TokenKind::EndOfInput};
            CHECK(kindsOf(tokens) == expected);
            REQUIRE(tokens.size() == expected.size());
            CHECK(tokens[1].text == "1.5");
            CHECK(floatBits(tokens[1].floatValue) == floatBits(1.5));
        });
    }
}

TEST_CASE("T4-FLT-LEX-2 1,000.0 fails in the lexer at 000.0") {
    checkLexicalFailure("let c: Float = 1,000.0\n", SourceLocation{1, 18}, kFloatLeadingZero);
}

TEST_CASE("T4-FLT-LEX-3 a . with no digit after it fails at the literal's first byte") {
    checkLexicalFailure("return 1.\n", SourceLocation{1, 8}, kNeedsFractionDigit);
    checkLexicalFailure("return 1.x\n", SourceLocation{1, 8}, kNeedsFractionDigit);
    checkLexicalFailure("return 1. 5\n", SourceLocation{1, 8}, kNeedsFractionDigit);
    checkLexicalFailure("return -1.\n", SourceLocation{1, 8}, kNeedsFractionDigit);
    SECTION("1.; at the end of a continued line") {
        checkLexicalFailure("function main():\n    return 1.;\n        5\n", SourceLocation{2, 12},
                            kNeedsFractionDigit);
    }
    SECTION("1. at end of file on exact-size storage") {
        withExactStorage("return 1.", [](std::string_view source) {
            checkLexicalFailure(source, SourceLocation{1, 8}, kNeedsFractionDigit);
        });
        withExactStorage("function main():\n    return -1.", [](std::string_view source) {
            checkLexicalFailure(source, SourceLocation{2, 12}, kNeedsFractionDigit);
        });
    }
}

TEST_CASE("T4-FLT-LEX-4 a leading zero in the whole part fails at the first byte") {
    checkLexicalFailure("return 00.5\n", SourceLocation{1, 8}, kFloatLeadingZero);
    checkLexicalFailure("return 007.5\n", SourceLocation{1, 8}, kFloatLeadingZero);
    checkLexicalFailure("return -00.5\n", SourceLocation{1, 8}, kFloatLeadingZero);
    checkLexicalFailure("return -07.5\n", SourceLocation{1, 8}, kFloatLeadingZero);
    SECTION("Integer literals keep their plan 0002 errors (CH4, T4-NEG-7)") {
        checkLexicalFailure("return 007\n", SourceLocation{1, 8}, kIntegerLeadingZero);
        checkLexicalFailure("return -0\n", SourceLocation{1, 8}, kIntegerLeadingZero);
        checkLexicalFailure("return -00\n", SourceLocation{1, 8}, kIntegerLeadingZero);
        checkLexicalFailure("return -007\n", SourceLocation{1, 8}, kIntegerLeadingZero);
        checkLexicalFailure("return -0abc\n", SourceLocation{1, 8}, kIntegerLeadingZero);
    }
}

TEST_CASE("T4-FLT-LEX-5 a literal followed by an identifier character fails at its first byte") {
    for (const std::string_view source :
         {"return 1.5abc\n", "return 1.5e3\n", "return 1.5E3\n", "return 1.5_\n",
          "return -1.5x\n"}) {
        checkLexicalFailure(source, SourceLocation{1, 8}, kFollowedByIdentifier);
    }
}

TEST_CASE("T4-FLT-LEX-6 a . outside a Float literal is a Dot token") {
    // Updated under AC-2: a `.` that does not directly follow a digit run is the concatenation
    // token, so these sources lex; their syntax or declaration errors belong to later stages.
    SECTION(".5 is Dot, Integer") {
        const std::vector<Token> tokens = lineTokens("return .5\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::Dot,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 8});
        CHECK(tokens[2].integerValue == 5);
        CHECK(tokens[2].location == SourceLocation{1, 9});
    }
    SECTION("1 .5 is Integer, Dot, Integer") {
        const std::vector<Token> tokens = lineTokens("return 1 .5\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::IntegerLiteral,
                                TokenKind::Dot, TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].location == SourceLocation{1, 10});
        CHECK(tokens[3].integerValue == 5);
    }
    SECTION("1.5.2 is Float, Dot, Integer") {
        const std::vector<Token> tokens = lineTokens("return 1.5.2\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::FloatLiteral,
                                TokenKind::Dot, TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].text == "1.5");
        CHECK(tokens[2].location == SourceLocation{1, 11});
        CHECK(tokens[3].integerValue == 2);
        CHECK(tokens[3].location == SourceLocation{1, 12});
    }
}

TEST_CASE("T4-FLT-LEX-9 and T4-NEG-7 a negative all-zero Float literal fails at the -") {
    checkLexicalFailure("return -0.0\n", SourceLocation{1, 8}, kNegativeZero);
    checkLexicalFailure("return -0.000\n", SourceLocation{1, 8}, kNegativeZero);
    checkLexicalFailure("x = -0.0\n", SourceLocation{1, 5}, kNegativeZero);
    SECTION("0.0 is accepted and is +0.0") {
        const std::vector<Token> tokens = lineTokens("return 0.0\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::KeywordReturn, TokenKind::FloatLiteral});
        REQUIRE(tokens.size() == 2);
        CHECK(floatBits(tokens[1].floatValue) == floatBits(0.0));
    }
}

TEST_CASE("T4-FLT-LEX-10 negative Float literals in the plan 0003 positions; pass -1.5") {
    struct Context {
        std::string_view source;
        Kinds kinds;
        std::size_t literal;
        SourceLocation location;
    };
    const std::array<Context, 7> contexts = {{
        {"return -1.5\n", {TokenKind::KeywordReturn, TokenKind::FloatLiteral}, 1, {1, 8}},
        {"f(-1.5)\n",
         {TokenKind::Identifier, TokenKind::LeftParen, TokenKind::FloatLiteral,
          TokenKind::RightParen},
         2,
         {1, 3}},
        {"f(1, -1.5)\n",
         {TokenKind::Identifier, TokenKind::LeftParen, TokenKind::IntegerLiteral,
          TokenKind::Comma, TokenKind::FloatLiteral, TokenKind::RightParen},
         4,
         {1, 6}},
        {"x = -1.5\n", {TokenKind::Identifier, TokenKind::Assign, TokenKind::FloatLiteral}, 2,
         {1, 5}},
        {"a == -1.5\n", {TokenKind::Identifier, TokenKind::EqualEqual, TokenKind::FloatLiteral},
         2,
         {1, 6}},
        {"a != -1.5\n", {TokenKind::Identifier, TokenKind::BangEqual, TokenKind::FloatLiteral},
         2,
         {1, 6}},
        {"!-1.5\n", {TokenKind::Bang, TokenKind::FloatLiteral}, 1, {1, 2}},
    }};
    for (const Context& context : contexts) {
        INFO(context.source);
        const std::vector<Token> tokens = lineTokens(context.source);
        CHECK(kindsOf(tokens) == context.kinds);
        REQUIRE(context.literal < tokens.size());
        CHECK(tokens[context.literal].text == "-1.5");
        CHECK(tokens[context.literal].location == context.location);
        CHECK(floatBits(tokens[context.literal].floatValue) == floatBits(-1.5));
    }
    SECTION("pass -1.5 lexes - as Minus") {
        const std::vector<Token> tokens = lineTokens("pass -1.5\n");
        const Kinds expected = {TokenKind::KeywordPass, TokenKind::Minus,
                                TokenKind::FloatLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 6});
        CHECK(tokens[2].location == SourceLocation{1, 7});
        CHECK(floatBits(tokens[2].floatValue) == floatBits(1.5));
    }
    SECTION("after an operand or a space, - is Minus") {
        CHECK(kindsOf(lineTokens("a -1.5\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Minus, TokenKind::FloatLiteral});
        CHECK(kindsOf(lineTokens("x = - 1.5\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Assign, TokenKind::Minus,
                    TokenKind::FloatLiteral});
    }
}

TEST_CASE("T4-FLT-LEX-11 a 1 MiB fraction in a 2 MiB source lexes as one literal") {
    constexpr std::size_t kMebibyte = std::size_t{1} << 20U;
    constexpr std::string_view kPrefix = "function main():\n    return 1.";
    std::string source(kPrefix);
    source.append(kMebibyte, '5');
    source.append("\n//");
    const std::size_t padding = (2U * kMebibyte) - source.size() - 1U;
    source.append(padding, 'x');
    source.append("\n");
    REQUIRE(source.size() == 2U * kMebibyte);

    const std::vector<Token> tokens = lexSource(source);
    const std::size_t literal = requireValue(indexOf(tokens, TokenKind::FloatLiteral));
    CHECK(tokens[literal].location == SourceLocation{2, 12});
    CHECK(tokens[literal].text.size() == 2U + kMebibyte);
    // 1.555... (a million 5s) and 14/9 round to the same double.
    CHECK(floatBits(tokens[literal].floatValue) == floatBits(14.0 / 9.0));
    CHECK(tokens.back().kind == TokenKind::EndOfInput);
}

TEST_CASE("T4-FLT-LEX ; continuation before and after a Float literal") {
    SECTION("before") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    let x: Float =;\n        -1.5\n");
        const Kinds expected = {TokenKind::KeywordLet,   TokenKind::Identifier,
                                TokenKind::Colon,        TokenKind::TypeFloat,
                                TokenKind::Assign,       TokenKind::FloatLiteral,
                                TokenKind::Newline};
        CHECK(statementKinds(tokens, TokenKind::KeywordLet) == expected);
        const std::size_t literal = requireValue(indexOf(tokens, TokenKind::FloatLiteral));
        CHECK(tokens[literal].location == SourceLocation{3, 9});
        CHECK(floatBits(tokens[literal].floatValue) == floatBits(-1.5));
    }
    SECTION("after") {
        const std::vector<Token> tokens =
            lexSource("function main():\n    return 1.5 ==;\n        b\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::FloatLiteral,
                                TokenKind::EqualEqual, TokenKind::Identifier,
                                TokenKind::Newline};
        CHECK(statementKinds(tokens, TokenKind::KeywordReturn) == expected);
        const std::size_t literal = requireValue(indexOf(tokens, TokenKind::FloatLiteral));
        CHECK(tokens[literal].location == SourceLocation{2, 12});
        REQUIRE(literal + 2 < tokens.size());
        CHECK(tokens[literal + 2].location == SourceLocation{3, 9});
    }
}

TEST_CASE("T4-RND-A-4 the four rounding words lex as their own kinds") {
    const auto reserved = std::to_array<std::pair<std::string_view, TokenKind>>({
        {"round", TokenKind::KeywordRound},
        {"round_banker", TokenKind::KeywordRoundBanker},
        {"round_float", TokenKind::KeywordRoundFloat},
        {"round_float_banker", TokenKind::KeywordRoundFloatBanker},
    });
    static_assert(reserved.size() == 4);
    for (const auto& [word, kind] : reserved) {
        INFO(word);
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == kind);
        CHECK(tokens[0].kind != TokenKind::Identifier);
        CHECK(tokens[0].text == word);
        CHECK(tokens[0].location == SourceLocation{1, 1});
    }
    SECTION("near words are identifiers") {
        for (const std::string_view word : {"Round", "rounding", "round_"}) {
            INFO(word);
            const std::string source = std::string(word) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE_FALSE(tokens.empty());
            CHECK(tokens[0].kind == TokenKind::Identifier);
            CHECK(tokens[0].text == word);
        }
    }
    SECTION("round_float(-1.5, 2) has a negative literal after (") {
        const std::vector<Token> tokens = lineTokens("round_float(-1.5, 2)\n");
        const Kinds expected = {TokenKind::KeywordRoundFloat, TokenKind::LeftParen,
                                TokenKind::FloatLiteral,      TokenKind::Comma,
                                TokenKind::IntegerLiteral,    TokenKind::RightParen};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].location == SourceLocation{1, 13});
        CHECK(floatBits(tokens[2].floatValue) == floatBits(-1.5));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 10 (sections 4.8.1, 4.8.2, 5.1, 6.1; CH10, CH12, DQ-21): operator tokens with
// maximal munch, the reserved MinusMinus token, and the six arithmetic operators as new
// negative-literal positions. The syntax errors these tokens lead to are parser and CLI tests.
// ---------------------------------------------------------------------------------------------

namespace {

constexpr std::string_view kIntegerOutOfRange = "integer literal out of range";

/// One expected token: kind, source text, and location (plan 0004 section 9.6).
struct ExpectedToken {
    TokenKind kind;
    std::string_view text;
    SourceLocation location;
};

/// Checks that @p tokens are exactly @p expected, in order, with each text and location.
void checkTokens(const std::vector<Token>& tokens, const std::vector<ExpectedToken>& expected) {
    REQUIRE(tokens.size() == expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index) {
        INFO("token " << index);
        CHECK(tokens[index].kind == expected[index].kind);
        CHECK(tokens[index].text == expected[index].text);
        CHECK(tokens[index].location == expected[index].location);
    }
}

/// An arithmetic operator's spelling and token kind.
struct OperatorCase {
    std::string_view spelling;
    TokenKind kind;
};

/// The six arithmetic operators, each a negative-literal position (plan 0004 section 4.8.2).
constexpr std::array<OperatorCase, 6> kArithmeticOperators{{
    {"+", TokenKind::Plus},
    {"-", TokenKind::Minus},
    {"*", TokenKind::Star},
    {"**", TokenKind::StarStar},
    {"/", TokenKind::Slash},
    {"%", TokenKind::Percent},
}};

/// The number of tokens of kind @p kind in @p tokens.
[[nodiscard]] std::size_t countOf(const std::vector<Token>& tokens, TokenKind kind) {
    std::size_t count = 0;
    for (const Token& token : tokens) {
        if (token.kind == kind) {
            ++count;
        }
    }
    return count;
}

} // namespace

TEST_CASE("T4-OP-LEX-1 arithmetic operators lex as their own tokens at byte columns") {
    SECTION("spaced operators") {
        checkTokens(lineTokens("1 + 2 - 3 * 4 ** 5 / 6 % 7\n"),
                    {
                        {TokenKind::IntegerLiteral, "1", {1, 1}},
                        {TokenKind::Plus, "+", {1, 3}},
                        {TokenKind::IntegerLiteral, "2", {1, 5}},
                        {TokenKind::Minus, "-", {1, 7}},
                        {TokenKind::IntegerLiteral, "3", {1, 9}},
                        {TokenKind::Star, "*", {1, 11}},
                        {TokenKind::IntegerLiteral, "4", {1, 13}},
                        {TokenKind::StarStar, "**", {1, 15}},
                        {TokenKind::IntegerLiteral, "5", {1, 18}},
                        {TokenKind::Slash, "/", {1, 20}},
                        {TokenKind::IntegerLiteral, "6", {1, 22}},
                        {TokenKind::Percent, "%", {1, 24}},
                        {TokenKind::IntegerLiteral, "7", {1, 26}},
                    });
    }
    SECTION("unspaced operators between names") {
        checkTokens(lineTokens("a+b*c**d/e%f\n"),
                    {
                        {TokenKind::Identifier, "a", {1, 1}},
                        {TokenKind::Plus, "+", {1, 2}},
                        {TokenKind::Identifier, "b", {1, 3}},
                        {TokenKind::Star, "*", {1, 4}},
                        {TokenKind::Identifier, "c", {1, 5}},
                        {TokenKind::StarStar, "**", {1, 6}},
                        {TokenKind::Identifier, "d", {1, 8}},
                        {TokenKind::Slash, "/", {1, 9}},
                        {TokenKind::Identifier, "e", {1, 10}},
                        {TokenKind::Percent, "%", {1, 11}},
                        {TokenKind::Identifier, "f", {1, 12}},
                    });
    }
    SECTION("*** is StarStar then Star; **** is two StarStar; * * is two Star") {
        checkTokens(lineTokens("a***b\n"), {
                                               {TokenKind::Identifier, "a", {1, 1}},
                                               {TokenKind::StarStar, "**", {1, 2}},
                                               {TokenKind::Star, "*", {1, 4}},
                                               {TokenKind::Identifier, "b", {1, 5}},
                                           });
        checkTokens(lineTokens("a****b\n"), {
                                                {TokenKind::Identifier, "a", {1, 1}},
                                                {TokenKind::StarStar, "**", {1, 2}},
                                                {TokenKind::StarStar, "**", {1, 4}},
                                                {TokenKind::Identifier, "b", {1, 6}},
                                            });
        checkTokens(lineTokens("a * * b\n"), {
                                                 {TokenKind::Identifier, "a", {1, 1}},
                                                 {TokenKind::Star, "*", {1, 3}},
                                                 {TokenKind::Star, "*", {1, 5}},
                                                 {TokenKind::Identifier, "b", {1, 7}},
                                             });
    }
    SECTION("// and /* are checked before Slash") {
        checkTokens(lineTokens("a//b\n"), {{TokenKind::Identifier, "a", {1, 1}}});
        checkTokens(lineTokens("2 */*c*/ 3\n"), {
                                                    {TokenKind::IntegerLiteral, "2", {1, 1}},
                                                    {TokenKind::Star, "*", {1, 3}},
                                                    {TokenKind::IntegerLiteral, "3", {1, 10}},
                                                });
        checkTokens(lineTokens("a / /b\n"), {
                                                {TokenKind::Identifier, "a", {1, 1}},
                                                {TokenKind::Slash, "/", {1, 3}},
                                                {TokenKind::Slash, "/", {1, 5}},
                                                {TokenKind::Identifier, "b", {1, 6}},
                                            });
    }
    SECTION("an operator as the last bytes of exact-size storage") {
        for (const OperatorCase& operatorCase : kArithmeticOperators) {
            if (operatorCase.kind == TokenKind::Minus) {
                continue; // T2-LEX-6 covers a final -.
            }
            INFO(operatorCase.spelling);
            const std::string bytes =
                "function main():\n    return 1 " + std::string(operatorCase.spelling);
            withExactStorage(bytes, [&operatorCase](std::string_view source) {
                const std::vector<Token> tokens = lexSource(source);
                const std::size_t index = requireValue(indexOf(tokens, operatorCase.kind));
                CHECK(tokens[index].location == SourceLocation{2, 14});
                CHECK(tokens[index].text == operatorCase.spelling);
                CHECK(tokens.back().kind == TokenKind::EndOfInput);
            });
        }
    }
}

TEST_CASE("T4-OP-LEX-2 a digit-led - after an arithmetic operator is a negative literal") {
    SECTION("the plan's examples") {
        const std::vector<Token> minusMinusOne = lineTokens("5 - -1\n");
        checkTokens(minusMinusOne, {
                                       {TokenKind::IntegerLiteral, "5", {1, 1}},
                                       {TokenKind::Minus, "-", {1, 3}},
                                       {TokenKind::IntegerLiteral, "-1", {1, 5}},
                                   });
        REQUIRE(minusMinusOne.size() == 3);
        CHECK(minusMinusOne[2].integerValue == -1);

        const std::vector<Token> plus = lineTokens("1+-1\n");
        checkTokens(plus, {
                              {TokenKind::IntegerLiteral, "1", {1, 1}},
                              {TokenKind::Plus, "+", {1, 2}},
                              {TokenKind::IntegerLiteral, "-1", {1, 3}},
                          });

        const std::vector<Token> star = lineTokens("2*-3\n");
        checkTokens(star, {
                              {TokenKind::IntegerLiteral, "2", {1, 1}},
                              {TokenKind::Star, "*", {1, 2}},
                              {TokenKind::IntegerLiteral, "-3", {1, 3}},
                          });

        const std::vector<Token> slash = lineTokens("6/-2\n");
        checkTokens(slash, {
                               {TokenKind::IntegerLiteral, "6", {1, 1}},
                               {TokenKind::Slash, "/", {1, 2}},
                               {TokenKind::IntegerLiteral, "-2", {1, 3}},
                           });

        const std::vector<Token> percent = lineTokens("7 % -3\n");
        checkTokens(percent, {
                                 {TokenKind::IntegerLiteral, "7", {1, 1}},
                                 {TokenKind::Percent, "%", {1, 3}},
                                 {TokenKind::IntegerLiteral, "-3", {1, 5}},
                             });

        const std::vector<Token> power = lineTokens("2 ** -3\n");
        checkTokens(power, {
                               {TokenKind::IntegerLiteral, "2", {1, 1}},
                               {TokenKind::StarStar, "**", {1, 3}},
                               {TokenKind::IntegerLiteral, "-3", {1, 6}},
                           });
        REQUIRE(power.size() == 3);
        CHECK(power[2].integerValue == -3);

        const std::vector<Token> floatMinus = lineTokens("1.5 - -0.5\n");
        checkTokens(floatMinus, {
                                    {TokenKind::FloatLiteral, "1.5", {1, 1}},
                                    {TokenKind::Minus, "-", {1, 5}},
                                    {TokenKind::FloatLiteral, "-0.5", {1, 7}},
                                });
        REQUIRE(floatMinus.size() == 3);
        CHECK(floatBits(floatMinus[2].floatValue) == floatBits(-0.5));

        const std::vector<Token> floatPower = lineTokens("2.0 ** -1\n");
        checkTokens(floatPower, {
                                    {TokenKind::FloatLiteral, "2.0", {1, 1}},
                                    {TokenKind::StarStar, "**", {1, 5}},
                                    {TokenKind::IntegerLiteral, "-1", {1, 8}},
                                });
    }
    SECTION("every arithmetic operator, both literal kinds, spaced and unspaced") {
        for (const OperatorCase& operatorCase : kArithmeticOperators) {
            const std::string spelling(operatorCase.spelling);
            const std::size_t width = spelling.size();

            const std::string spacedInteger = "x " + spelling + " -1\n";
            INFO(spacedInteger);
            const std::vector<Token> integerTokens = lineTokens(spacedInteger);
            checkTokens(integerTokens, {
                                           {TokenKind::Identifier, "x", {1, 1}},
                                           {operatorCase.kind, operatorCase.spelling, {1, 3}},
                                           {TokenKind::IntegerLiteral, "-1", {1, 4 + width}},
                                       });

            const std::string spacedFloat = "x " + spelling + " -1.5\n";
            INFO(spacedFloat);
            const std::vector<Token> floatTokens = lineTokens(spacedFloat);
            checkTokens(floatTokens, {
                                         {TokenKind::Identifier, "x", {1, 1}},
                                         {operatorCase.kind, operatorCase.spelling, {1, 3}},
                                         {TokenKind::FloatLiteral, "-1.5", {1, 4 + width}},
                                     });
            REQUIRE(floatTokens.size() == 3);
            CHECK(floatBits(floatTokens[2].floatValue) == floatBits(-1.5));

            if (operatorCase.kind == TokenKind::Minus) {
                continue; // x--1 is MinusMinus (DQ-21), checked below.
            }
            const std::string unspaced = "x" + spelling + "-2.5\n";
            INFO(unspaced);
            checkTokens(lineTokens(unspaced),
                        {
                            {TokenKind::Identifier, "x", {1, 1}},
                            {operatorCase.kind, operatorCase.spelling, {1, 2}},
                            {TokenKind::FloatLiteral, "-2.5", {1, 2 + width}},
                        });
        }
    }
    SECTION("two adjacent - are one MinusMinus token") {
        const std::vector<Token> tokens = lineTokens("5--1\n");
        checkTokens(tokens, {
                                {TokenKind::IntegerLiteral, "5", {1, 1}},
                                {TokenKind::MinusMinus, "--", {1, 2}},
                                {TokenKind::IntegerLiteral, "1", {1, 4}},
                            });
        REQUIRE(tokens.size() == 3);
        CHECK(tokens[2].integerValue == 1);
        checkTokens(lineTokens("--x\n"), {
                                             {TokenKind::MinusMinus, "--", {1, 1}},
                                             {TokenKind::Identifier, "x", {1, 3}},
                                         });
    }
    SECTION("- separated by whitespace are two tokens") {
        checkTokens(lineTokens("- -x\n"), {
                                              {TokenKind::Minus, "-", {1, 1}},
                                              {TokenKind::Minus, "-", {1, 3}},
                                              {TokenKind::Identifier, "x", {1, 4}},
                                          });
    }
    SECTION("a - after an operand is Minus") {
        const Kinds nameMinusLiteral = {TokenKind::Identifier, TokenKind::Minus,
                                        TokenKind::IntegerLiteral};
        CHECK(kindsOf(lineTokens("a-1\n")) == nameMinusLiteral);
        CHECK(kindsOf(lineTokens("a -1\n")) == nameMinusLiteral);
        const Kinds callMinus = {TokenKind::Identifier, TokenKind::LeftParen,
                                 TokenKind::IntegerLiteral, TokenKind::RightParen,
                                 TokenKind::Minus, TokenKind::IntegerLiteral};
        CHECK(kindsOf(lineTokens("f(1)-1\n")) == callMinus);
        CHECK(kindsOf(lineTokens("f(1)-0\n")) == callMinus);
        CHECK(kindsOf(lineTokens("x-y\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Minus, TokenKind::Identifier});
        CHECK(kindsOf(lineTokens("null -1\n")) ==
              Kinds{TokenKind::KeywordNull, TokenKind::Minus, TokenKind::IntegerLiteral});
    }
}

TEST_CASE("T4-OP-LEX-3 negative-literal errors after an operator are at the second -") {
    checkLexicalFailure("1 - -0\n", SourceLocation{1, 5}, kIntegerLeadingZero);
    checkLexicalFailure("2 * -007\n", SourceLocation{1, 5}, kIntegerLeadingZero);
    checkLexicalFailure("x - -0.0\n", SourceLocation{1, 5}, kNegativeZero);
    checkLexicalFailure("1 + -9223372036854775809\n", SourceLocation{1, 5}, kIntegerOutOfRange);
    checkLexicalFailure("1 + -1abc\n", SourceLocation{1, 5}, kFollowedByIdentifier);
    SECTION("each rule after each arithmetic operator") {
        for (const OperatorCase& operatorCase : kArithmeticOperators) {
            const std::string spelling(operatorCase.spelling);
            const SourceLocation secondMinus{1, 4 + spelling.size()};
            checkLexicalFailure("1 " + spelling + " -0\n", secondMinus, kIntegerLeadingZero);
            checkLexicalFailure("1 " + spelling + " -007\n", secondMinus, kIntegerLeadingZero);
            checkLexicalFailure("1 " + spelling + " -0.0\n", secondMinus, kNegativeZero);
            checkLexicalFailure("1 " + spelling + " -00.5\n", secondMinus, kFloatLeadingZero);
            checkLexicalFailure("1 " + spelling + " -1.\n", secondMinus, kNeedsFractionDigit);
            checkLexicalFailure("1 " + spelling + " -1x\n", secondMinus, kFollowedByIdentifier);
            checkLexicalFailure("1 " + spelling + " -9223372036854775809\n", secondMinus,
                                kIntegerOutOfRange);
        }
    }
    SECTION("1 + -9223372036854775808 is one literal holding INT64_MIN") {
        const std::vector<Token> tokens = lineTokens("1 + -9223372036854775808\n");
        CHECK(kindsOf(tokens) == Kinds{TokenKind::IntegerLiteral, TokenKind::Plus,
                                       TokenKind::IntegerLiteral});
        REQUIRE(tokens.size() == 3);
        CHECK(tokens[2].integerValue == (std::numeric_limits<std::int64_t>::min)());
        CHECK(tokens[2].location == SourceLocation{1, 5});
    }
}

TEST_CASE("T4-GRP-2 negative literals inside grouping parentheses") {
    SECTION("(-2), ( -2 ), and (-0.5) are (, a negative literal, and )") {
        checkTokens(lineTokens("(-2)\n"), {
                                              {TokenKind::LeftParen, "(", {1, 1}},
                                              {TokenKind::IntegerLiteral, "-2", {1, 2}},
                                              {TokenKind::RightParen, ")", {1, 4}},
                                          });
        checkTokens(lineTokens("( -2 )\n"), {
                                                {TokenKind::LeftParen, "(", {1, 1}},
                                                {TokenKind::IntegerLiteral, "-2", {1, 3}},
                                                {TokenKind::RightParen, ")", {1, 6}},
                                            });
        const std::vector<Token> tokens = lineTokens("(-0.5)\n");
        checkTokens(tokens, {
                                {TokenKind::LeftParen, "(", {1, 1}},
                                {TokenKind::FloatLiteral, "-0.5", {1, 2}},
                                {TokenKind::RightParen, ")", {1, 6}},
                            });
        REQUIRE(tokens.size() == 3);
        CHECK(floatBits(tokens[1].floatValue) == floatBits(-0.5));
    }
    SECTION(") is not a position: (a)-1, (a) -1, and (1)-1 lex - as Minus") {
        checkTokens(lineTokens("(a)-1\n"), {
                                               {TokenKind::LeftParen, "(", {1, 1}},
                                               {TokenKind::Identifier, "a", {1, 2}},
                                               {TokenKind::RightParen, ")", {1, 3}},
                                               {TokenKind::Minus, "-", {1, 4}},
                                               {TokenKind::IntegerLiteral, "1", {1, 5}},
                                           });
        checkTokens(lineTokens("(a) -1\n"), {
                                                {TokenKind::LeftParen, "(", {1, 1}},
                                                {TokenKind::Identifier, "a", {1, 2}},
                                                {TokenKind::RightParen, ")", {1, 3}},
                                                {TokenKind::Minus, "-", {1, 5}},
                                                {TokenKind::IntegerLiteral, "1", {1, 6}},
                                            });
        checkTokens(lineTokens("(1)-1\n"), {
                                               {TokenKind::LeftParen, "(", {1, 1}},
                                               {TokenKind::IntegerLiteral, "1", {1, 2}},
                                               {TokenKind::RightParen, ")", {1, 3}},
                                               {TokenKind::Minus, "-", {1, 4}},
                                               {TokenKind::IntegerLiteral, "1", {1, 5}},
                                           });
    }
    SECTION("(-0), (-007), and (-0.0) fail at the -") {
        checkLexicalFailure("return (-0)\n", SourceLocation{1, 9}, kIntegerLeadingZero);
        checkLexicalFailure("return (-007)\n", SourceLocation{1, 9}, kIntegerLeadingZero);
        checkLexicalFailure("return (-0.0)\n", SourceLocation{1, 9}, kNegativeZero);
    }
}

TEST_CASE("T4-NEG-7 negative literal tokens are unchanged by unary minus") {
    SECTION("(-9223372036854775808) is one literal") {
        const std::vector<Token> tokens = lineTokens("(-9223372036854775808)\n");
        checkTokens(tokens, {
                                {TokenKind::LeftParen, "(", {1, 1}},
                                {TokenKind::IntegerLiteral, "-9223372036854775808", {1, 2}},
                                {TokenKind::RightParen, ")", {1, 22}},
                            });
        REQUIRE(tokens.size() == 3);
        CHECK(tokens[1].integerValue == (std::numeric_limits<std::int64_t>::min)());
    }
    SECTION("2^63 not joined to its - is out of range at the 9") {
        checkLexicalFailure("return - 9223372036854775808\n", SourceLocation{1, 10},
                            kIntegerOutOfRange);
        checkLexicalFailure("return -/*c*/9223372036854775808\n", SourceLocation{1, 14},
                            kIntegerOutOfRange);
        checkLexicalFailure("return -(9223372036854775808)\n", SourceLocation{1, 10},
                            kIntegerOutOfRange);
    }
}

TEST_CASE("T4-NEG-10 two adjacent - are one MinusMinus token at the first -") {
    SECTION("--x, ---x, ---1, and ----x after return") {
        checkTokens(lineTokens("return --x\n"), {
                                                    {TokenKind::KeywordReturn, "return", {1, 1}},
                                                    {TokenKind::MinusMinus, "--", {1, 8}},
                                                    {TokenKind::Identifier, "x", {1, 10}},
                                                });
        checkTokens(lineTokens("return ---x\n"), {
                                                     {TokenKind::KeywordReturn, "return", {1, 1}},
                                                     {TokenKind::MinusMinus, "--", {1, 8}},
                                                     {TokenKind::Minus, "-", {1, 10}},
                                                     {TokenKind::Identifier, "x", {1, 11}},
                                                 });
        // MinusMinus is not a negative-literal position, so the third - is Minus.
        checkTokens(lineTokens("return ---1\n"), {
                                                     {TokenKind::KeywordReturn, "return", {1, 1}},
                                                     {TokenKind::MinusMinus, "--", {1, 8}},
                                                     {TokenKind::Minus, "-", {1, 10}},
                                                     {TokenKind::IntegerLiteral, "1", {1, 11}},
                                                 });
        checkTokens(lineTokens("return ----x\n"),
                    {
                        {TokenKind::KeywordReturn, "return", {1, 1}},
                        {TokenKind::MinusMinus, "--", {1, 8}},
                        {TokenKind::MinusMinus, "--", {1, 10}},
                        {TokenKind::Identifier, "x", {1, 12}},
                    });
    }
    SECTION("MinusMinus in every position, before the negative-literal rule") {
        checkTokens(lineTokens("x--\n"), {
                                             {TokenKind::Identifier, "x", {1, 1}},
                                             {TokenKind::MinusMinus, "--", {1, 2}},
                                         });
        checkTokens(lineTokens("pass --1\n"), {
                                                  {TokenKind::KeywordPass, "pass", {1, 1}},
                                                  {TokenKind::MinusMinus, "--", {1, 6}},
                                                  {TokenKind::IntegerLiteral, "1", {1, 8}},
                                              });
        checkTokens(lineTokens("x = --1\n"), {
                                                 {TokenKind::Identifier, "x", {1, 1}},
                                                 {TokenKind::Assign, "=", {1, 3}},
                                                 {TokenKind::MinusMinus, "--", {1, 5}},
                                                 {TokenKind::IntegerLiteral, "1", {1, 7}},
                                             });
        checkTokens(lineTokens("f(--1)\n"), {
                                                {TokenKind::Identifier, "f", {1, 1}},
                                                {TokenKind::LeftParen, "(", {1, 2}},
                                                {TokenKind::MinusMinus, "--", {1, 3}},
                                                {TokenKind::IntegerLiteral, "1", {1, 5}},
                                                {TokenKind::RightParen, ")", {1, 6}},
                                            });
        checkTokens(lineTokens("return 0--x\n"), {
                                                     {TokenKind::KeywordReturn, "return", {1, 1}},
                                                     {TokenKind::IntegerLiteral, "0", {1, 8}},
                                                     {TokenKind::MinusMinus, "--", {1, 9}},
                                                     {TokenKind::Identifier, "x", {1, 11}},
                                                 });
        checkTokens(lineTokens("return 5---1\n"), {
                                                      {TokenKind::KeywordReturn, "return", {1, 1}},
                                                      {TokenKind::IntegerLiteral, "5", {1, 8}},
                                                      {TokenKind::MinusMinus, "--", {1, 9}},
                                                      {TokenKind::Minus, "-", {1, 11}},
                                                      {TokenKind::IntegerLiteral, "1", {1, 12}},
                                                  });
        const std::vector<Token> letTokens = lineTokens("let a: Integer = 1--1\n");
        const std::size_t pair = requireValue(indexOf(letTokens, TokenKind::MinusMinus));
        CHECK(letTokens[pair].location == SourceLocation{1, 19});
        CHECK(countOf(letTokens, TokenKind::MinusMinus) == 1);
        CHECK(countOf(letTokens, TokenKind::Minus) == 0);
    }
    SECTION("strings and comments never produce MinusMinus") {
        const std::vector<Token> stringTokens = lineTokens("f(\"--\")\n");
        CHECK(kindsOf(stringTokens) == Kinds{TokenKind::Identifier, TokenKind::LeftParen,
                                             TokenKind::StringLiteral, TokenKind::RightParen});
        REQUIRE(stringTokens.size() == 4);
        CHECK(stringTokens[2].stringValue == "--");
        CHECK(kindsOf(lineTokens("a // --\n")) == Kinds{TokenKind::Identifier});
        CHECK(kindsOf(lineTokens("a /* -- */ b\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Identifier});
        checkTokens(lineTokens("-/*c*/-x\n"), {
                                                  {TokenKind::Minus, "-", {1, 1}},
                                                  {TokenKind::Minus, "-", {1, 7}},
                                                  {TokenKind::Identifier, "x", {1, 8}},
                                              });
    }
    SECTION("100,000 adjacent - lex in one pass as 50,000 MinusMinus tokens") {
        constexpr std::size_t kMinusCount = 100'000;
        std::string source = "return ";
        source.append(kMinusCount, '-');
        source.append("x\n");
        const std::vector<Token> tokens = lineTokens(source);
        REQUIRE(tokens.size() == 2U + (kMinusCount / 2U));
        CHECK(tokens[1].kind == TokenKind::MinusMinus);
        CHECK(tokens[1].location == SourceLocation{1, 8});
        CHECK(countOf(tokens, TokenKind::MinusMinus) == kMinusCount / 2U);
        CHECK(countOf(tokens, TokenKind::Minus) == 0);
        CHECK(tokens.back().kind == TokenKind::Identifier);
        CHECK(tokens.back().location == SourceLocation{1, 8 + kMinusCount});
    }
    SECTION("100,001 adjacent - end in one Minus") {
        constexpr std::size_t kMinusCount = 100'001;
        std::string source = "return ";
        source.append(kMinusCount, '-');
        source.append("x\n");
        const std::vector<Token> tokens = lineTokens(source);
        REQUIRE(tokens.size() == 3U + (kMinusCount / 2U));
        CHECK(countOf(tokens, TokenKind::MinusMinus) == kMinusCount / 2U);
        REQUIRE(tokens.size() >= 2);
        CHECK(tokens[tokens.size() - 2].kind == TokenKind::Minus);
        CHECK(tokens[tokens.size() - 2].location == SourceLocation{1, 7 + kMinusCount});
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 17 (sections 4.9, 5.2; CH5, DQ-6): `floor` and `ceil` are reserved words with
// their own token kinds; the draft's misspelling `ciel` stays an identifier. The syntax errors
// these words lead to are parser and CLI tests (T4-FC-3).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-FC-3 floor and ceil lex as their own kinds; ciel is an identifier") {
    const auto reserved = std::to_array<std::pair<std::string_view, TokenKind>>({
        {"floor", TokenKind::KeywordFloor},
        {"ceil", TokenKind::KeywordCeil},
    });
    for (const auto& [word, kind] : reserved) {
        INFO(word);
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == kind);
        CHECK(tokens[0].kind != TokenKind::Identifier);
        CHECK(tokens[0].text == word);
        CHECK(tokens[0].location == SourceLocation{1, 1});
    }
    SECTION("ciel and other near words are identifiers") {
        for (const std::string_view word :
             {"ciel", "Floor", "CEIL", "floors", "ceiling", "floor_", "_ceil", "floor2"}) {
            INFO(word);
            const std::string source = std::string(word) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE_FALSE(tokens.empty());
            CHECK(tokens[0].kind == TokenKind::Identifier);
            CHECK(tokens[0].text == word);
        }
    }
    SECTION("floor(-2.1) and ceil(x) lex as keyword, (, argument, )") {
        const std::vector<Token> floorTokens = lineTokens("return floor(-2.1)\n");
        const Kinds floorExpected = {TokenKind::KeywordReturn, TokenKind::KeywordFloor,
                                     TokenKind::LeftParen, TokenKind::FloatLiteral,
                                     TokenKind::RightParen};
        CHECK(kindsOf(floorTokens) == floorExpected);
        REQUIRE(floorTokens.size() == floorExpected.size());
        CHECK(floorTokens[1].location == SourceLocation{1, 8});
        CHECK(floorTokens[3].location == SourceLocation{1, 14});
        CHECK(floatBits(floorTokens[3].floatValue) == floatBits(-2.1));

        const std::vector<Token> ceilTokens = lineTokens("ceil(x)\n");
        const Kinds ceilExpected = {TokenKind::KeywordCeil, TokenKind::LeftParen,
                                    TokenKind::Identifier, TokenKind::RightParen};
        CHECK(kindsOf(ceilTokens) == ceilExpected);
    }
    SECTION("ciel(1.5) lexes as an identifier call") {
        const Kinds expected = {TokenKind::Identifier, TokenKind::LeftParen,
                                TokenKind::FloatLiteral, TokenKind::RightParen};
        CHECK(kindsOf(lineTokens("ciel(1.5)\n")) == expected);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 18 (sections 4.10, 5.2; CH5): `intdiv` is a reserved word with its own token
// kind. The syntax errors it leads to are parser and CLI tests (T4-IDIV-4).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-IDIV-4 intdiv lexes as its own kind; near words are identifiers") {
    {
        const std::vector<Token> tokens = lexSource("intdiv\n");
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == TokenKind::KeywordIntdiv);
        CHECK(tokens[0].kind != TokenKind::Identifier);
        CHECK(tokens[0].text == "intdiv");
        CHECK(tokens[0].location == SourceLocation{1, 1});
    }
    SECTION("near words are identifiers") {
        for (const std::string_view word :
             {"IntDiv", "INTDIV", "intDiv", "int_div", "intdivide", "intdiv_", "_intdiv",
              "intdiv2", "intdi", "ntdiv"}) {
            INFO(word);
            const std::string source = std::string(word) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE_FALSE(tokens.empty());
            CHECK(tokens[0].kind == TokenKind::Identifier);
            CHECK(tokens[0].text == word);
        }
    }
    SECTION("intdiv(-7, 2) lexes as keyword, (, literal, comma, literal, )") {
        const std::vector<Token> tokens = lineTokens("return intdiv(-7, 2)\n");
        const Kinds expected = {TokenKind::KeywordReturn,  TokenKind::KeywordIntdiv,
                                TokenKind::LeftParen,      TokenKind::IntegerLiteral,
                                TokenKind::Comma,          TokenKind::IntegerLiteral,
                                TokenKind::RightParen};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 8});
        CHECK(tokens[3].location == SourceLocation{1, 15});
        CHECK(tokens[3].integerValue == -7);
        CHECK(tokens[5].location == SourceLocation{1, 19});
    }
    SECTION("intdiv(a, b) as a statement") {
        const Kinds expected = {TokenKind::KeywordIntdiv, TokenKind::LeftParen,
                                TokenKind::Identifier,    TokenKind::Comma,
                                TokenKind::Identifier,    TokenKind::RightParen};
        CHECK(kindsOf(lineTokens("intdiv(a, b)\n")) == expected);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 1 (sections 4.2, 5.1, 5.2; CH2): `then`, `while`, and `bound` are reserved
// words, each with its own token kind; `if`, `elseif`, and `else` keep theirs. The syntax errors
// these words lead to in a name position are CLI tests (T5-LEX-1).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T5-LEX-1 then, while, and bound lex as their own kinds; near words are identifiers") {
    const auto reserved = std::to_array<std::pair<std::string_view, TokenKind>>({
        {"then", TokenKind::KeywordThen},
        {"while", TokenKind::KeywordWhile},
        {"bound", TokenKind::KeywordBound},
    });
    static_assert(reserved.size() == 3);
    for (const auto& [word, kind] : reserved) {
        INFO(word);
        const std::string source = std::string(word) + "\n";
        const std::vector<Token> tokens = lexSource(source);
        REQUIRE_FALSE(tokens.empty());
        CHECK(tokens[0].kind == kind);
        CHECK(tokens[0].kind != TokenKind::Identifier);
        CHECK(tokens[0].text == word);
        CHECK(tokens[0].location == SourceLocation{1, 1});
    }
    SECTION("thenx, whiles, and bounded are identifiers") {
        for (const std::string_view word : {"thenx", "whiles", "bounded"}) {
            INFO(word);
            const std::string source = std::string(word) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE_FALSE(tokens.empty());
            CHECK(tokens[0].kind == TokenKind::Identifier);
            CHECK(tokens[0].text == word);
            CHECK(tokens[0].location == SourceLocation{1, 1});
        }
    }
    SECTION("if, elseif, and else keep their token kinds") {
        const auto kept = std::to_array<std::pair<std::string_view, TokenKind>>({
            {"if", TokenKind::KeywordIf},
            {"elseif", TokenKind::KeywordElseif},
            {"else", TokenKind::KeywordElse},
        });
        for (const auto& [word, kind] : kept) {
            INFO(word);
            const std::string source = std::string(word) + "\n";
            const std::vector<Token> tokens = lexSource(source);
            REQUIRE_FALSE(tokens.empty());
            CHECK(tokens[0].kind == kind);
        }
    }
    SECTION("each word in a name position lexes as its keyword at the word") {
        const std::vector<Token> letTokens = lineTokens("let then: Integer = 1\n");
        const Kinds letExpected = {TokenKind::KeywordLet, TokenKind::KeywordThen,
                                   TokenKind::Colon,      TokenKind::TypeInteger,
                                   TokenKind::Assign,     TokenKind::IntegerLiteral};
        CHECK(kindsOf(letTokens) == letExpected);
        REQUIRE(letTokens.size() == letExpected.size());
        CHECK(letTokens[1].location == SourceLocation{1, 5});

        const std::vector<Token> functionTokens = lineTokens("function while(): Integer:\n");
        const Kinds functionExpected = {TokenKind::KeywordFunction, TokenKind::KeywordWhile,
                                        TokenKind::LeftParen,       TokenKind::RightParen,
                                        TokenKind::Colon,           TokenKind::TypeInteger,
                                        TokenKind::Colon};
        CHECK(kindsOf(functionTokens) == functionExpected);
        REQUIRE(functionTokens.size() == functionExpected.size());
        CHECK(functionTokens[1].location == SourceLocation{1, 10});

        const std::vector<Token> symbolTokens = lineTokens("symbol bound\n");
        const Kinds symbolExpected = {TokenKind::KeywordSymbol, TokenKind::KeywordBound};
        CHECK(kindsOf(symbolTokens) == symbolExpected);
        REQUIRE(symbolTokens.size() == symbolExpected.size());
        CHECK(symbolTokens[1].location == SourceLocation{1, 8});
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 13 (sections 4.2, 6.1; OQ-13, OQ-17): the comparison tokens `<`, `<=`, `>`, and
// `>=` (longest first, one byte of lookahead), and the negative-literal positions after them and
// after `if`, `elseif`, `while`, `then`, and `else`. The `.` parts of T5-LEX-2 and T5-LEX-3 follow
// in their own section below.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T5-LEX-2 <, <=, >, and >= lex as operator tokens; < = is two tokens") {
    SECTION("each operator is one token at its first byte") {
        const std::vector<Token> tokens = lineTokens("a < b <= c > d >= e\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Less,
                                TokenKind::Identifier, TokenKind::LessEqual,
                                TokenKind::Identifier, TokenKind::Greater,
                                TokenKind::Identifier, TokenKind::GreaterEqual,
                                TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 3});
        CHECK(tokens[1].text == "<");
        CHECK(tokens[3].location == SourceLocation{1, 7});
        CHECK(tokens[3].text == "<=");
        CHECK(tokens[5].location == SourceLocation{1, 12});
        CHECK(tokens[5].text == ">");
        CHECK(tokens[7].location == SourceLocation{1, 16});
        CHECK(tokens[7].text == ">=");
        CHECK(tokens[8].location == SourceLocation{1, 19});
    }
    SECTION("with no spaces the operators are still single tokens") {
        CHECK(kindsOf(lineTokens("a<b\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Less, TokenKind::Identifier});
        CHECK(kindsOf(lineTokens("a<=b\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::LessEqual, TokenKind::Identifier});
        CHECK(kindsOf(lineTokens("a>b\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::Greater, TokenKind::Identifier});
        CHECK(kindsOf(lineTokens("a>=b\n")) ==
              Kinds{TokenKind::Identifier, TokenKind::GreaterEqual, TokenKind::Identifier});
    }
    SECTION("< = and > = are two tokens each") {
        const std::vector<Token> less = lineTokens("a < = b\n");
        const Kinds lessExpected = {TokenKind::Identifier, TokenKind::Less, TokenKind::Assign,
                                    TokenKind::Identifier};
        CHECK(kindsOf(less) == lessExpected);
        REQUIRE(less.size() == lessExpected.size());
        CHECK(less[1].location == SourceLocation{1, 3});
        CHECK(less[2].location == SourceLocation{1, 5});
        CHECK(kindsOf(lineTokens("a > = b\n")) == Kinds{TokenKind::Identifier,
                                                       TokenKind::Greater, TokenKind::Assign,
                                                       TokenKind::Identifier});
    }
    SECTION("<= followed by = is LessEqual then Assign") {
        CHECK(kindsOf(lineTokens("a <== b\n")) == Kinds{TokenKind::Identifier,
                                                       TokenKind::LessEqual, TokenKind::Assign,
                                                       TokenKind::Identifier});
    }
    SECTION("if c then -9223372036854775808 else 0 lexes one negative literal") {
        const std::vector<Token> tokens =
            lineTokens("if c then -9223372036854775808 else 0\n");
        const Kinds expected = {TokenKind::KeywordIf,      TokenKind::Identifier,
                                TokenKind::KeywordThen,    TokenKind::IntegerLiteral,
                                TokenKind::KeywordElse,    TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[3].integerValue == std::numeric_limits<std::int64_t>::min());
        CHECK(tokens[3].location == SourceLocation{1, 11});
    }
    SECTION("a < -9223372036854775808 lexes one negative literal") {
        const std::vector<Token> tokens = lineTokens("a < -9223372036854775808\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Less,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].integerValue == std::numeric_limits<std::int64_t>::min());
        CHECK(tokens[2].location == SourceLocation{1, 5});
    }
}

TEST_CASE("T5-LEX-3 every new negative-literal position lexes one negative literal") {
    struct Position {
        std::string_view prefix;
        Kinds prefixKinds;
    };
    const auto positions = std::to_array<Position>({
        {"a <", {TokenKind::Identifier, TokenKind::Less}},
        {"a <=", {TokenKind::Identifier, TokenKind::LessEqual}},
        {"a >", {TokenKind::Identifier, TokenKind::Greater}},
        {"a >=", {TokenKind::Identifier, TokenKind::GreaterEqual}},
        {"if", {TokenKind::KeywordIf}},
        {"elseif", {TokenKind::KeywordElseif}},
        {"while", {TokenKind::KeywordWhile}},
        {"a then", {TokenKind::Identifier, TokenKind::KeywordThen}},
        {"a else", {TokenKind::Identifier, TokenKind::KeywordElse}},
    });
    static_assert(positions.size() == 9);
    for (const Position& position : positions) {
        const std::size_t literal = position.prefixKinds.size();
        const std::size_t column = position.prefix.size() + 2;
        DYNAMIC_SECTION("INT64_MIN after " << position.prefix) {
            const std::string source =
                std::string(position.prefix) + " -9223372036854775808\n";
            const std::vector<Token> tokens = lineTokens(source);
            Kinds expected = position.prefixKinds;
            expected.push_back(TokenKind::IntegerLiteral);
            CHECK(kindsOf(tokens) == expected);
            REQUIRE(tokens.size() == expected.size());
            CHECK(tokens[literal].integerValue == std::numeric_limits<std::int64_t>::min());
            CHECK(tokens[literal].location == SourceLocation{1, column});
        }
        DYNAMIC_SECTION("-1.5 after " << position.prefix) {
            const std::string source = std::string(position.prefix) + " -1.5\n";
            const std::vector<Token> tokens = lineTokens(source);
            Kinds expected = position.prefixKinds;
            expected.push_back(TokenKind::FloatLiteral);
            CHECK(kindsOf(tokens) == expected);
            REQUIRE(tokens.size() == expected.size());
            CHECK(tokens[literal].text == "-1.5");
            CHECK(floatBits(tokens[literal].floatValue) == floatBits(-1.5));
            CHECK(tokens[literal].location == SourceLocation{1, column});
        }
    }
    SECTION("with no space after <, <=, >, and >=, -1 is one negative literal") {
        struct Tight {
            std::string_view source;
            TokenKind op;
            std::size_t column;
        };
        const auto cases = std::to_array<Tight>({
            {"a<-1\n", TokenKind::Less, 3},
            {"a<=-1\n", TokenKind::LessEqual, 4},
            {"a>-1\n", TokenKind::Greater, 3},
            {"a>=-1\n", TokenKind::GreaterEqual, 4},
        });
        for (const Tight& tight : cases) {
            INFO(tight.source);
            const std::vector<Token> tokens = lineTokens(tight.source);
            const Kinds expected = {TokenKind::Identifier, tight.op, TokenKind::IntegerLiteral};
            CHECK(kindsOf(tokens) == expected);
            REQUIRE(tokens.size() == expected.size());
            CHECK(tokens[2].integerValue == -1);
            CHECK(tokens[2].location == SourceLocation{1, tight.column});
        }
    }
}

TEST_CASE("T5-LEX-3 < and > as the last input byte on exact-size storage") {
    struct Ending {
        std::string_view source;
        TokenKind kind;
    };
    // `    return a ` is 13 bytes, so the operator is on line 2 at column 14. A source whose last
    // byte is `<` is also the case of `<=` split by the end of input.
    const auto endings = std::to_array<Ending>({
        {"function main():\n    return a <", TokenKind::Less},
        {"function main():\n    return a >", TokenKind::Greater},
        {"function main():\n    return a <\n", TokenKind::Less},
        {"function main():\n    return a >\n", TokenKind::Greater},
    });
    for (const Ending& ending : endings) {
        INFO(ending.source);
        withExactStorage(ending.source, [&ending](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t op = requireValue(indexOf(tokens, ending.kind));
            CHECK(tokens[op].location == SourceLocation{2, 14});
            CHECK(tokens[op].text.size() == 1);
            REQUIRE(op + 1 < tokens.size());
            CHECK(tokens[op + 1].kind == TokenKind::Newline);
            CHECK_FALSE(indexOf(tokens, TokenKind::LessEqual).has_value());
            CHECK_FALSE(indexOf(tokens, TokenKind::GreaterEqual).has_value());
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("<= and >= as the last two bytes are one token each") {
        withExactStorage("function main():\n    return a <=", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t op = requireValue(indexOf(tokens, TokenKind::LessEqual));
            CHECK(tokens[op].location == SourceLocation{2, 14});
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
        withExactStorage("function main():\n    return a >=", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t op = requireValue(indexOf(tokens, TokenKind::GreaterEqual));
            CHECK(tokens[op].location == SourceLocation{2, 14});
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 14 (sections 4.2, 4.18, 5.1): the `.` token. A `.` directly after a digit run
// belongs to a Float literal (checked first); every other `.` is TokenKind::Dot, and `.` is a
// negative-literal position.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T5-LEX-2 . lexes as the Dot token outside a Float literal") {
    SECTION("\"a\" . \"b\" is String, Dot, String") {
        const std::vector<Token> tokens = lineTokens("\"a\" . \"b\"\n");
        const Kinds expected = {TokenKind::StringLiteral, TokenKind::Dot,
                                TokenKind::StringLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 5});
        CHECK(tokens[1].text == ".");
    }
    SECTION("x.y with no spaces is Identifier, Dot, Identifier") {
        const std::vector<Token> tokens = lineTokens("x.y\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Dot, TokenKind::Identifier};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 2});
    }
    SECTION("x . 1 is Identifier, Dot, Integer") {
        const std::vector<Token> tokens = lineTokens("x . 1\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Dot,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 3});
        CHECK(tokens[2].integerValue == 1);
    }
    SECTION("1.5 is still one Float literal") {
        const std::vector<Token> tokens = lineTokens("return 1.5\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::FloatLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(floatBits(tokens[1].floatValue) == floatBits(1.5));
    }
    SECTION("1.5.2 is Float, Dot, Integer") {
        const std::vector<Token> tokens = lineTokens("return 1.5.2\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::FloatLiteral,
                                TokenKind::Dot, TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].location == SourceLocation{1, 11});
    }
    SECTION("a digit run and . with no fraction digit stays a Float literal error") {
        checkLexicalFailure("return 1.x\n", SourceLocation{1, 8}, kNeedsFractionDigit);
        checkLexicalFailure("return 1.\"a\"\n", SourceLocation{1, 8}, kNeedsFractionDigit);
        checkLexicalFailure("return 1. 5\n", SourceLocation{1, 8}, kNeedsFractionDigit);
    }
}

TEST_CASE("T5-LEX-3 . is a negative-literal position") {
    SECTION("INT64_MIN after . and a space") {
        const std::vector<Token> tokens = lineTokens("a . -9223372036854775808\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Dot,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].integerValue == std::numeric_limits<std::int64_t>::min());
        CHECK(tokens[2].location == SourceLocation{1, 5});
    }
    SECTION("-1.5 after . and a space") {
        const std::vector<Token> tokens = lineTokens("a . -1.5\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Dot,
                                TokenKind::FloatLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].text == "-1.5");
        CHECK(floatBits(tokens[2].floatValue) == floatBits(-1.5));
        CHECK(tokens[2].location == SourceLocation{1, 5});
    }
    SECTION("\"a\".-1 with no space is String, Dot, negative Integer") {
        const std::vector<Token> tokens = lineTokens("\"a\".-1\n");
        const Kinds expected = {TokenKind::StringLiteral, TokenKind::Dot,
                                TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[1].location == SourceLocation{1, 4});
        CHECK(tokens[2].integerValue == -1);
        CHECK(tokens[2].location == SourceLocation{1, 5});
    }
    SECTION("x.-1.5 with no space is Identifier, Dot, negative Float") {
        const std::vector<Token> tokens = lineTokens("x.-1.5\n");
        const Kinds expected = {TokenKind::Identifier, TokenKind::Dot,
                                TokenKind::FloatLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[2].text == "-1.5");
        CHECK(tokens[2].location == SourceLocation{1, 3});
    }
    SECTION("1 . -2 is Integer, Dot, negative Integer") {
        const std::vector<Token> tokens = lineTokens("return 1 . -2\n");
        const Kinds expected = {TokenKind::KeywordReturn, TokenKind::IntegerLiteral,
                                TokenKind::Dot, TokenKind::IntegerLiteral};
        CHECK(kindsOf(tokens) == expected);
        REQUIRE(tokens.size() == expected.size());
        CHECK(tokens[3].integerValue == -2);
        CHECK(tokens[3].location == SourceLocation{1, 12});
    }
    SECTION("1.-2 is the Float fraction-digit error, as 1.x is") {
        checkLexicalFailure("return 1.-2\n", SourceLocation{1, 8}, kNeedsFractionDigit);
        checkLexicalFailure("return 1.x\n", SourceLocation{1, 8}, kNeedsFractionDigit);
    }
    SECTION(".5 and 1 .5 start with or contain a Dot") {
        CHECK(kindsOf(lineTokens("return .5\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::Dot, TokenKind::IntegerLiteral});
        CHECK(kindsOf(lineTokens("return 1 .5\n")) ==
              Kinds{TokenKind::KeywordReturn, TokenKind::IntegerLiteral, TokenKind::Dot,
                    TokenKind::IntegerLiteral});
    }
}

TEST_CASE("T5-LEX-3 . as the last input byte on exact-size storage") {
    SECTION("with no final newline") {
        withExactStorage("function main():\n    return a .", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t op = requireValue(indexOf(tokens, TokenKind::Dot));
            CHECK(tokens[op].location == SourceLocation{2, 14});
            CHECK(tokens[op].text == ".");
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
    SECTION("with a final newline") {
        withExactStorage("function main():\n    return a .\n", [](std::string_view source) {
            const std::vector<Token> tokens = lexSource(source);
            const std::size_t op = requireValue(indexOf(tokens, TokenKind::Dot));
            CHECK(tokens[op].location == SourceLocation{2, 14});
            REQUIRE(op + 1 < tokens.size());
            CHECK(tokens[op + 1].kind == TokenKind::Newline);
            CHECK(tokens.back().kind == TokenKind::EndOfInput);
        });
    }
}

} // namespace philios::test
