#pragma once

/// @file
/// @brief Whole-file declaration validation (plan 0001 §3.5, D12, D13, D15, D25, D26, D29, D31a;
///        plan 0002 §3.4, §3.5, D23, D29).

#include "frontend/ast/ast.hpp"

namespace philios {

/// @brief Checks every §3.5 rule in every function, including functions that are never called.
///
/// Runs after parsing and before anything executes. Identifies nodes with `kind()` and a
/// `static_cast` to the matching `final` class; its `switch` over NodeKind handles every
/// enumerator explicitly and has no casting `default` (§3.9). Recursion is bounded by the parser
/// nesting limit. Runs no Philios code.
///
/// Plan 0002 §3.4 rules on DeclaredType: `main`'s annotation is omitted or exactly `Integer`
/// (non-nullable); any other annotation, including `?Integer`, `Object`, and `?Object`, is a
/// declaration error at the `main` name (D23). A bare `return` is accepted in `null` functions
/// and in `?T` functions (D29); in `main` and in `Integer`, `String`, `Function`, and `Object`
/// functions it is a declaration error at the `return`. A statement after any `return`, bare or
/// not, is a declaration error at that statement.
///
/// Plan 0002 §3.5, §3.8: an `echo` or `typeof` pseudo-call (EchoCall, TypeofCall), as an
/// expression or wrapped in an ExprStmt, is handled explicitly by validating its single argument
/// like any expression, so `typeof(main)` and `typeof(nope)` are declaration errors at `main` and
/// `nope`.
///
/// Plan 0003 §4.10, §4.14.1 (AD1): static types are computed inside `validator.cpp` and used only
/// during this call. The validator returns no artifact, writes no side table, and writes nothing
/// into the AST.
///
/// Plan 0004 section 4.3 (P1-T7): a `Float` literal (FloatLiteral) has the static type `Float`,
/// in function bodies and in module-level initializers, so `let i: Integer = 1.0` is `type
/// mismatch` at the literal and `!-1.5` is `operand of ! must be Boolean` at the literal.
///
/// Plan 0004 sections 4.7.1, 5.3 (P1-T7): a numeric pseudo-call (NumericCall), as an expression
/// or wrapped in an ExprStmt, has a static type fixed by its NumericFunction (`Integer` for
/// `round` and `round_banker`; `Float` for `round_float` and `round_float_banker`, task 8).
/// Names inside its arguments are resolved with the existing
/// declaration errors (undefined name, use of `main`, use before declaration, bare symbol), and
/// the argument types are left to runtime (DQ-5 b), so `round(1)` validates. In a module-level
/// initializer a numeric pseudo-call is `not allowed in a module-level initializer` at the
/// keyword (DQ-5 a).
///
/// Arithmetic operators (`+`, `-`, `*`, `/`, `%`, `**`) check each operand's static type in
/// source order, left operand first: `+`, `-`, `*`, `/`, and `**` accept `Integer` and `Float`,
/// and `%` accepts only `Integer`. A disjoint, nullable, or bare-symbol operand is a declaration
/// error at the operand's first byte (`operand of <op> must be Integer or Float`, or `operand of %
/// must be Integer`); a dynamic or wider non-nullable operand is left to runtime. The result's
/// static type is `Float` for `/`, `Integer` for `%`, and for `+`, `-`, `*` `Integer` when both
/// operands are `Integer`, `Float` when either is `Float`, and otherwise an internal *Integer or
/// Float* type that is valid against `Object` and `?Object`, checked at runtime against
/// `Integer`, `?Integer`, `Float`, and `?Float`, and a `type mismatch` against every other type.
/// For `**` it is `Float` when either operand is `Float` and otherwise *Integer or Float*.
/// Arithmetic is allowed in module-level initializers.
///
/// Unary minus accepts the same operands as binary `-`: a disjoint, nullable, or bare-symbol
/// operand is a declaration error at the operand's first byte with the message `operand of
/// unary - must be Integer or Float`, and a dynamic or wider non-nullable operand is left to
/// runtime. Its static type is `Integer` for an `Integer` operand, `Float` for a `Float`
/// operand, and *Integer or Float* otherwise. As the operand of `!`, a unary minus is `operand
/// of ! must be Boolean` at its `-`. Unary minus is allowed in module-level initializers.
///
/// @param program The parsed program; borrowed for the duration of the call. Must contain only
///        parser-produced nodes (never test-only ASTNode subclasses).
/// @throws DeclarationError for the first violation, at the location given by §4 (line 1,
///         column 1 when `main` is absent). InternalError for an unhandled NodeKind or a malformed
///         AST. std::bad_alloc on exhaustion.
void validateProgram(const Program& program);

} // namespace philios
