# `src/cli/`

The `src/cli/` directory connects the interpreter to the command line and the operating system. It checks the command-line arguments, safely loads `main.phil`, runs the program, and converts every error into a message on standard error and a process exit status. It also provides the writer that sends `echo` output to standard output and handles a closed output pipe. All POSIX calls are confined to `source_file.cpp` in this directory. The rest of the interpreter depends only on the C++ standard library.

## Related Pages
- Parent directory: [`src/`](src.md)
- Unit tests: [`tests/unit/cli/`](tests-unit-cli.md)
- Command-line tests: [`tests/cli/`](tests-cli.md)
- [Directory Structure](../directory-structure.md)
