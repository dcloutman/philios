# Review of Plan 0005

**Overall verdict:** Go

## Plan Review

### Round 1 (2026-12-13)

**Plan verdict:** No-go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| None (first primary review round) | N/A | `plans/0005_review.md` did not exist before this review. |

#### Findings
##### High: AGENTS.md open-decision dependency is not dispositioned per plan workflow requirements
- **Plan reference:** `§4.10`, `§4.17`, `§7 AGENTS.md Impact` (`Update task: none`)
- **Problem:** The plan resolves behavior covered by the `AGENTS.md` Open Decisions entry “Remaining numeric semantics ... conversions not defined by plan 0004” (new conversion and mixed-comparison semantics), but does not include an AGENTS update task and does not leave this as a blocking open question. Under the primary-review rubric’s Open Decisions check, this is incomplete.
- **Recommendation:** Add explicit disposition for this dependency in-plan: either (a) a developer-owned AGENTS update step outside execution-agent tasks, or (b) a blocking open question that records the developer-approved exception to the usual AGENTS update requirement.

##### Medium: Plan scope is very broad for one execution pass
- **Plan reference:** `§2.3 Parts of This Plan`, `§8 Implementation Tasks`
- **Problem:** The plan combines multiple major language features (control-flow suites/scopes, ternary, casts, new operators, lexer/parser/validator/runtime updates, docs, and full verification) in one plan, increasing execution risk and review surface.
- **Recommendation:** Consider splitting into at least two execution plans (for example: Part A/B vs Part C) or add explicit phase gates/checkpoints that constrain each execution round.

#### Open questions for the developer
- For the AGENTS Open Decisions dependency: do you want to record a formal exception (no AGENTS edit) as a blocking decision in this plan, or perform a developer-only AGENTS update outside agent tasks? This blocks Go under the Open Decisions rubric check.

#### Notes for the secondary reviewers
- Architecture: Please confirm the large combined scope is still practical without additional decomposition.
- Security: Please scrutinize numeric conversion/comparison edge-case handling claims in §6.3 under malformed/extreme values.

#### Areas reviewed
- Structure, developer intent vs grill record, spec precision, consistency with referenced docs/plans, AGENTS open-decision handling, errors/CLI behavior, security-section presence/specificity, scope/size, implementation tasks, acceptance/tests coverage, review-disposition handling, open questions.

### Round 2 (2026-12-13)

**Plan verdict:** No-go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| High: AGENTS.md open-decision dependency is not dispositioned per plan workflow requirements | Resolved | Revision 4 records developer exception OQ-20 in §4.1/§7/§10.0, updates §11 disposition, and ties it to AC-6 and §8. |
| Medium: Plan scope is very broad for one execution pass | Resolved | Revision 4 adds part checkpoints CP-A/CP-B/CP-C with strict pass gates (§2.3, §8, §9.0, AC-7), satisfying the phase-gate recommendation. |

#### Findings
##### High: AC-6 conflicts with required implementation-notes checkpoint recording
- **Plan reference:** `§8 Implementation Tasks` ("At CP-A, CP-B, and CP-C ... The result is recorded in the implementation notes for that part.") and `§9 General acceptance criteria` (`AC-6`)
- **Problem:** AC-6 forbids changing any file outside `src/`, `tests/`, `CMakeLists.txt`, and `docs/language-users/**` (`docs/index.md` optional), but §8 requires writing checkpoint results to implementation notes, which are plan artifacts outside that allowlist. This makes the plan internally inconsistent and not fully satisfiable as written.
- **Recommendation:** Amend AC-6 (or §8) to explicitly allow the expected implementation-notes artifact path(s), while still forbidding `AGENTS.md` edits.

#### Open questions for the developer
- None.

#### Notes for the secondary reviewers
- Architecture: None.
- Security: None.

