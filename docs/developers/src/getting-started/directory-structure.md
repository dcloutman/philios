# Directory Structure

This page describes how the Philios repository is organized. Each directory in the top three levels has its own page that explains its purpose. Deeper directories are listed for completeness.

## How a Program Moves Through the Interpreter

The `src/` directory is organized around the stages that a Philios program passes through. Knowing these stages makes the layout easier to follow.

1. The command-line code in `src/cli/` loads `main.phil` from the current directory.
2. The lexer in `src/frontend/lexer/` splits the source text into tokens, such as names, numbers, and operators.
3. The parser in `src/frontend/parser/` arranges the tokens into an abstract syntax tree, or AST. The node classes of that tree live in `src/frontend/ast/`.
4. The validator in `src/analysis/semantic_analyzer/` checks the whole tree for errors before any code runs.
5. The evaluator in `src/runtime/evaluator/` walks the tree and runs the program. It uses the value classes in `src/runtime/object_model/`, the scopes in `src/runtime/environment/`, and the arithmetic and rounding code in `src/runtime/numeric/`.

## Repository Layout

- [`.github/`](directories/github.md): AI agent configuration, style guides, and slash commands.
  - [`agents/`](directories/github-agents.md): Custom agent definitions for planning, implementation, review, and optimization.
  - [`instructions/`](directories/github-instructions.md): The C++ and English language style guides.
  - [`skills/`](directories/github-skills.md): Slash commands that start each development loop.
    - [`implementation-loop/`](directories/github-skills-implementation-loop.md): The `/implementation-loop` command.
    - [`optimization-loop/`](directories/github-skills-optimization-loop.md): The `/optimization-loop` command.
    - [`planning-loop/`](directories/github-skills-planning-loop.md): The `/planning-loop` command.
- [`bin/`](directories/bin.md): Reserved for distributable binaries.
- [`docs/`](directories/docs.md): The documentation website.
  - [`developers/`](directories/docs-developers.md): Documentation for interpreter developers.
    - [`src/`](directories/docs-developers-src.md): The developer documentation pages.
      - `cpp-guidelines/`: C++ coding and testing guidelines.
      - `getting-started/`: Tools, building, layout, and AI usage.
        - `directories/`: One page for each directory in the top three levels.
  - [`end-users/`](directories/docs-end-users.md): Documentation for people who write Philios programs.
    - [`src/`](directories/docs-end-users-src.md): The end-user documentation pages.
      - `getting-started/`: Installation and a first program.
      - `reference/`: The language reference.
  - [`examples/`](directories/docs-examples.md): Complete example projects.
    - [`hello_world/`](directories/docs-examples-hello_world.md): The smallest complete project.
- [`plans/`](directories/plans.md): Numbered feature plans and their planning and implementation records.
- [`src/`](directories/src.md): The interpreter's C++20 source code.
  - [`analysis/`](directories/src-analysis.md): Checks that run after parsing and before execution.
    - [`semantic_analyzer/`](directories/src-analysis-semantic_analyzer.md): The whole-program validator.
  - [`backend/`](directories/src-backend.md): Reserved for compiling the tree to a lower-level form.
    - [`bytecode_compiler/`](directories/src-backend-bytecode_compiler.md): Placeholder for a future bytecode compiler.
  - [`cli/`](directories/src-cli.md): Command-line entry, source loading, error reporting, and standard output.
  - [`common/`](directories/src-common.md): Error types and diagnostic formatting.
  - [`frontend/`](directories/src-frontend.md): Turns source text into a tree.
    - [`ast/`](directories/src-frontend-ast.md): Abstract syntax tree node classes.
    - [`lexer/`](directories/src-frontend-lexer.md): Splits source text into tokens.
    - [`parser/`](directories/src-frontend-parser.md): Builds the tree from tokens.
  - [`runtime/`](directories/src-runtime.md): Executes the checked tree.
    - [`environment/`](directories/src-runtime-environment.md): Scopes that store variables and constants.
    - [`evaluator/`](directories/src-runtime-evaluator.md): Loads modules and evaluates tree nodes.
    - [`numeric/`](directories/src-runtime-numeric.md): Arithmetic and rounding on plain C++ values.
    - [`object_model/`](directories/src-runtime-object_model.md): Classes for Philios values.
    - [`virtual_machine/`](directories/src-runtime-virtual_machine.md): Placeholder for a future virtual machine.
- [`tests/`](directories/tests.md): All automated tests.
  - [`build/`](directories/tests-build.md): Checks of the build configuration.
  - [`cli/`](directories/tests-cli.md): Command-line tests and their driver.
    - [`cases/`](directories/tests-cli-cases.md): Source fixtures for command-line tests.
  - [`unit/`](directories/tests-unit.md): Catch2 unit tests that mirror `src/`.
    - [`analysis/`](directories/tests-unit-analysis.md): Tests for `src/analysis/`.
      - `semantic_analyzer/`
    - [`cli/`](directories/tests-unit-cli.md): Tests for `src/cli/`.
    - [`common/`](directories/tests-unit-common.md): Tests for `src/common/`.
    - [`frontend/`](directories/tests-unit-frontend.md): Tests for `src/frontend/`.
      - `ast/`
      - `lexer/`
      - `parser/`
    - [`runtime/`](directories/tests-unit-runtime.md): Tests for `src/runtime/`.
      - `environment/`
      - `evaluator/`
      - `numeric/`
      - `object_model/`
    - [`sample-programs/`](directories/tests-unit-sample-programs.md): Complete projects used as fixtures.
      - `hello-world/`
    - [`support/`](directories/tests-unit-support.md): Helpers shared by unit tests.

## Top-Level Files

- `AGENTS.md`: Architecture rules and open design decisions for contributors and AI agents.
- `CMakeLists.txt`: The CMake build definition for the interpreter and its tests.
- `.clang-tidy`: The `clang-tidy` checks that every build runs.
- `README.md`: A short project overview.
- `LICENSE.md`: The project license.

## Generated Directories

Git ignores every directory at the repository root whose name starts with `build`. By convention, `build/` holds the debug build, `build-release/` holds the release build, and `build-asan/` holds the sanitizer build. The `build-scratch/` directory holds logs and scratch files from development tools. See [Building `philios`](compiling-philios.md) for the commands that create these directories.
