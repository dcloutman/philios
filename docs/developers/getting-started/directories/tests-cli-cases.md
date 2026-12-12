# `tests/cli/cases/`

The `tests/cli/cases/` directory holds the Philios source fixtures that the command-line tests run. Each `.phil` file is a small program that the driver copies into a fresh working directory as `main.phil`. Each file name starts with a prefix that names the plan and the requirement that it tests. For example, files that start with `t4_` test plan 0004. Most fixtures are only a few lines long and test a single behavior or error.

## Related Pages
- Parent directory: [`tests/cli/`](tests-cli.md)
- [Command-Line Tests](../../cpp-guidelines/functional-tests.md)
- [Directory Structure](../directory-structure.md)
