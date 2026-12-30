# C++ Coding Guidelines

The complete C++ coding rules are in the [C++ style guide](../../../.github/instructions/cpp-style-guide.instructions.md). All C++ code in the `philios` interpreter must follow that guide and the [SEI CERT C++ Coding Standard](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/). Where the style guide is stricter than CERT, the style guide applies.

The style guide covers these topics:

- **Naming and layout:** naming conventions, file names, formatting, include order, namespaces, and restrictions on global and static state.
- **Ownership and lifetime:** smart pointers, RAII, iterative destruction of linked structures, and lambda captures.
- **Reentrancy:** rules for code that runs Philios code during a C++ call.
- **Types and data:** storage of built-in types, string and container views, and index validation.
- **Integers, floats, and conversions:** rules that prevent undefined behavior in signed arithmetic, division, shifts, and numeric conversions.
- **Casts:** permitted cast forms and their restrictions.
- **Functions and classes:** const correctness, overrides, special member functions, and `noexcept`.
- **Errors and diagnostics:** the exception hierarchy, handler order, and escaping of script text in messages.
- **Performance:** the priority of correctness over optimization.