#### Areas reviewed
- Confirmed plan identity/path: plan ID `0005`, plan file `plans/0005.md`, review file `plans/0005_review.md`, grill file `plans/0005_grill.md`.
- Structure and required sections; revision history and review disposition updates.
- Grill-decision coverage (D1–D12, OQ-1..OQ-21) and consistency checks against `AGENTS.md`, `plans/AGENTS.md`, `docs/language_rules.md`, `README.md`, and earlier plans (0001–0004).
- Specification precision/consistency, errors+CLI behavior, security/resource section presence, scope/tasks ordering, and acceptance-test mapping.

### Round 3 (2026-12-13)

**Plan verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| High (round 2): AC-6 conflicts with required implementation-notes checkpoint recording | Resolved | Revision 5 updates AC-6 to allow `plans/0005-<record>.md` records and explicitly names `plans/0005-implementation_notes.md` in §8 checkpoint step 3 and CP-A/B/C rows. |
| High (round 1): AGENTS.md open-decision dependency is not dispositioned per plan workflow requirements | Resolved | Already resolved in revision 4 via OQ-20 developer exception and §7/§11 updates; revision 5 keeps this intact. |
| Medium (round 1): Plan scope is very broad for one execution pass | Resolved | Already resolved in revision 4 by CP-A/CP-B/CP-C phase gates and part-bound task/test sequencing; revision 5 preserves this structure. |

#### Findings
No new Critical, High, Medium, or Low findings.

#### Open questions for the developer
- None.

#### Notes for the secondary reviewers
- Architecture: None.
- Security: None.

#### Areas reviewed
- Confirmed plan identity/path: plan ID `0005`, plan file `plans/0005.md`, review file `plans/0005_review.md`, grill file `plans/0005_grill.md`.
- Verified required sections, review-disposition updates, and revision-history updates for revision 5.
- Re-checked grill-decision coverage (D1–D12, OQ-1..OQ-21), consistency with `AGENTS.md`, `plans/AGENTS.md`, `docs/language_rules.md`, `README.md`, and dependencies 0001–0004.
- Re-checked implementation-task/file-scope consistency, errors/CLI definitions, security/resource section presence, acceptance criteria coverage, and open-questions status.

### Round 4 (2026-12-15)

**Plan verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| High (round 2): AC-6 conflicts with required implementation-notes checkpoint recording | Resolved | Revision 5 still keeps AC-6 and §8 consistent by allowing `plans/0005-<record>.md` records and naming `plans/0005-implementation_notes.md` for checkpoint results. |
| High (round 1): AGENTS.md open-decision dependency is not dispositioned per plan workflow requirements | Resolved | The developer exception OQ-20 remains explicitly recorded in §4.1/§7/§10 and dispositioned in §11. |
| Medium (round 1): Plan scope is very broad for one execution pass | Resolved | CP-A/CP-B/CP-C part gates, per-part tasking, and per-part test assignment remain in place (§2.3, §8, §9.0, AC-7). |

#### Findings
No new Critical, High, Medium, or Low findings.

#### Open questions for the developer
- None.

#### Notes for the secondary reviewers
- Architecture: None.
- Security: None.

#### Areas reviewed
- Confirmed plan identity/path: plan ID `0005`, plan file `plans/0005.md`; review path `plans/0005_review.md` and grill path `plans/0005_grill.md` match caller-provided paths exactly.
- Re-read required inputs: plan (including §11/§12), review history (all reviewer sections), grill record, `AGENTS.md`, `plans/AGENTS.md`, `docs/language_rules.md`, `README.md`, and dependent plans 0001–0004.
- Re-checked structure, grill-decision coverage, precision/consistency, open-decision handling, errors/CLI behavior, security/resource section presence, scope/tasks sizing and ordering, acceptance-test mapping (including malformed/boundary/deep cases), review-disposition completeness, and open-questions status.

### Round 5 (2026-12-23)

