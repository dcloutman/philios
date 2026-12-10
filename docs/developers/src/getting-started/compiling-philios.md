# Getting Started: Building `philios`

This page explains how to compile the `philios` interpreter and run its tests.

## Build Procedure
1. Open a Bash terminal and go to the repository root.
2. Configure the build directory.
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
   ```
3. Compile the code.
   ```bash
   cmake --build build -j4
   ```
4. Run the tests.
   ```bash
   ctest --test-dir build -j8
   ```
5. Confirm that the binary exists.
   ```bash
   ls -l build/philios
   ```

## Build Variants
| Variant | Directory | Configure command |
|---|---|---|
| Debug | `build` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug` |
| Release | `build-release` | `cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release` |
| Sanitizer | `build-asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DPHILIOS_SANITIZE=ON` |

The `PHILIOS_SANITIZE` option enables AddressSanitizer and UndefinedBehaviorSanitizer. The `PHILIOS_CLANG_TIDY` option is on by default. It runs `clang-tidy` on every source file during the build and treats every finding as an error.

## Running `philios`
The interpreter runs `main.phil` in the current directory:

```bash
cd path/to/project
/path/to/philios/build/philios
```

## Running Selected Tests
The full test suite contains more than 1,000 CTest entries. Use the `-R` option to run only the tests whose names match a regular expression. For example, this command runs every command-line test for plan 0004:

```bash
ctest --test-dir build -R '^t4_' --output-on-failure
```

See [Unit Tests](../cpp-guidelines/unit-tests.md) and [Command-Line Tests](../cpp-guidelines/functional-tests.md) for how to write and run each kind of test.
