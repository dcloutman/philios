// Unit tests for src/common/errors.hpp (plan 0001 §4; T-SEC-7, task 2).
//
// Plan 0003 task 9 (§5.4): the RuntimeErrorKind values AssignmentType, OperandType,
// ConstantReassignment, and ConstantNullWrite.
//
// Plan 0004 task 6 (section 5.4): the RuntimeErrorKind value IntegerRange.
//
// Plan 0004 task 8 (section 5.4): the RuntimeErrorKind value NonFiniteResult.
//
// Plan 0004 task 12 (section 5.4): the RuntimeErrorKind value DivisionByZero.
//
// Plan 0005 task 2 (section 5.4): the RuntimeErrorKind value ConditionType.
//
// Plan 0005 task 9 (section 5.4): the RuntimeErrorKind value CastType.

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

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 6 (section 5.4, CH8; P1-T8): the new RuntimeErrorKind IntegerRange. Its message,
// `result out of Integer range`, is given by the evaluator that raises it; the message,
// location, and kind of an IntegerRange raised by a script are checked in evaluate_test.cpp.
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0004 IntegerRange is a runtime error kind distinct from every other kind") {
    const std::vector<RuntimeErrorKind> otherKinds{
        RuntimeErrorKind::UndefinedIdentifier,  RuntimeErrorKind::NotCallable,
        RuntimeErrorKind::ArgumentCount,        RuntimeErrorKind::ArgumentType,
        RuntimeErrorKind::ReturnType,           RuntimeErrorKind::MissingReturn,
        RuntimeErrorKind::CallDepthExceeded,    RuntimeErrorKind::EvaluationDepthExceeded,
        RuntimeErrorKind::OutputWrite,          RuntimeErrorKind::AssignmentType,
        RuntimeErrorKind::OperandType,          RuntimeErrorKind::ConstantReassignment,
        RuntimeErrorKind::ConstantNullWrite};
    for (const RuntimeErrorKind other : otherKinds) {
        CHECK(RuntimeErrorKind::IntegerRange != other);
    }
}

TEST_CASE("Plan 0004 IntegerRange is a located runtime diagnostic that keeps its message") {
    const RuntimeError error(RuntimeErrorKind::IntegerRange, SourceLocation{2, 12},
                             "result out of Integer range");
    CHECK(error.kind() == RuntimeErrorKind::IntegerRange);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{2, 12});
    CHECK(formatDiagnostic(error) ==
          "main.phil:2:12: runtime error: result out of Integer range");

    // A copy keeps the kind (CERT ERR60: copying never throws).
    const RuntimeError copy = error;
    CHECK(copy.kind() == RuntimeErrorKind::IntegerRange);
    CHECK(copy.location() == SourceLocation{2, 12});
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 8 (sections 4.6, 5.4, CH8; P1-T8): the new RuntimeErrorKind NonFiniteResult.
// Its message, `result is not a finite number`, is given by the evaluator that raises it; the
// message, location, and kind of a NonFiniteResult raised by a script are checked in
// evaluate_test.cpp.
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0004 NonFiniteResult is a runtime error kind distinct from every other kind") {
    const std::vector<RuntimeErrorKind> otherKinds{
        RuntimeErrorKind::UndefinedIdentifier,  RuntimeErrorKind::NotCallable,
        RuntimeErrorKind::ArgumentCount,        RuntimeErrorKind::ArgumentType,
        RuntimeErrorKind::ReturnType,           RuntimeErrorKind::MissingReturn,
        RuntimeErrorKind::CallDepthExceeded,    RuntimeErrorKind::EvaluationDepthExceeded,
        RuntimeErrorKind::OutputWrite,          RuntimeErrorKind::AssignmentType,
        RuntimeErrorKind::OperandType,          RuntimeErrorKind::ConstantReassignment,
        RuntimeErrorKind::ConstantNullWrite,    RuntimeErrorKind::IntegerRange};
    for (const RuntimeErrorKind other : otherKinds) {
        CHECK(RuntimeErrorKind::NonFiniteResult != other);
    }
}

TEST_CASE("Plan 0004 NonFiniteResult is a located runtime diagnostic that keeps its message") {
    const RuntimeError error(RuntimeErrorKind::NonFiniteResult, SourceLocation{2, 12},
                             "result is not a finite number");
    CHECK(error.kind() == RuntimeErrorKind::NonFiniteResult);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{2, 12});
    CHECK(formatDiagnostic(error) ==
          "main.phil:2:12: runtime error: result is not a finite number");

    // A copy keeps the kind (CERT ERR60: copying never throws).
    const RuntimeError copy = error;
    CHECK(copy.kind() == RuntimeErrorKind::NonFiniteResult);
    CHECK(copy.location() == SourceLocation{2, 12});
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 12 (section 5.4, P2-T6): the new RuntimeErrorKind DivisionByZero. Its message,
// `division by zero`, is given by the evaluator that raises it; the message, location, and kind
// of a DivisionByZero raised by a script are checked in evaluate_test.cpp.
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0004 DivisionByZero is a runtime error kind distinct from every other kind") {
    const std::vector<RuntimeErrorKind> otherKinds{
        RuntimeErrorKind::UndefinedIdentifier,  RuntimeErrorKind::NotCallable,
        RuntimeErrorKind::ArgumentCount,        RuntimeErrorKind::ArgumentType,
        RuntimeErrorKind::ReturnType,           RuntimeErrorKind::MissingReturn,
        RuntimeErrorKind::CallDepthExceeded,    RuntimeErrorKind::EvaluationDepthExceeded,
        RuntimeErrorKind::OutputWrite,          RuntimeErrorKind::AssignmentType,
        RuntimeErrorKind::OperandType,          RuntimeErrorKind::ConstantReassignment,
        RuntimeErrorKind::ConstantNullWrite,    RuntimeErrorKind::IntegerRange,
        RuntimeErrorKind::NonFiniteResult};
    for (const RuntimeErrorKind other : otherKinds) {
        CHECK(RuntimeErrorKind::DivisionByZero != other);
    }
}