**Plan verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| Round 4 had no findings. | N/A | No prior open primary-review defect to re-verify in this round. |

#### Findings
No new Critical, High, Medium, or Low findings.

#### Open questions for the developer
- None.

#### Notes for the secondary reviewers
- Architecture: None.
- Security: None.

#### Areas reviewed
- Confirmed plan identity/path: plan ID `0005`; plan path `plans/0005.md`; review path `plans/0005_review.md`; grill path `plans/0005_grill.md` (all exact matches to caller-provided paths).
- Re-read required inputs: plan revision 6 (including §11 Review Disposition and §12 Revision History), the full review history, grill record, `AGENTS.md`, `plans/AGENTS.md`, `docs/language_rules.md`, `README.md`, and dependent plans 0001–0004.
- Re-checked structure, grill-decision fidelity, specification precision, cross-document consistency, Open Decisions handling, error/CLI definitions, security/resource section specificity, scope/task sizing and ordering, acceptance-test coverage (including malformed/boundary/deep and unwind cases), review-disposition completeness for latest reviewer rounds, and open-questions status.

## Architecture Review

### Round 1 (2026-12-13)

**Architecture verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| None (first architecture review round) | N/A | No earlier `## Architecture Review` rounds exist in this file. |

#### Findings
No new Critical, High, Medium, or Low architectural findings.

#### Open questions for the developer
- None.

#### Notes for the security reviewer
- None.

#### Areas reviewed
- Confirmed plan identity/path: plan ID `0005`, plan file `plans/0005.md`; resolved review path `plans/0005_review.md` and grill path `plans/0005_grill.md` match caller-provided paths exactly.
- Gate re-check before edit: latest `## Plan Review` round verdict is **Go** and overall verdict was `Pending architecture review`.
- Core architectural constraints from `AGENTS.md` and design-level style requirements from `.github/instructions/cpp-style-guide.instructions.md` (state isolation, module boundaries, object model, ownership, reentrancy, error model, no mutable static/global state).
- Component boundaries/dependencies and ownership/lifetime contracts in plan §4.4–§4.18, §6.2–§6.4, and §8, cross-checked against existing `src/frontend`, `src/analysis`, `src/runtime`, and `src/common` architecture.
- Reuse/DRY and layout/naming consistency against existing numeric/type-check/error infrastructure and prior architectural contracts from plans 0001–0004 (especially 0003 §4.14 and 0004 §4.11).
- Architectural completeness and execution-agent decisiveness (code placement, ownership, interfaces, error placement, and checkpointed part boundaries).

### Round 2 (2026-12-15)

**Architecture verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| Round 1 had no architectural findings. | N/A | No prior actionable architecture defect to re-verify. |

#### Findings
No new Critical, High, Medium, or Low architectural findings after full re-review.

#### Open questions for the developer
- None.

#### Notes for the security reviewer
- None.

