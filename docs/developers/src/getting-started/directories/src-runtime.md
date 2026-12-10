# `src/runtime/`

The `src/runtime/` directory executes a checked program. It defines how Philios values are represented in C++, how variables are stored, and how each kind of node in the tree is evaluated. The evaluator walks the tree and computes the result of each node directly. The numeric code that performs arithmetic and rounding also lives here.

## Related Pages
- Parent directory: [`src/`](src.md)
- Subdirectory: [`src/runtime/environment/`](src-runtime-environment.md)
- Subdirectory: [`src/runtime/evaluator/`](src-runtime-evaluator.md)
- Subdirectory: [`src/runtime/numeric/`](src-runtime-numeric.md)
- Subdirectory: [`src/runtime/object_model/`](src-runtime-object_model.md)
- Subdirectory: [`src/runtime/virtual_machine/`](src-runtime-virtual_machine.md)
- Unit tests: [`tests/unit/runtime/`](tests-unit-runtime.md)
- [Directory Structure](../directory-structure.md)
