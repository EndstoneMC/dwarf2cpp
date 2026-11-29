# Snapshot tests

Each directory in `cases/` holds one focused C++ case and what dwarf2cpp makes of it:

| File | What it is |
| --- | --- |
| `case.cpp` | the source, with no `#include` |
| `flags.txt` | optional: extra clang flags for both configurations, such as `-gsimple-template-names` or `-fdebug-types-section` |
| `linux-dwarf5.o` | compiled for `x86_64-linux-gnu` with `-gdwarf-5` |
| `android-dwarf4.o` | compiled for `aarch64-linux-android` with `-gdwarf-4` |
| `linux-dwarf5.h`, `android-dwarf4.h` | the expected dwarf2cpp output for that object |

`test_cases.py` runs dwarf2cpp with `--base-dir /src --strict` on every object and shows a unified diff when the
output differs from the expected file. If dwarf2cpp raises, on an unhandled attribute or tag too, the expected file
holds the exception type and message as a `//` comment, so a later fix shows up as a diff too.

## Running

dwarf2cpp must be importable as an installed package; the tests never put `src/` on `sys.path`.

```shell
python -m pytest tests -q                       # compare every case
python -m pytest tests -q -k enum-underlying    # one case, both configurations
python -m pytest tests -q --update              # rewrite the expected .h files from the current output
```

After `--update`, review the change with `git diff tests/cases`.

## Adding a case

1. Create `cases/<topic>/case.cpp`. Name the case after what it covers. `template-*` cases belong to the
   template work.
2. Build its objects: `python scripts/build_cases.py <topic>`, with `$CLANG` pointing at `clang++` if it is
   not on `PATH`.
3. Check with `llvm-dwarfdump --debug-info` that the objects contain what you meant to test. The objects are
   built with `-O2` and Clang's default limited debug info, so a case has to odr-use what it wants emitted: define
   member functions out of line, define objects of a type rather than pointers to it, mark internal-linkage
   entities `__attribute__((used))`, and call an undefined function from an inline body so its inlined copy
   survives.
4. Write its expected files: `python -m pytest tests -q --update -k <topic>`.

## Rebuilding objects

`python scripts/build_cases.py` rebuilds every case, `python scripts/build_cases.py <topic> ...` only the
named ones. The objects are committed, so the tests need no compiler. Every compile runs inside the case
directory with `-std=c++20 -g -O2 -c -fdebug-compilation-dir=/src`, which makes the DWARF read `/src/case.cpp`
on every machine. Rebuild and `--update` together whenever `case.cpp` or the flags change.

From Git Bash, MSYS rewrites a `/src` argument to a native program into `C:/Program Files/Git/src`. The build
script and the tests pass their arguments from Python and are not affected; when running `clang++` or
`dwarf2cpp ... --base-dir /src` by hand, prefix the command with `MSYS_NO_PATHCONV=1`.