#### Areas reviewed
- Confirmed plan identity/path and substitutions: plan ID `0005`; plan path `plans/0005.md`; review path `plans/0005_review.md`; grill path `plans/0005_grill.md` (all exact matches to caller-provided paths).
- Gate re-check immediately before this round: latest `## Plan Review` round verdict is **Go** and overall verdict at that point was `Pending architecture review`.
- Core architectural constraints against `AGENTS.md` and prior runtime architecture contracts (0001 §3.9, 0002 §3.8, 0003 §4.14, 0004 §4.11): object model lineage, no mutable global state, isolated module/environment model, completion-based control flow, iterative destruction, and runtime error handling.
- Open-decision impact and stability: plan 0005 §7 and §10.0 keep unresolved AGENTS open items unresolved (except explicitly settled numeric behaviors) and do not silently commit to unresolved evaluator-control-flow or recursion-limit changes.
- Component boundaries/dependencies and interface placement: lexer/parser changes (§4.2–§4.3), AST additions (§4.16), validator responsibilities (§4.4–§4.5, §4.9–§4.11, §4.17–§4.18), evaluator/runtime responsibilities (§4.5–§4.10, §4.16–§4.18), numeric helper placement (§4.16, T11/T11A), and error ownership (`src/common/errors`, §5.4).
- Ownership/lifetime and reentrancy: suite environments and scope release rules (§4.4, §4.7, §6.4), operand/value ownership across reentrant evaluation (§4.9, §4.10, §4.17, §4.18, §6.4), AST destruction requirements (§4.16, §6.1), and no new ownership cycle beyond existing module/function cycle handling.
- Reuse/DRY, style-guide conformance at design level, and binary footprint: reuse of existing `OperandType` and error pipeline (§4.16, §5.4), pure numeric helpers in `src/runtime/numeric` (§4.16, §6.3), no new third-party dependencies, and test-isolatable pure conversion/comparison helpers (T11/T11A, §9.7, §9.7A).
- Architectural completeness for execution agents: concrete file targets in §8 task table, phased checkpoints CP-A/CP-B/CP-C with compatibility constraints, and no blocking architectural ambiguities found.

### Round 3 (2026-12-23)

**Architecture verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| Round 2 had no architectural findings. | N/A | No prior actionable architecture defect to re-verify in this round. |

#### Findings
No new Critical, High, Medium, or Low architectural findings after re-review of revision 6.

#### Open questions for the developer
- None.

#### Notes for the security reviewer
- None.

#### Areas reviewed
- Confirmed plan identity/path: plan ID `0005`; plan path `plans/0005.md`; review path `plans/0005_review.md`; grill path `plans/0005_grill.md` (exact string substitution match to caller-provided paths).
- Gate re-check immediately before editing this round: latest `## Plan Review` round verdict is **Go** (round 5) and overall verdict at that point was `Pending architecture review`.
- Re-reviewed revision-6 architectural changes against prior security findings and plan disposition (§11, §12): iterative AST destruction contract and task/test integration (§4.16, §6.1, §8 T2/T2B/T2C, §9.2 T5-NEST-8/T5-NEST-9), Ctrl-C/default-OS behavior contract placement without new global state (§2.2, §4.7, §6.2, §6.4, §9.5 T5-WHILE-3), and mixed `Integer`/`Float` comparison helper contract centralization in runtime numeric code (§4.16, §6.3, §8 T11A, §9.7A T5-CMP-6).
- Core architectural constraints from `AGENTS.md` and prior plan contracts (0001–0004): isolated module/environment model, completion-based evaluator control flow, object-model lineage, no mutable global state, iterative destruction, and missing-identifier error ownership remain intact.
- Component boundaries, ownership/lifetimes, and reentrancy: frontend/parser/AST responsibilities (§4.2–§4.4, §4.14, §4.16), validator static checks (§4.5, §4.9–§4.11, §4.17–§4.18), evaluator/runtime checks and environment ownership (§4.4–§4.10, §6.4), and explicit pure-helper placement in `src/runtime/numeric` (§4.16, §6.3) are sufficiently specified for independent execution-agent implementation.
- Naming/layout/style-guide conformance and footprint/testability: `snake_case` `.hpp/.cpp` file targets in `src/` and `tests/` (§8), no new third-party dependencies, reuse of existing error and numeric infrastructure, and isolated unit-testable helper contracts remain architecture-sound.

## Security Review

### Round 1 (2026-12-13)

**Security verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| None (first security review round) | N/A | No earlier security-review rounds exist. |

#### Findings
No concrete Critical, High, Medium, or Low security findings.

#### Open security questions for the developer
- None.

#### Key assumptions
- The existing 2 MiB source limit, evaluation/call-depth controls, iterative environment
  destruction, and top-level exception boundary remain in force as the plan states.
- Runtime values and AST nodes retain the ownership and immutability contracts established by
  plans 0001–0004.

