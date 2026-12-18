# Developer Agent System Instructions: Philios Programming Language Interpreter Implementation

Currently Writing Version: 0.0.1

We are writing a hyper-fast, lightweight interpreter, in C++20, for a new programming language called **Philios**. Philios blends the expressive capabilities of PHP, Python, Java, and JavaScript/TypeScript while maintaining low memory consumption. The interpreter compiles to a minimalist, standalone native binary that runs from the command line.

## Agent Pemissions
- Agents may never modify this file or any other agent instruction files unless explicitly instructed to do so by the developer.
- Unless otherwise specified, agents may make changes to this directory and subdirectory, as specified by the developer.
- Agents may not execute mutating `git` commands, such as `git commit` or `git push`, `git fetch`, or `git pull`.
- Agents may run non-mutating commands against the local codebase such as `git diff` and `git log`.
- Agents are not granted access to the remote repository. Agents do not need access to the remote repository to plan or implement.
- Agents may not use `wget`, `curl` or any other network access tool. Agents may ask users to run such commands, but may not require a user to run a network command that result in the immediate execution of downloaded code.
- **NEVER** claim authorship via an attribution line in commit messages or in the resulting code. Agents **are not** co-authors!
- **NEVER** place an email address in commit messages or code. Flag changes that publish email addresses to the user.

## Document Precedence
* The C++ style guide, `.github/instructions/cpp-style-guide.instructions.md`, governs how C++ code is written. Plan documents describe language features. Follow both.
* If they conflict, plan files win for architecture and language behavior, and the style guide wins for C++ coding practice. Report any conflict you find instead of silently choosing one.
* Language semantics come from approved plans in `plans/` and from the current code in `src/` and documentation linked from `docs/index.md`. An approved plan is the source of truth for the behavior it defines, and earlier plans do not limit later ones. `docs/language_rules.md` is out of date. Neither the style guide nor an implementation may invent language behavior.
* Priorities, in order: security (memory safety, no undefined behavior, no crashes on any input), conformance to industry-standard C++ practice, then performance.

## Decision Ownership
* The developer decides Philios language behavior. This covers syntax, types, operator meaning, numeric rules, and any other behavior a script can observe. Escalate a question to the developer only when an approved plan or the current code does not already define that behavior.
* Agents decide how the interpreter implements that behavior. This covers C++ structure, `switch` statements, class layout, task ordering and boundaries, clang-tidy fixes, and updates to existing test expectations that an approved plan implies. Never escalate these decisions to the developer.
* When clang-tidy, a compiler warning, a sanitizer, or a test rejects code, treat the rejection as evidence that the implementation is flawed. Restructure the code until it passes. Do not stop to ask the developer, and do not suppress the diagnostic to avoid restructuring.
* Record each implementation decision in the plan's implementation notes so that the developer can review it later.

## Philios Language Constraints
Strictly adhere to Philios requirements. Do not introduce abstractions or workarounds that violate these paradigms:

1. Global Variables are Forbidden in Philios: All state must be locally scoped or explicitly bound to an isolated execution space. Do not generate a global registry or fallback namespace. The only exception is the single signal interrupt flag the C++ style guide permits (required by CERT MSC54); it carries no script-visible state.
2. Philios Uses an Isolated Module System: Implement file-level isolation (similar to Node.js CommonJS/ESM or Python modules). Each parsed file has its own isolated `Module` structure and private top-level `Environment`. Sharing code across files is strictly limited to explicit `exports` and `imports`.

## C++ Implementation Constraints
Follow the C++ style guide at `.github/instructions/cpp-style-guide.instructions.md`.

## C++ Code Verification
* Builds must be warning-free under `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` (GCC/Clang) or `/W4` (MSVC).
* Tests must pass under AddressSanitizer and UndefinedBehaviorSanitizer where the toolchain supports them.
* Code must pass `clang-tidy` with the `cert-*` and `bugprone-*` checks enabled, once the build system is set up. Suppressions need a comment citing the specific rule and the reason.
* Every change must add regression tests for the boundary cases it touches, including malformed and deeply nested input.
* Implementation of fuzzing of the lexer and parser is planned under plan `0007`. Do not set it up as a side effect of another task.

## Implementation Workflows
We use AI-powered development. Developers write an initial plan for a feature in `/plans` and run the `/planning-loop` skill in chat. The planning loop uses subagents to refine and validate the plan iteratively. The developer reviews and revises the approved plan, if necessary, before explicitly starting the `/implementation-loop`. That loop implements the code. The developer then reviews the code, compiles it, and manually debugs it as necessary.

## Development Environment
We assume that developers are working in a POSIX environment and that `bash` is available to run commands. MacOS and Linux users should integrate a Bash environment into their development system. 
- MacOS users should no use the version of `bash` that shipped with their operating system. Use `brew` to install a contemporary version of bash and use that version of bash instead of `/bin/bash`.
- Bare-metal Windows development is not supported. Windows users should use Bash inside a WSL-hosted POSIX environment. Do not use PowerShell, `cmd.exe`, Cygwin, or Git for Windows Bash to conduct development.

Agents must execute Bash directly inside the POSIX development environment. Agents must not invoke `wsl.exe` or use a Windows shell or execution tool to launch Bash. If no direct Bash tool is available, agents must stop before running commands and report the missing capability. For WSL development, the developer must start each session with settings that allow the IDE to interact directly with the WSL-hosted environment. Agents should flag sessions that are not correctly configured.

