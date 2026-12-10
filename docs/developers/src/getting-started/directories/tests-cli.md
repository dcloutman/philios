# `tests/cli/`

The `tests/cli/` directory contains the command-line tests, which run the real `philios` executable. The `cli_cases.cmake` file registers each test case with CTest. The `run_case.cmake` driver prepares a fresh working directory, runs the program, and compares its exit status, standard error, and standard output with the expected values. The driver can also generate very large or deeply nested programs at test time. Plan 0004 uses this feature to test long operator chains and deeply nested parentheses.

## Related Pages
- Parent directory: [`tests/`](tests.md)
- Subdirectory: [`tests/cli/cases/`](tests-cli-cases.md)
- [Command-Line Tests](../../cpp-guidelines/functional-tests.md)
- [Directory Structure](../directory-structure.md)