#### Areas reviewed
- Confirmed plan ID `0005` and plan path `plans/0005.md`; exact substitution also resolves
  `plans/0005_review.md` and `plans/0005_grill.md`, matching the caller-provided paths.
- Re-checked the gate immediately before editing: the latest architecture verdict is **Go** and
  the overall verdict was `Pending security review`.
- Reentrancy and evaluation order for conditions, suites, ternaries, casts, comparisons, and
  concatenation; owning locals cover values and block environments across script execution.
- Ownership, object and AST lifetime, iterative destruction, block-environment release, and
  return/error unwinding.
- Parser, evaluator, environment, and destruction depth; long `elseif` chains, prefix runs, loops, source-size bounds, allocation failure, and checked concatenation growth.
- Numeric conversion and comparison boundaries, including `INT64_MIN`/`INT64_MAX`, subnormal and extreme finite `double` formatting, checked `std::to_chars`, and range-safe exact mixed comparison.
- Malformed lexer/parser input and diagnostics; files and imports are unchanged.
- Exception handling, allocation/length failures, diagnostic safety, mutable global state, and single-threaded execution.
- Adversarial and boundary tests, warning and clang-tidy requirements, ASan/UBSan coverage, and the existing strict ISO C++20 build checks.

### Round 2 (2026-12-23)

**Security verdict:** No-go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| Round 1 reported no findings. | N/A | There is no earlier actionable security finding to disposition; this round is a new independent review. |

#### Findings
##### High: `detachChildren` alone does not make destruction iterative
- **Plan reference:** §4.16 says each new node “implements `detachChildren`, so destroying a deeply nested tree or a long `elseif` chain never recurses once per node”; T2, T2B, and T2C require the node classes and `detachChildren` but do not require their destructors to initiate the worklist protocol.
- **Rule:** C++ style guide, Ownership & Lifetime (“Destruction of linked structures ... must not recurse once per node”); AGENTS.md, Document Precedence (memory safety and no crashes are the first priority).
- **Security impact:** In the existing AST design, `detachChildren` is called by an already-running destruction worklist; it is not automatically invoked by the base destructor. If a new child-owning node uses an implicit/default destructor, its `unique_ptr` and vector children are destroyed normally and nested `IfStmt`, `WhileStmt`, `BoundStmt`, `ConditionalExpr`, or `CastExpr` trees recurse through native destructors. Deep accepted input, parser-error cleanup, or teardown under ASan or a constrained native stack can therefore terminate with stack exhaustion despite §6.1’s claim.
- **Recommendation:** Amend §4.16 and T2/T2B/T2C to require an explicit non-throwing destructor for every new child-owning node. Each destructor must move every child, including all condition/block pairs and the optional `else` block, into the existing intrusive worklist and destroy that worklist iteratively. Add direct-root destruction and parser-error cleanup tests for each new node shape, including the deepest accepted mixed tree and the longest accepted `elseif` list.

##### Medium: Infinite `while` loops have no cooperative interrupt contract
- **Plan reference:** §4.7 and §6.2 allow an infinite loop and state only that “Ctrl-C ends the process as today”; §6.4 says there is no new mutable global state.
- **Rule:** C++ style guide, Naming & Layout, signal exception (the sole interrupt flag is set by the handler and polled by the execution context); CERT MSC54.
- **Security impact:** `while` introduces the first deliberate indefinitely running evaluator path, but the plan neither installs the permitted signal flag nor requires polling it in the loop. Relying on default asynchronous process termination skips normal interpreter cleanup and does not implement the project’s cooperative cancellation design. A future or platform-specific signal setup can also leave a nonterminating script running because the evaluator has no cancellation point.
- **Recommendation:** Define the script-visible cancellation result, allow exactly the style-guide interrupt flag, and require the execution context to poll it at least before each condition/body iteration and to leave scopes valid during cancellation. Add a CLI test that interrupts a nonterminating loop and verifies bounded termination, the decided nonzero status/diagnostic, cleanup, and sanitizer cleanliness.

