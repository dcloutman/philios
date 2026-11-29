// Unit tests for src/common/errors.hpp (plan 0001 §4; T-SEC-7, task 2).
//
// Plan 0003 task 9 (§5.4): the RuntimeErrorKind values AssignmentType, OperandType,
// ConstantReassignment, and ConstantNullWrite.

#include "common/errors.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace philios::test {
namespace {

[[nodiscard]] bool startsWith(std::string_view text, std::string_view prefix) {
    return text.substr(0, prefix.size()) == prefix;
}

[[nodiscard]] bool containsNoControlBytes(std::string_view text) {
    for (const char byte : text) {
        const auto value = static_cast<unsigned char>(byte);
        if (value < 0x20U || value == 0x7FU) {
            return false;
        }
    }
    return true;
}

} // namespace

TEST_CASE("T-SEC-7 escapeForDiagnostic escapes control characters, CR, and ESC sequences") {
    const std::string raw = std::string("a") + '\x01' + "b\rc" + '\x1b' + "[31md" + '\x7f' + "e" +
                            '\0' + "f\n";
    const std::string escaped = escapeForDiagnostic(raw);
    CHECK(containsNoControlBytes(escaped));
    CHECK(escaped.find('\x1b') == std::string::npos);
    CHECK(escaped.find('\r') == std::string::npos);
    CHECK(escaped.find('a') != std::string::npos);
    CHECK(escaped.find('f') != std::string::npos);
}

TEST_CASE("T-SEC-7 printable ASCII is unchanged by escaping") {
    CHECK(escapeForDiagnostic("plain text 123") == "plain text 123");
}

TEST_CASE("T-SEC-7 located diagnostics use the §4 format and escape the message") {
    const LexicalError error(SourceLocation{3, 7}, std::string("bad ") + '\x1b' + "[2J\rthing");
    const std::string line = formatDiagnostic(error);
    CHECK(startsWith(line, "main.phil:3:7: lexical error: "));
    CHECK(containsNoControlBytes(line));
}

TEST_CASE("§4 class names and located-diagnostic prefixes") {
    CHECK(errorClassName(ErrorClass::Lexical) == "lexical");
    CHECK(errorClassName(ErrorClass::Syntax) == "syntax");
    CHECK(errorClassName(ErrorClass::Declaration) == "declaration");
    CHECK(errorClassName(ErrorClass::Runtime) == "runtime");

    CHECK(startsWith(formatDiagnostic(SyntaxError(SourceLocation{1, 2}, "x")),
                     "main.phil:1:2: syntax error: "));
    CHECK(startsWith(formatDiagnostic(DeclarationError(SourceLocation{4, 18}, "x")),
                     "main.phil:4:18: declaration error: "));
    const RuntimeError runtime(RuntimeErrorKind::MissingReturn, SourceLocation{1, 10}, "x");
    CHECK(runtime.kind() == RuntimeErrorKind::MissingReturn);
    CHECK(startsWith(formatDiagnostic(runtime), "main.phil:1:10: runtime error: "));
}

TEST_CASE("§4 startup and internal diagnostic prefixes escape their text") {
    const std::string startup =
        formatDiagnostic(StartupError(std::string("no such file") + '\x1b' + "[0m"));
    CHECK(startsWith(startup, "philios: startup error: main.phil: "));
    CHECK(containsNoControlBytes(startup));

    const std::string internal = formatDiagnostic(InternalError(std::string("bug\r")));
    CHECK(startsWith(internal, "philios: internal error: "));
    CHECK(containsNoControlBytes(internal));
}

// ---------------------------------------------------------------------------------------------
// Plan 0003 task 9 (§5.4): the four new RuntimeErrorKind values. The plan gives no message text
// for them, so only the kind, class, location, and diagnostic prefix are checked.
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0003 §5.4 the four new runtime error kinds are distinct runtime errors") {
    const std::vector<RuntimeErrorKind> newKinds{
        RuntimeErrorKind::AssignmentType, RuntimeErrorKind::OperandType,
        RuntimeErrorKind::ConstantReassignment, RuntimeErrorKind::ConstantNullWrite};
    const std::vector<RuntimeErrorKind> existingKinds{
        RuntimeErrorKind::UndefinedIdentifier, RuntimeErrorKind::NotCallable,
        RuntimeErrorKind::ArgumentCount,       RuntimeErrorKind::ArgumentType,
        RuntimeErrorKind::ReturnType,          RuntimeErrorKind::MissingReturn,
        RuntimeErrorKind::CallDepthExceeded,   RuntimeErrorKind::EvaluationDepthExceeded,
        RuntimeErrorKind::OutputWrite};

    for (std::size_t index = 0; index < newKinds.size(); ++index) {
        const RuntimeErrorKind kind = newKinds[index];
        for (std::size_t other = index + 1; other < newKinds.size(); ++other) {
            CHECK(kind != newKinds[other]);
        }
        for (const RuntimeErrorKind existing : existingKinds) {
            CHECK(kind != existing);
        }
    }
}

TEST_CASE("Plan 0003 §5.4 each new runtime error kind is a located runtime diagnostic") {
    struct KindCase {
        RuntimeErrorKind kind;
        SourceLocation location;
        std::string_view prefix;
    };
    const std::vector<KindCase> cases{
        {RuntimeErrorKind::AssignmentType, SourceLocation{2, 22},
         "main.phil:2:22: runtime error: "},
        {RuntimeErrorKind::OperandType, SourceLocation{3, 13}, "main.phil:3:13: runtime error: "},
        {RuntimeErrorKind::ConstantReassignment, SourceLocation{4, 5},
         "main.phil:4:5: runtime error: "},
        {RuntimeErrorKind::ConstantNullWrite, SourceLocation{5, 9},
         "main.phil:5:9: runtime error: "},
    };

    for (const KindCase& kindCase : cases) {
        const RuntimeError error(kindCase.kind, kindCase.location, "x");
        CHECK(error.kind() == kindCase.kind);
        CHECK(error.errorClass() == ErrorClass::Runtime);
        CHECK(error.location() == kindCase.location);
        CHECK(startsWith(formatDiagnostic(error), kindCase.prefix));

        // A copy keeps the kind (CERT ERR60: copying never throws).
        const RuntimeError copy = error;
        CHECK(copy.kind() == kindCase.kind);
        CHECK(copy.location() == kindCase.location);
    }
}

} // namespace philios::test
