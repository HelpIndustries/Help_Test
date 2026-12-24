# Help_Test

Single-header, zero-dependency C++20 test library for `Help_Industries` projects under the `hp` namespace.

## Features

- Single header with no macros or external dependencies.
- Checks on `hp::TestContext`: `expect`, `require`, `expect_eq`, `expect_ne`, `expect_lt`, `expect_gt`, `expect_near`, `expect_contains`, `expect_throws`, and `expect_nothrow`
- Inline notes per test via `t.msg(...)` and output path access via `t.out_dir`.
- Colors on pass/fail badges, tree failure diffs, progress bar, and time summary.
- Plain-text report export (`<dir>/test_report.txt`) with ANSI codes stripped.

## Layout

```txt
Help_Test/
├── include/
│   └── test.hpp
├── test/
│   └── test.cpp
├── HelpMake.txt
├── LICENSE
└── README.md
```

## Build
Requires a C++20 compiler 

### Tests

Using HelpMake.
```bash
hm --test
```
Manually
```bash
g++ -std=c++20 -Wall -Wextra -Iinclude test/test.cpp -o tests && ./tests
```
The tests will always pass, they are only here to show the output design.

## Usage
```cpp
#include "test.hpp"

#include <stdexcept>

int main(int argc, char **argv) {
    hp::Test suite;

    suite
        .add("comparisons", [](hp::TestContext &t) {
            t.msg("checking arithmetic and string helpers");
            t.expect_eq(2 + 2, 4);
            t.expect_ne(2 + 2, 5);
            t.expect_lt(3, 10);
            t.expect_gt(10, 3);
            t.expect_near(0.1 + 0.2, 0.3);
            t.expect_contains("Help_Test", "Test");
        })
        .add("exceptions and require", [](hp::TestContext &t) {
            t.require(true, "precondition holds");
            t.expect_throws([] { throw std::runtime_error("boom"); });
            t.expect_nothrow([] { return 42; });
        });

    return suite.run(argc, argv);
}
```

## CLI Options

| Option | Description |
| :--- | :--- |
| `name` | Run only tests whose name contains `name` |
| `-l`, `--list` | List registered tests |
| `-x`, `--stop` | Stop at the first failing test |
| `-o`, `--output-dir <dir>` | Save `test_report.txt` in `<dir>` |
| `-h`, `--help` | Show usage and options |

## License
MIT License. See `LICENSE` for details.
