# `tests/unit/sample-programs/`

The `tests/unit/sample-programs/` directory holds complete Philios projects that serve as test fixtures. Each subdirectory is one project with a `main.phil` file and a `philios.json` file. The `hello-world/` project matches the example in `docs/examples/hello_world/`. A command-line test copies it into a fresh directory and checks that it prints `Hello World`. Tests only read these files and never modify them.

## Related Pages
- Parent directory: [`tests/unit/`](tests-unit.md)
- Related directory: [`docs/examples/hello_world/`](docs-examples-hello_world.md)
- [Directory Structure](../directory-structure.md)
