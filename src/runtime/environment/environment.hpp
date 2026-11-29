#pragma once

/// @file
/// @brief Lexical environments (plan 0001 §3.6, §3.7, §3.9, D3, D15, D38).
///
/// No global environment or fallback namespace exists (AGENTS.md Core Architectural Constraint 1):
/// a lookup that reaches the end of the `enclosingScope` chain fails.

#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "runtime/object_model/object.hpp"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace philios {

/// @brief What declared a binding (plan 0003 §4.13, §4.14.3).
enum class BindingKind {
    Function,  ///< A module function, bound by the two-argument define.
    Parameter, ///< A function parameter, bound by callFunction (assignable, DA2).
    Variable,  ///< A `let` variable.
    Constant,  ///< A `const` constant; `null` means unassigned (D8).
    Symbol,    ///< A `symbol` declaration (never assignable, D14).
};

/// @brief A binding's kind and declared type, copied out of the table (plan 0003 §4.14.3).
///
/// A plain aggregate; it owns nothing and refers to nothing in the table or the AST.
struct BindingInfo {
    BindingKind kind;                         ///< What declared the binding.
    std::optional<DeclaredType> declaredType; ///< No value for BindingKind::Function.
};

/// @brief A table of name bindings plus an owning link to the enclosing scope.
///
/// In this plan there are two levels: the module environment (no enclosing scope; binds functions)
/// and a fresh call environment per call (binds parameters; enclosing scope is the callee's
/// `closureEnv`). Lookups consult this table first, then each enclosing scope (D38).
///
/// Binding record (plan 0003 §4.13, §4.14.3): each name maps to its value, its BindingKind, and
/// its declared type, all stored by value (no declared type for BindingKind::Function). No AST
/// pointer is stored. Plan 0003 also binds module-level constants and symbols in the module
/// environment, and `let` variables, constants, and symbols in the call environment.
///
/// Ownership: owns its bound values and its enclosing scope (strong `std::shared_ptr`). Not
/// copyable or movable.
///
/// Reentrancy: lookup returns an owning copy; no reference, pointer, iterator, or view into the
/// table is exposed.
class Environment final {
public:
    /// @param enclosingScope The enclosing environment, or null for a module environment.
    /// @throws Nothing.
    explicit Environment(std::shared_ptr<Environment> enclosingScope) noexcept;

    /// @brief Releases the `enclosingScope` chain in a loop, never recursing once per link.
    /// @throws Nothing; allocates nothing.
    ~Environment();

    Environment(const Environment&) = delete;
    Environment& operator=(const Environment&) = delete;
    Environment(Environment&&) = delete;
    Environment& operator=(Environment&&) = delete;

    /// @brief Binds @p name to @p value in this environment.
    /// @param name Copied into the table.
    /// @param value Ownership is shared.
    /// @pre @p value is non-null and @p name is not already bound in this environment
    ///      (validation guarantees unique names, D15).
    /// @post lookup(@p name) on this environment returns @p value.
    /// @post bindingInfo(@p name) on this environment returns BindingKind::Function with no
    ///       declared type (plan 0003 §4.14.3).
    /// @throws InternalError if a precondition is violated. std::bad_alloc on exhaustion (strong
    ///         guarantee).
    void define(std::string_view name, std::shared_ptr<Object> value);

    /// @brief Binds @p name to @p value with its kind and declared type (plan 0003 §4.14.3).
    ///
    /// Binds parameters (callFunction, BindingKind::Parameter with the parameter's type, DA2),
    /// `let` variables (Variable), constants (Constant), and symbols (Symbol, with
    /// `DeclaredType{TypeName::Symbol, false}`).
    /// @param name Copied into the table.
    /// @param value Ownership is shared. For an unassigned constant, the context's NullObject.
    /// @param kind What declared the binding; any enumerator except BindingKind::Function is
    ///        expected (module functions use the two-argument define).
    /// @param declaredType Copied into the table.
    /// @pre @p value is non-null and @p name is not already bound in this environment (same
    ///      preconditions as the two-argument define).
    /// @post lookup(@p name) on this environment returns @p value, and bindingInfo(@p name)
    ///       returns @p kind and @p declaredType.
    /// @throws InternalError if a precondition is violated. std::bad_alloc on exhaustion (strong
    ///         guarantee).
    void define(std::string_view name, std::shared_ptr<Object> value, BindingKind kind,
                DeclaredType declaredType);

    /// @brief Resolves @p name's binding record in this environment, then in each enclosing
    ///        scope, like lookup (plan 0003 §4.14.3).
    /// @return A copy of the binding's kind and declared type, or no value if no environment in
    ///         the chain binds @p name. No reference into the table escapes.
    /// @throws Nothing in practice (no allocation). Not declared `noexcept` for the same reason
    ///         as lookup.
    [[nodiscard]] std::optional<BindingInfo> bindingInfo(std::string_view name) const;

    /// @brief Stores @p value in the binding that bindingInfo(@p name) would find: plan 0003
    ///        §4.8 step 4, including the store-time constant re-check (§6.3).
    ///
    /// Never calls script code. The caller (`AssignStmt::evaluate`) has already performed §4.8
    /// steps 1 to 3, including the declared-type check; this function does not repeat it.
    /// @param name The assignment target.
    /// @param value Ownership is shared.
    /// @param targetLocation Location of the assignment target, used for ConstantReassignment.
    /// @pre @p value is non-null.
    /// @post On success, lookup(@p name) returns @p value. On any exception, no binding changed
    ///       (strong guarantee).
    /// @throws RuntimeError of kind ConstantReassignment at @p targetLocation if the binding is
    ///         a BindingKind::Constant whose current value is not `null`. InternalError if @p name
    ///         is unbound, its binding is a BindingKind::Function or BindingKind::Symbol, or
    ///         @p value is null.
    void assign(std::string_view name, std::shared_ptr<Object> value,
                SourceLocation targetLocation);

    /// @brief Resolves @p name in this environment, then in each enclosing scope.
    /// @return An owning copy of the bound value (never a null pointer), or no value if no
    ///         environment in the chain binds @p name. The caller decides how to report absence.
    /// @throws Nothing in practice (no allocation; copying a `std::shared_ptr` does not throw).
    ///         Not declared `noexcept` because the standard map lookup is not specified as
    ///         `noexcept`.
    [[nodiscard]] std::optional<std::shared_ptr<Object>> lookup(std::string_view name) const;

    /// @brief The enclosing scope, or null for a module environment.
    /// @throws Nothing.
    [[nodiscard]] const std::shared_ptr<Environment>& enclosingScope() const noexcept;

    /// @brief Removes every binding by swapping the table with an empty local and destroying the
    ///        local, so no entry is destroyed while the table is being modified.
    ///
    /// Used by Module teardown to break the module env -> Function -> module env cycle (D3).
    /// Safe to call repeatedly.
    /// @post This environment binds nothing.
    /// @throws Nothing; allocates nothing.
    void releaseBindings() noexcept;

private:
    struct BindingRecord {
        std::shared_ptr<Object> value;
        BindingKind kind;
        std::optional<DeclaredType> declaredType;
    };

    std::shared_ptr<Environment> enclosingScope_;
    std::map<std::string, BindingRecord, std::less<>> bindings_;
};

} // namespace philios
