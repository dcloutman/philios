# `src/`

The `src/` directory contains the C++20 source code of the `philios` interpreter. Its subdirectories follow the stages that a program passes through, from source text to execution. The frontend turns source text into a tree that represents the program. The analysis stage checks that tree for errors before the runtime executes it. The `main.cpp` file is the program entry point and passes control directly to the command-line code in `cli/`.

## Related Pages
- Subdirectory: [`src/analysis/`](src-analysis.md)
- Subdirectory: [`src/backend/`](src-backend.md)
- Subdirectory: [`src/cli/`](src-cli.md)
- Subdirectory: [`src/common/`](src-common.md)
- Subdirectory: [`src/frontend/`](src-frontend.md)
- Subdirectory: [`src/runtime/`](src-runtime.md)
- [Directory Structure](../directory-structure.md)
