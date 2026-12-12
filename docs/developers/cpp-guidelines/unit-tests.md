# Unit Tests

Unit tests check individual C++ components of the interpreter. They use the Catch2 3.16.1 test framework. Catch2 is a test-only dependency that is never linked into the shipped `philios` binary.

## Where Tests Live

The `tests/unit/` directory mirrors `src/`. A test for a file in `src/runtime/numeric/` belongs in `tests/unit/runtime/numeric/`. Name each test file after the source file that it tests, with a `_test.cpp` suffix. For example, `src/runtime/numeric/rounding.cpp` is tested by `tests/unit/runtime/numeric/rounding_test.cpp`.

CMake finds every `.cpp` file under `tests/unit/` automatically. A new test file needs no change to `CMakeLists.txt`. All unit tests build into one executable named `philios_tests`.

## Naming Test Cases

Start each test case name with the identifier of the plan requirement that it checks. Plan 0004 requirements use a `T4-` prefix. A tag in square brackets may group related cases.

```cpp
TEST_CASE("T4-RND-I-2 roundHalfToEven rounds ties to even", "[rounding]") {
    // ...
}
```

## Shared Helpers

The `tests/unit/support/` directory holds helpers that several test files share.

- `capturing_output.hpp` provides a fake `OutputWriter` that records `echo` output. Use it whenever a test creates an `ExecutionContext`.
- `source_pipeline.hpp` runs the lexer and parser on source text held in memory.
- `ast_builders.hpp` creates individual AST nodes for tests that build a tree by hand.
- `require_value.hpp` checks and unwraps a `std::optional` in one step. Use it instead of a `REQUIRE(x.has_value())` check followed by `*x`, because `clang-tidy` cannot see through the `REQUIRE` macro.
- `stderr_capture.hpp` captures standard error for tests that check the text of a top-level report.

## Testing Numeric Code

Plan 0004 placed the arithmetic and rounding logic in `src/runtime/numeric/`. Those functions take and return plain C++ values. Tests can call them directly without building an AST. Test each function at its boundaries. Useful values include the largest and smallest `Integer`, values just inside and just outside the `Integer` range, ties such as `2.5`, and inputs that would produce a non-finite result.

## Running Unit Tests

Run every unit test through CTest:

```bash
ctest --test-dir build -R '^philios_tests$' --output-on-failure
```

Run the executable directly to select cases by name or tag:

```bash
./build/philios_tests "[rounding]"
```
