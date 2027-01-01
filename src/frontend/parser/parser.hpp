#pragma once

/// @file
/// @brief Recursive-descent parser for the §3.4 grammar (plan 0001 §3.4, D7, D11, D27).
///
/// Dependency rule (§7.1): includes nothing from `src/runtime/` or `src/analysis/`. The parser runs
/// no Philios code and does not take the execution context; it receives the nesting limit as a
/// value (`ExecutionContext::kMaxParseNesting`, passed by Module::load or the interim pipeline).

#include "frontend/ast/ast.hpp"
#include "frontend/lexer/token.hpp"

#include <cstddef>
#include <span>

namespace philios {

/// @brief Builds a Program from a token stream.
///
/// Ownership: borrows the tokens; they must outlive the Parser. The produced AST copies owned
/// values (string literal bytes and names) and keeps no view into the source buffer that the
/// tokens refer to: only the tokens view it, so that buffer must outlive the tokens but not the
/// AST (plan 0003 §4.14.2, "Name storage").
///
/// Not copyable or movable.
class Parser final {
public:
    /// @param tokens The complete token stream from Lexer::tokenize (ends with EndOfInput).
    /// @param maxNesting The nesting limit (§3.4): one counter for blocks, call argument lists, and
    ///        pseudo-call argument lists (plan 0002 §3.3); a function body is level 1; reaching
    ///        level `maxNesting + 1` is a syntax error at the token that would open it, reported
    ///        before recursing. Plan 0003 §6.1 (DA7): expression operators count on the same
    ///        counter; `!` adds one level for its operand and each `==`/`!=` in a chain adds one
    ///        level; a module-level initializer starts at level 0; level `maxNesting + 1` is a
    ///        syntax error at the `!`, `==`, or `!=` token that would open it. Plan 0004 sections
    ///        4.8.7 and 4.8.8 (task 11): each grouping `(` also opens one level on the same
    ///        counter, and @p maxNesting is also the expression tree-height bound: the block
    ///        level of the statement holding an expression (function body 1, module-level
    ///        initializer 0) plus the expression's height may not exceed it.
    /// @throws Nothing.
    Parser(std::span<const Token> tokens, std::size_t maxNesting) noexcept;

    Parser(const Parser&) = delete;
    Parser& operator=(const Parser&) = delete;
    Parser(Parser&&) = delete;
    Parser& operator=(Parser&&) = delete;
    ~Parser() = default;

