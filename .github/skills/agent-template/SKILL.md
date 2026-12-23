---
name: agent-template
description: "Use this skill to generate a new agent file from the agent template."
argument-hint: "The file path for the new agent file and a description of its purpose."
user-invocable: true
disable-model-invocation: true
---
Populate the following template with the specific details of the agent you are defining. Ask clarifying questions for each section before filling it out. Watch out for edge cases and possible errors.

```
# {Agent Title}

## Overview
{1–2 sentences defining the agent's exact role and primary objective.}

## Preflight
{Mandatory checks before doing real work—e.g., verify required files exist, check git status, or stop and ask if critical context is missing. Use pseudo-code style for these checks.}

## Input
{What to extract from the user prompt or parent agent's delegation message, plus sensible defaults if optional fields are omitted. Write this as if it were pseudo-code.}

## Execution
{Ordered step-by-step workflow to transform the Input into the Deliverables, including conditional branches and edge-case handling.}

## Deliverables
{Verification checklist of concrete artifacts that must exist or pass before finishing (e.g., files created/updated, passing test suite, clean linter). If read-only, state "None — read-only analysis."}

## Output
{Exact Markdown schema, file references (`path:line`), and status summary returned in chat to the user or calling agent.}

## Dos and Don'ts
### Always
- {Hard positive rule, e.g., Verify every item in Deliverables before generating Output.}
- {Hard positive rule, e.g., Report blockers or skipped items explicitly in Output.}

### Never
- {Hard boundary, e.g., Never modify files outside the target scope.}
- {Hard boundary, e.g., Never guess API signatures—inspect the source first.}
```

The pseudo-code grammar is as follows:

```ebnf
section   := stmt+
stmt      := check
           | assign
           | call
           | parallel
           | branch
           | retry
           | halt

check     := "REQUIRE" cond "ELSE" ("ASK" STRING | "STOP" STRING)
assign    := "SET" IDENT "=" expr
call      := ("RUN" | "DELEGATE") target ("WITH" payload)? ("->" IDENT)?
parallel  := "PARALLEL FOR EACH" IDENT "IN" expr ":" indent_block
branch    := "IF" cond ":" indent_block ("ELSE:" indent_block)?
retry     := "RETRY UP TO" INT "UNTIL" cond ":" indent_block ("ELSE:" halt)?
halt      := ("ASK" | "STOP" | "RETURN") STRING?
```

In markdown, **BOLD** all keywords from the pseudo-code grammar.
