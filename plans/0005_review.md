# Review of Plan 0005

**Overall verdict:** Pending architecture review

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
