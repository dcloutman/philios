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

## Building and Testing Every Variant
The `.github/scripts/philios-build-all` script configures, builds, and tests all three variants. It prints a JSON summary to standard output and exits with status 0 only when every variant builds without compiler warnings, passes its tests, and reports no sanitizer errors. The summary lists the build errors, compiler warnings, failed tests, and sanitizer reports for each variant. The full logs are written to `build-scratch/philios-build-all/`.

```bash
.github/scripts/philios-build-all
.github/scripts/philios-build-all -R '^t4_' asan
.github/scripts/philios-build-all --clean
```

An incremental build does not recompile unchanged files, so it does not repeat their warnings. Use `--clean` to find every warning. Run the script with `--help` to see all of its options.

The `.github/scripts/philios-sort-clang-tidy-output` script reads `clang-tidy` findings from build logs and prints them as JSON, grouped by check and by file. It requires GNU `awk` 5.2.1 or later, as described in [Required Tools](required-tools.md). With no arguments, it reads the build logs that `philios-build-all` wrote. The `--base <commit>` option marks the findings on lines that changed since that commit, and `--new-only` lists only those findings.

```bash
.github/scripts/philios-sort-clang-tidy-output --base main --new-only
```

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
