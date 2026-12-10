# Command-Line Tests

Command-line tests run the compiled `philios` program in separate working directories. Each test checks the program's exit status, standard error, and standard output. The test driver prepares each case from a fixture or generates its input in the build directory.

Add test cases to [`tests/cli/cli_cases.cmake`](../../../../tests/cli/cli_cases.cmake). Store program fixtures in `tests/cli/cases/`. Start each fixture and test name with the prefix of the plan that it tests, such as `t4_` for plan 0004.

## Checking Exit Status and Errors

Use `philios_cli_test` when a test checks the exit status and diagnostic output. Set `FIXTURE` to a file in `tests/cli/cases/`, then specify the expected status and diagnostic kind. For a located error, also specify its class and source location.

```cmake
philios_cli_test(t_lex_1_stray_continuation_in_code
    FIXTURE lex_1_stray_continuation_in_code.phil
    STATUS 65
    KIND located
    CLASS lexical
    LINE 2
    COLUMN 10)
```

`KIND empty` requires no diagnostic on standard error. `KIND located` checks the error class and location. `KIND startup` checks a startup diagnostic. `KIND usage` checks the command-line usage message. The test driver also requires standard output to be empty unless the test uses `philios_cli_stdout_test`.

## Checking the Diagnostic Message

Set `MESSAGE` to text that the diagnostic must contain. Set `FORBID` to text that the diagnostic must not contain. Plan 0004 uses `MESSAGE` to confirm that each error reports the intended message, not only the intended location.

```cmake
philios_cli_test(t4_op_div_2_zero_zero
    FIXTURE t4_op_div_2_zero_zero.phil
    STATUS 70
    KIND located
    CLASS runtime
    LINE 2
    COLUMN 22
    MESSAGE "division by zero")
```

## Checking Standard Output

Use `philios_cli_stdout_test` to check exact output bytes. Set `STDOUT_HEX` to the expected bytes written as lowercase hexadecimal. For example, this test checks that the program writes `Hello World` with no trailing newline.

```cmake
philios_cli_stdout_test(t2_echo_1_hello_world
    FIXTURE t2_echo_1_hello_world.phil
    STATUS 1
    KIND empty
    STDOUT_HEX 48656c6c6f20576f726c64)
```

Set `STDOUT_MODE` to `dev_full`, `closed`, or `broken_pipe` when testing how the program handles a failed standard-output write. These modes do not compare output bytes.

## Generated Inputs

Some inputs are too large or too deeply nested to store as fixtures. For these cases, set `MODE` to the name of a generator in `tests/cli/run_case.cmake`. The driver then writes `main.phil` in the build directory at test time. Options such as `NESTING`, `DEPTH`, `SIZE`, and `EXIT_VALUE` control the size of the generated program.

Plan 0004 added generators that test the parser's nesting limit of 256 levels. They produce long chains of arithmetic operators, long runs of unary minus, and deeply nested grouping parentheses. Each generator is documented in the comment block at the top of `run_case.cmake`. The following test checks that 256 nested parentheses inside a function body exceed the limit.

```cmake
philios_cli_test(t4_grp_n_1_function_256
    MODE group_nesting
    NESTING 256
    EXIT_VALUE 1
    STATUS 65
    KIND located
    CLASS syntax
    LINE 2
    COLUMN 267
    MESSAGE "nesting exceeds parser limit")
```

## Testing a Whole Project Directory

Set `MODE copy_folder` and `FIXTURE_DIR` on `philios_cli_stdout_test` to run a complete project instead of a single fixture. The driver copies every file in that directory into a fresh working directory and never modifies the source. The `tests/unit/sample-programs/hello-world/` project is tested this way.

## Running a Test

After configuring the build directory, build the program and run the selected test with:

```bash
cmake --build build
ctest --test-dir build -R '^t2_echo_1_hello_world$' --output-on-failure
```