    /// @brief Parses the whole program.
    ///
    /// Type annotations follow plan 0002 §3.3: `typeName := baseType | '?' nullableBase`, giving
    /// one of the nine declarable DeclaredType values (never `nullable` with `TypeName::Null`).
    /// Plan 0003 §4.3 adds `Boolean`, `Symbol`, `?Boolean`, and `?Symbol` (thirteen in total).
    /// Plan 0004 section 4.3 adds `Float` and `?Float` (fifteen in total; CH1).
    /// @pre Called at most once per Parser.
    /// @return The module items (plan 0003 §4.4, §4.14.2: FunctionDecl, ConstDecl, and
    ///         SymbolDecl, each created with `std::make_shared<const …>`) in source order; every
    ///         item is non-null. Ownership passes to the caller.
    /// @throws SyntaxError for the first grammar violation (including an empty block, a
    ///         module-level statement, a nested function, `f()()`, a trailing comma, an unexpected
    ///         indent, a reserved word in an IDENT position, and the nesting limit), at the
    ///         location given by §4. In a type position (plan 0002 §3.3): a `?` not immediately
    ///         followed, on the same line one column later, by the next token is an error at the
    ///         `?` (D25); a token after an adjacent `?` that is not in `nullableBase` (`null`,
    ///         `?`, `)`, a non-declarable word) is an error at that token (D10); and
    ///         `ImmutableObject`, `NullObject`, or `UnsignedInteger` is an error at the
    ///         word (D11; plan 0004 D2; `Float` is declarable from plan 0004 section 4.3).
    ///         Pseudo-calls (plan 0002 §3.3), parsed into EchoCall and TypeofCall as
    ///         expressions and, wrapped in ExprStmt, as statements: `echo` or `typeof` not followed
    ///         by `(` is an error at the word (D8, D20); a pseudo-call with zero or more than one
    ///         argument is an error at the keyword, reported after its argument list is parsed
    ///         (D17); an integer literal (positive or negative) or `null` literal argument of
    ///         `echo` is an error at the argument's first byte (D16). Plan 0003 §5.2 (grammar
    ///         §4.4): `let` at module level is an error at `let`; any other module-level token
    ///         that does not start `function`, `const`, or `symbol` is an error at that token; a
    ///         reserved word where a function, parameter, `let`, `const`, or `symbol` name is
    ///         required is an error at the word; a missing `let`/`const` name, `:`, type, or
    ///         initializer expression after `=`, and a missing operand after `!`, `==`, or `!=`,
    ///         are errors at the token where the part is expected; `symbol` followed by anything
    ///         other than its name and a line end is an error at the unexpected token; an `=`
    ///         inside an expression or a second `=` is an error at that `=`; an identifier at
    ///         statement start followed by a token other than `(` or `=` is an error at that
    ///         token, with the message `expected let or const before declaration` when that token
    ///         is a `:` that does not end the line;
    ///         a statement starting with `!`, `true`, `false`, or a literal is an error at
    ///         that token; `!` directly followed by `!` is an error at the second `!` with the
    ///         message `repeated ! is not allowed` (DA5); the nesting limit for operators is as
    ///         for @p maxNesting; `?Boolean` and `?Symbol` are nullable bases like `?Integer`;
    ///         and `echo(true)` or `echo(false)` is an error at the argument's first byte
    ///         (§4.11.5). Plan 0004 section 4.4: a `Float` literal is a `primary` (a
    ///         FloatLiteral node); `echo` with a `Float` literal argument, positive or negative,
    ///         is an error at the argument's first byte (CH7, DQ-5 c). Plan 0004 section 4.7.1
    ///         (P1-T3): `round(...)` and `round_banker(...)` parse to NumericCall nodes located
    ///         at the keyword, as expressions and, wrapped in ExprStmt, as statements; either
    ///         word not followed by `(`, or with other than exactly one argument, is an error at
    ///         the word, as for `echo` and `typeof`; the argument list is one nesting level.
    ///         Plan 0004 task 8: `round_float(...)` and `round_float_banker(...)` parse the
    ///         same way with one or two arguments (the second is `precision`).
    ///         Plan 0004 task 11 (sections 4.8.7, 4.8.8, 5.2; DQ-8, DQ-15, DQ-16): a `(` where
    ///         an operand is expected that does not directly follow an identifier or a
    ///         pseudo-function keyword opens a group, `'(' expression ')'`, which yields the
    ///         inner expression's node (no AST node of its own), so the `echo` literal rule
    ///         sees through groups. Empty `()` is `invalid expression` at the `)`; a group
    ///         without its `)` is `expected ) after expression` at the token where the `)` is
    ///         expected (the newline, end of file, or `,`); an unmatched `)`, or a `(` after a
    ///         complete operand (`(f)(1)`), is an error at that token with the enclosing
    ///         rule's message; a statement that starts with a grouping `(` is
    ///         `invalid statement` at the `(`. The tree-height rule: a literal or name has
    ///         height 0; a `!`, `==`, or `!=` node, a call, a pseudo-call, and a group have
    ///         height 1 plus the largest height of their children; when block level plus
    ///         height would exceed the limit, the error is `nesting exceeds parser limit` at
    ///         the node's operator token, its `!`, its call or pseudo-call `(`, or the group's
    ///         `(`; for a chain whose left operand is already too tall, at the operator, before
    ///         its right operand is parsed.
    ///         The arithmetic operators `+`, `-`, `*`, `/`, and `%` form two left-associative
    ///         levels below `==` and `!=`, with `*`, `/`, and `%` binding tighter than `+` and
    ///         binary `-`; a `-` after a complete operand is binary subtraction. Each arithmetic
    ///         operator opens one nesting level at its token while its chain is open, and its
    ///         node takes part in the tree-height rule like `==`. An arithmetic operator with no
    ///         following operand is `invalid expression` at the token where the operand is
    ///         expected; a `+` where an operand is expected is `invalid expression` at the `+`;
    ///         a statement that starts with an arithmetic expression keeps the existing
    ///         statement errors.
    ///         `**` binds tighter than `!`, `*`, `/`, and `%` and is right-associative:
    ///         `2 ** 3 ** 2` is `2 ** (3 ** 2)` and `!a ** b` is `!(a ** b)`. Its right operand
    ///         can't start with `!` (`2 ** !b` is `invalid expression` at the `!`). Each `**`
    ///         opens one nesting level at its token while its chain is open, and its node takes
    ///         part in the tree-height rule. A negative literal token directly followed by `**`
    ///         (`-2 ** 2`, `x ** -2 ** 2`, `(-2 ** 2)`) is an error at the literal's `-` with
    ///         the message `negative literal cannot be the base of **; use parentheses, as in
    ///         (-2) ** 2`; `(-2) ** 2` is valid.
    ///         A `-` where an operand is expected is unary minus, a prefix operator at the level
    ///         of `!` (UnaryExpr `Negate`, located at the `-`): it binds tighter than `*`, `/`,
    ///         `%`, `+`, binary `-`, `==`, and `!=`, and in the exponent of `**` it applies to the
    ///         exponent (`2 ** -x` is `2 ** (-x)`). Spaces and comments may separate it from its
    ///         operand, including a numeric literal (`- 1`, `-/*c*/1`). A run of prefix operators
    ///         is read without one C++ frame per operator; each unary minus opens one nesting
    ///         level at its `-` and its node takes part in the tree-height rule, so the `-` that
    ///         would exceed the limit is `nesting exceeds parser limit` at that `-`. A unary
    ///         minus whose operand is a `primary` directly followed by `**` (`-x ** 2`,
    ///         `2 ** -x ** 2`) is an error at the last unary `-` before that `primary` with the
    ///         message `unary minus cannot be applied to the base of **; use parentheses, as in
    ///         -(x ** 2) or (-x) ** 2`, unless that `primary` is a negative literal, which keeps
    ///         the negative-literal message. A unary minus with no operand is `invalid
    ///         expression` at the token where the operand is expected. Two adjacent `-` (a
    ///         MinusMinus token) are an error at the token in every position, with the message
    ///         `-- is not an operator; put a space between the two - signs`. A statement that
    ///         starts with `-` keeps the existing statement error.
    ///         InternalError on a malformed token stream or a second call.
    ///         std::bad_alloc on exhaustion. On a throw no AST is returned.
    [[nodiscard]] Program parseProgram();

private:
    std::span<const Token> tokens_;
    std::size_t position_{0};
    std::size_t maxNesting_;
    std::size_t nesting_{0};
    bool consumed_{false};
};

} // namespace philios