##### Medium: Mixed `Integer`/`Float` comparison lacks boundary verification needed to protect its float-to-integer cast
- **Plan reference:** §6.3 permits conversion of `std::trunc(Float)` to `Integer` after comparison with `-2^63` and `2^63`; T5-CMP-1 and T5-CMP-2 test the endpoints and a few large equal/inexact values.
- **Rule:** CERT FLP34-C; C++ style guide, Integers, Floats & Conversions.
- **Security impact:** The intended algorithm is safe only if every path proves the truncated `double` lies in `[-2^63, 2^63)` before conversion. The tests do not cover the representable values immediately inside and outside both bounds, negative and positive fractional values, the smallest subnormal, signed operand order, or all four operators. An off-by-one boundary implementation can perform an out-of-range floating-to-integer conversion, which is undefined behavior reachable from a comparison expression.
- **Recommendation:** Make the helper contract explicitly require the half-open range check before every floating-to-integer conversion and forbid using `static_cast<double>(INT64_MAX)` as an inclusive upper bound. Extend pure-helper and UBSan tests to the adjacent representable values around both bounds, `±0.5`, the smallest subnormal, both operand orders, and `<`, `<=`, `>`, and `>=`.

##### Medium: Security tests omit mixed-prefix, unwind, and lexer-boundary cases
- **Plan reference:** §4.2 defines `.`/Float ambiguity and nine new negative-literal positions; §4.14 and §6.1 claim bounded handling of mixed prefix runs and nested control flow; §4.4 promises block release on normal completion, `return`, and runtime error. T5-LEX-2 tests only two negative-literal positions, T5-NEST-3 uses casts alone, and §9 has no deep runtime-error-unwind case.
- **Rule:** AGENTS.md, C++ Code Verification (regression tests for every touched boundary, including malformed and deeply nested input); C++ style guide, Ownership & Lifetime and Errors & Diagnostics.
- **Security impact:** The untested combinations are exactly where lexer state, manually balanced parser nesting counters, and RAII scope teardown can diverge. Inputs such as a `.` adjacent to a negative literal versus a digit-run Float, a 100,000-token mixed `!`/unary-`-`/cast run, or a runtime error/`return` from the deepest block chain could expose an out-of-bounds lexer read, leaked nesting count, recursive cleanup, or premature destruction without detection.
- **Recommendation:** Add lexer cases for every newly listed negative-literal position and boundary forms including `1.-2`, `1 . -2`, `x.-1.5`, `.5`, `1 .5`, and `1.5.2`; add accepted-limit and 100,000-token mixed prefix/cast parser cases; and add ASan/UBSan tests for returning a block-local value and throwing a runtime error from the deepest mixed `if`/`while`/`bound` chain while verifying all block environments are released.

#### Open security questions for the developer
- What diagnostic and exit status should cooperative Ctrl-C cancellation of a running `while` loop produce? This observable behavior must be decided before the interrupt requirement can be implemented without inventing language/CLI semantics.

#### Key assumptions
- Existing `EvaluationDepthGuard` use remains the first action of every new `evaluate` implementation, so nested blocks, ternaries, casts, and calls share the execution-context-wide evaluation budget rather than multiplying independent parser and call limits.
- Existing `Completion` objects retain shared ownership of return values while block environments are released, and the function declaration remains owned for the duration of reentrant evaluation.
- Existing top-level handlers continue to catch `std::bad_alloc`, other `std::exception`s, and unknown exceptions.