TEST_CASE("Plan 0004 DivisionByZero is a located runtime diagnostic that keeps its message") {
    const RuntimeError error(RuntimeErrorKind::DivisionByZero, SourceLocation{2, 14},
                             "division by zero");
    CHECK(error.kind() == RuntimeErrorKind::DivisionByZero);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{2, 14});
    CHECK(formatDiagnostic(error) == "main.phil:2:14: runtime error: division by zero");

    // A copy keeps the kind (CERT ERR60: copying never throws).
    const RuntimeError copy = error;
    CHECK(copy.kind() == RuntimeErrorKind::DivisionByZero);
    CHECK(copy.location() == SourceLocation{2, 14});
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 2 (sections 3 CH5, 5.0 M12, 5.4): the new RuntimeErrorKind ConditionType. Its
// message, `condition must be Boolean`, is given by the evaluator that raises it at the
// condition's first byte; the message, location, and kind of a ConditionType raised on an
// unvalidated AST are checked in evaluate_test.cpp by the tasks that add conditions.
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0005 ConditionType is a runtime error kind distinct from every other kind") {
    const std::vector<RuntimeErrorKind> otherKinds{
        RuntimeErrorKind::UndefinedIdentifier,  RuntimeErrorKind::NotCallable,
        RuntimeErrorKind::ArgumentCount,        RuntimeErrorKind::ArgumentType,
        RuntimeErrorKind::ReturnType,           RuntimeErrorKind::MissingReturn,
        RuntimeErrorKind::CallDepthExceeded,    RuntimeErrorKind::EvaluationDepthExceeded,
        RuntimeErrorKind::OutputWrite,          RuntimeErrorKind::AssignmentType,
        RuntimeErrorKind::OperandType,          RuntimeErrorKind::ConstantReassignment,
        RuntimeErrorKind::ConstantNullWrite,    RuntimeErrorKind::IntegerRange,
        RuntimeErrorKind::NonFiniteResult,      RuntimeErrorKind::DivisionByZero};
    for (const RuntimeErrorKind other : otherKinds) {
        CHECK(RuntimeErrorKind::ConditionType != other);
    }
}

TEST_CASE("Plan 0005 ConditionType is a located runtime diagnostic that keeps its message") {
    const RuntimeError error(RuntimeErrorKind::ConditionType, SourceLocation{2, 8},
                             "condition must be Boolean");
    CHECK(error.kind() == RuntimeErrorKind::ConditionType);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{2, 8});
    CHECK(std::string_view(error.what()) == "condition must be Boolean");
    CHECK(formatDiagnostic(error) == "main.phil:2:8: runtime error: condition must be Boolean");

    // A copy keeps the kind, location, and message (CERT ERR60: copying never throws).
    const RuntimeError copy = error;
    CHECK(copy.kind() == RuntimeErrorKind::ConditionType);
    CHECK(copy.location() == SourceLocation{2, 8});
    CHECK(std::string_view(copy.what()) == "condition must be Boolean");
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 9 (sections 3 CH5, 5.0 M13, 5.4): the new RuntimeErrorKind CastType. Its
// message, `value cannot be cast to <T>` with `<T>` the cast type's spelling, is given by the
// evaluator that raises it at the cast operand's first byte; the message, location, and kind of
// a CastType raised by a script are checked in evaluate_test.cpp by the task that adds casts.
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0005 CastType is a runtime error kind distinct from every other kind") {
    const std::vector<RuntimeErrorKind> otherKinds{
        RuntimeErrorKind::UndefinedIdentifier,  RuntimeErrorKind::NotCallable,
        RuntimeErrorKind::ArgumentCount,        RuntimeErrorKind::ArgumentType,
        RuntimeErrorKind::ReturnType,           RuntimeErrorKind::MissingReturn,
        RuntimeErrorKind::CallDepthExceeded,    RuntimeErrorKind::EvaluationDepthExceeded,
        RuntimeErrorKind::OutputWrite,          RuntimeErrorKind::AssignmentType,
        RuntimeErrorKind::OperandType,          RuntimeErrorKind::ConstantReassignment,
        RuntimeErrorKind::ConstantNullWrite,    RuntimeErrorKind::IntegerRange,
        RuntimeErrorKind::NonFiniteResult,      RuntimeErrorKind::DivisionByZero,
        RuntimeErrorKind::ConditionType};
    for (const RuntimeErrorKind other : otherKinds) {
        CHECK(RuntimeErrorKind::CastType != other);
    }
}

TEST_CASE("Plan 0005 CastType is a located runtime diagnostic that keeps its message") {
    const RuntimeError error(RuntimeErrorKind::CastType, SourceLocation{2, 22},
                             "value cannot be cast to Integer");
    CHECK(error.kind() == RuntimeErrorKind::CastType);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{2, 22});
    CHECK(std::string_view(error.what()) == "value cannot be cast to Integer");
    CHECK(formatDiagnostic(error) ==
          "main.phil:2:22: runtime error: value cannot be cast to Integer");

    // A copy keeps the kind, location, and message (CERT ERR60: copying never throws).
    const RuntimeError copy = error;
    CHECK(copy.kind() == RuntimeErrorKind::CastType);
    CHECK(copy.location() == SourceLocation{2, 22});
    CHECK(std::string_view(copy.what()) == "value cannot be cast to Integer");
}

} // namespace philios::test
