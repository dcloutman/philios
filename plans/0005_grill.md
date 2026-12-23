<!-- philios-doc: grill v1 -->
# Grill Record for Plan 0005

## Session 2026-12-13

### Decisions
| ID | Question | Decision | Rationale | Plan section affected |
|----|----------|----------|-----------|-----------------------|
| D1 | What condition types are valid for `if`/`elseif` and ternary conditions? | Boolean-only; all other runtime values raise a runtime type error. | Keeps control-flow truth semantics explicit and avoids implicit coercion ambiguity. | Conditionals; ternary description |
| D2 | Where is condition-type enforcement performed? | Both validation and runtime. | Catches statically known violations early while preserving safety for dynamic values. | Conditionals; validator/runtime behavior |
| D3 | Which static types are allowed in condition positions? | Only statically `Boolean`; all others (including `?Boolean` and `Object`) are declaration errors. | Maintains strict type guarantees and avoids nullable/object truthiness coercions. | Type checking rules for conditionals/while |
| D4 | How should ternary branch type compatibility be enforced? | Runtime-only compatibility check (Option C). | Preserves flexibility while deferring strict static branch compatibility rules. | Ternary typing |
| D5 | Should guidance on nested/branching ternaries be normative text? | Include exactly: “Branching ternaries are strongly discouraged!!!!!!” | Developer-specified wording to communicate style guidance. | Ternary documentation note |
| D6 | If ternary branches differ in type, what happens statically? | Allow silently; inferred static type is `Object`. | Matches runtime-first compatibility choice while keeping static typing sound. | Ternary type inference |
| D7 | Does ternary evaluation short-circuit? | Yes. | Required to match expected conditional expression behavior and side-effect safety. | Ternary evaluation semantics |
| D8 | What are ternary precedence/associativity rules? | Very low precedence and right-associative. | Aligns parsing expectations for chained/nested ternaries. | Expression grammar/precedence |
| D9 | Do suites create scopes? | Every suite (`if`/`elseif`/`else`/`while`/`bound`) creates a new block scope. | Ensures predictable variable lifetime and isolation. | Block/scope semantics |
| D10 | What condition rule applies to `while`? | Same Boolean-only rule as conditionals. | Consistency across all conditional control-flow forms. | While semantics |
| D11 | Which casts are valid? | Only `Integer -> String`, `Float -> String`, and `Integer -> Float`; all others are runtime type errors. | Minimal explicit conversion surface and predictable failures. | Casts |
| D12 | Are same-type casts permitted? | Yes, as no-ops. | Ergonomic and semantically harmless. | Casts |

### Open Decisions from AGENTS.md
| AGENTS.md entry | Decision, or "still open" | Requires an AGENTS.md update? |
|-----------------|---------------------------|-------------------------------|
| None directly implicated by Plan 0005 decisions | N/A | No |

### Contradictions Found
- Plan draft left multiple semantics implicit (condition typing, ternary typing/precedence, scope creation, cast failures). The developer resolved these explicitly in D1–D12.

### Open Questions
None.

### Deferred / Out of Scope
- Static compile-time branch compatibility rules stricter than D4/D6 are deferred (runtime compatibility chosen for this plan).

### Answered From the Repository
- Which semantic source has precedence when docs conflict: `AGENTS.md` says approved plans and current code define behavior; `docs/language_rules.md` is out of date. Source: `AGENTS.md` (Document Precedence).

### Recommended Changes for the plan-composer
- Update conditional sections to codify Boolean-only conditions, validation/runtime enforcement, and declaration-error behavior for non-Boolean static types (D1–D3, D10).
- Update ternary section with short-circuiting, very-low-precedence right-associative grammar, runtime compatibility behavior, static `Object` fallback for differing branches, and the exact discouragement sentence (D4–D8).
- Update scope section to state each control-flow/bound suite creates a new block scope (D9).
- Update casts section to enumerate exactly allowed cast pairs, no-op same-type casts, and runtime type errors for all other casts (D11–D12).