#### Areas reviewed
- Confirmed plan ID `0005` and plan path `plans/0005.md`; exact substitution resolves review path `plans/0005_review.md` and grill path `plans/0005_grill.md`, matching the caller-provided paths.
- Re-checked the gate immediately before editing: the latest Architecture Review round is **Go** and the overall verdict was `Pending security review`.
- Reentrancy and evaluation order: §4.5, §4.9, §4.10, §4.17, §4.18, and §6.4 adequately require source-order evaluation, owning operand locals, and no environment-table borrow across script execution; no script comparator, hash, or predicate is introduced.
- AST and value lifetimes: operand and return-value ownership is adequate under the stated existing contracts, but the new-node destruction contract is incomplete as found above. Block environments are owned for each suite and released on normal, return, and exception paths; the missing adversarial unwind coverage is noted above.
- Numeric safety: §6.3 adequately avoids signed negation of `INT64_MIN`; `Float`-to-String uses checked `std::to_chars` in fixed notation with a buffer sized for every finite `double`, and its extreme/subnormal round-trip tests are adequate. The mixed-comparison conversion boundary needs stronger contractual and UBSan coverage.
- Concatenation: §4.18 and §6.2 adequately use `left.size() > max_size() - right.size()` before allocation, retain both operand owners, translate oversize to the existing out-of-memory path, and rely on the top-level `std::bad_alloc` boundary. T5-CAT-4 and T5-CAT-5 cover arithmetic overflow and ordinary growth.
- Parser/evaluator depth: suites and ternaries are capped, `elseif` and `while` use loops, and the execution-wide evaluation-depth guard prevents call/expression depth multiplication under the stated assumption. Mixed prefix runs and deepest unwind paths need the tests identified above.
- `while` termination and signals: unlimited run time is consistent with the trusted-script model, but cooperative Ctrl-C handling is not specified.
- Lexer ambiguity: §4.2 gives deterministic precedence between digit-run Float literals and `.`, including negative-literal positions; malformed and adjacency test coverage is incomplete.
- Errors, allocation failure, diagnostics, globals, strict C++20, warning flags, clang-tidy, ASan, and UBSan were reviewed. Files/imports and concurrency are unchanged and not otherwise applicable.

### Round 3 (2026-12-23)

**Security verdict:** Go

#### Earlier findings
| Finding | Status | Reason |
|---------|--------|--------|
| High (round 2): `detachChildren` alone does not make destruction iterative | Resolved | Revision 6 §4.16 now requires every new child-owning node to have an explicit non-throwing, non-allocating destructor that moves every child onto the existing intrusive worklist and calls `destroyWorklist`, as well as the matching `detachChildren`; T2/T2B/T2C, §6.1, AC-3, and T5-NEST-8/T5-NEST-9 cover direct-root and parser-error destruction for every new shape. |
| Medium (round 2): Infinite `while` loops have no cooperative interrupt contract | Resolved | Revision 6 §2.2, §4.7, §6.2, and §6.4 make the already-approved plan 0001/0002 default-`SIGINT` policy explicit, and T5-WHILE-3 verifies signal termination with a timeout. The earlier recommendation for cooperative cancellation is withdrawn because the style guide permits an interrupt flag but does not require one, and the existing language/CLI decision expressly rejects installing one. |
| Medium (round 2): Mixed `Integer`/`Float` comparison lacks boundary verification | Resolved | Revision 6 §6.3 confines the only float-to-integer cast to an explicit finite, half-open `[-2^63, 2^63)` guard, bans the rounded `INT64_MAX` upper bound, and derives every operator and operand order from one three-way helper; T11A and T5-CMP-2/T5-CMP-6 add adjacent-bound, fractional, subnormal, extreme, reversed-order, all-operator, and float-cast-overflow sanitizer coverage. |
| Medium (round 2): Security tests omit mixed-prefix, unwind, and lexer-boundary cases | Resolved | Revision 6 §6.1–§6.2 and T5-LEX-3/T5-NEST-9/T5-NEST-10/T5-NEST-11 cover every new negative-literal position, `.`/Float adjacency and exact-size end-of-input lookahead, accepted and over-limit mixed prefix runs, parser-error cleanup, and deepest accepted return/runtime-error environment unwinding under ASan/UBSan. |

