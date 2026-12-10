# `src/runtime/environment/`

The `src/runtime/environment/` directory implements environments, which store the variables and constants that are visible in a scope. Each module and each function call has its own environment. An environment that cannot find a name asks the environment that encloses it. Philios has no global variables. A lookup that reaches the end of this chain fails instead of falling back to a global namespace.

## Related Pages
- Parent directory: [`src/runtime/`](src-runtime.md)
- [Directory Structure](../directory-structure.md)