#### Findings
No new Critical, High, Medium, or Low security findings.

#### Open security questions for the developer
- None.

#### Key assumptions
- The existing function-call contract continues to retain the callee and its shared function declaration for the full reentrant call, and `Completion` continues to own a returned value while suite environments are released.
- The existing top-level exception boundary and the plan 0001 source, call-depth, evaluation-depth, and iterative `Environment` teardown contracts remain in force.
- The interpreter continues not to install a `SIGINT` handler; only the existing `SIGPIPE` handling remains.

#### Areas reviewed
- Confirmed plan ID `0005` and plan path `plans/0005.md`; exact substitution resolves `plans/0005_review.md` and `plans/0005_grill.md`, matching the caller-provided paths.
- Re-checked the gate immediately before editing: Architecture Review round 3 is **Go** and the overall verdict was `Pending security review`.
- Reentrancy, evaluation order, and lifetime across conditions, suites, calls, ternaries, casts, comparisons, and concatenation: §4.4–§4.10, §4.16–§4.18, and §6.4 require owning locals and source-order steps, keep suite environments alive, and hold no mutable-container borrow across script execution. No script comparator, hash, callback, or mutable AST iteration is introduced.
- AST and environment destruction: §4.16, §6.1–§6.2, T2/T2B/T2C, AC-3, and T5-NEST-8/T5-NEST-9 specify the existing intrusive worklist pattern for every new child edge, including every `IfStmt` pair and optional `else`, and test direct-root and exceptional cleanup. T5-NEST-11 verifies block-local return ownership and bounded error unwinding through the existing iterative environment chain.
- Numeric safety: §6.3 safely handles `INT64_MIN` text without negation, checks `std::to_chars`, sizes fixed Float-format buffers for finite binary64 extremes and subnormals, and guards the mixed-comparison cast with the required finite half-open range. T5-CAST-1/T5-CAST-2 and T5-CMP-2/T5-CMP-6 provide boundary and sanitizer coverage.
- Float-to-String formatting: §4.10 and §6.3 require exponent-free shortest round-trip fixed notation, append `.0` only after a checked conversion, reject formatting failure with `InternalError`, and test `DBL_MAX`, `-DBL_MAX`, and the smallest subnormal.
- Concatenation and allocation failure: §4.18 and §6.2 check `left.size() > max_size() - right.size()` before allocation, retain both operand owners, translate an impossible length to `std::bad_alloc`, and rely on the existing top-level `std::bad_alloc` handler. T5-CAT-4/T5-CAT-5 cover the arithmetic boundary and sustained growth.
- Stack and resource bounds: §4.14 and §6.1–§6.2 bound parser/evaluator recursion, parse prefix operators and `elseif`/`while` iteratively, preserve the 2 MiB source cap, and release each loop environment and depth guard per iteration. Unlimited CPU/output and eventual memory exhaustion remain consistent with the trusted-script model and fail through defined process or exception paths.
- Lexer input safety: §4.2 and §6.1 define deterministic digit-run Float precedence over `.`, all negative-literal positions, and one-byte lookahead through the existing bounds-checked accessor; T5-LEX-2/T5-LEX-3 cover malformed adjacency and exact-size end-of-input cases under ASan.
- Errors, diagnostics, globals, files/imports, signals, and concurrency: §5, §6.2, §6.4, and §6.5 add no input-reachable termination primitive, mutable global, file/import surface, or thread. Default `SIGINT` termination is an explicit prior decision and is tested without a handler.
- Verification: §8, AC-3/AC-4/AC-7, and §9 require warning-clean strict ISO C++20 builds, `cert-*`/`bugprone-*` clang-tidy, ASan/UBSan including float-cast-overflow where needed, and adversarial malformed, deep, numeric-boundary, teardown, and allocation-growth tests.
