<<<<<<< HEAD
# js-runtime-cpp

## Test your own JavaScript code

To check your code against the sample test cases, edit the files in `tests/` and run them with the runtime:

| Test file | Command (Windows) | Command (Linux/macOS) |
|-----------|-------------------|------------------------|
| `tests/tc1.js` | `build\jsruntime.exe tests\tc1.js` | `./build/jsruntime tests/tc1.js` |
| `tests/tc2.js` | `build\jsruntime.exe tests\tc2.js` | `./build/jsruntime tests/tc2.js` |
| `tests/tc3.js` | `build\jsruntime.exe tests\tc3.js` | `./build/jsruntime tests/tc3.js` |
| `tests/tc4.js` | `build\jsruntime.exe tests\tc4.js` | `./build/jsruntime tests/tc4.js` |
| `tests/tc5.js` | `build\jsruntime.exe tests\tc5.js` | `./build/jsruntime tests/tc5.js` |

1. Build once: `build.bat` (Windows) or `./build.sh` (Linux/macOS)
2. Paste or write your JavaScript into `tests/tc1.js` (or `tc2.js`, `tc3.js`, etc.)
3. Run the matching command above — output prints to the terminal

Example:

```bat
build.bat
build\jsruntime.exe tests\tc1.js
```

This will execute the code in `tests/tc1.js` and print the result.

---

A **from-scratch JavaScript interpreter** written in C++ for the "Build Your Own JavaScript" hackathon. This project does **not** use Node.js, V8, QuickJS, or any existing JavaScript engine — only a custom lexer, parser, and tree-walking interpreter.

## Clone from Git (works on any machine)

```bash
git clone <your-repo-url>
cd js-runtime-cpp
```

**Linux / macOS:**

```bash
chmod +x build.sh
./build.sh
./build/jsruntime tests/tc1.js
```

**Windows:**

```bat
build.bat
build\jsruntime.exe tests\tc1.js
```

The repo includes **source only** — no binaries. Each machine compiles locally with g++. The `build/` folder is gitignored.

## Quick start

```bat
build.bat
run_tests.bat
run_demos.bat
```

### Judge-style usage

Most judges invoke your runtime like this:

```bat
jsruntime test.js
```

After building, the binary is at `build\jsruntime.exe` (Windows) or `build/jsruntime` (Linux/macOS).

```bat
build\jsruntime.exe tests\tc1.js
```

On Linux/macOS:

```bash
./build/jsruntime tests/tc1.js
```

Or with CMake:

```bash
cmake -S . -B build && cmake --build build
./build/jsruntime tests/tc1.js
```

File input uses standard `std::ifstream`:

```cpp
std::ifstream file(argv[1]);
```

Pipe from stdin (when no file argument is given):

```bat
type tests\tc1.js | build\jsruntime.exe
```

## Requirements

- **g++** with **C++14** support (MinGW on Windows, g++ on Linux/macOS)
- Optional: **CMake 3.16+**

### Build (MinGW / g++)

```bat
build.bat
```

### Build (CMake)

```bash
cmake -S . -B build
cmake --build build --config Release
```

## Demo examples

Interactive demos live in `demos/`:

| File | Shows |
|------|-------|
| `demo_if_else.js` | if / else if / else, modulo |
| `demo_for_loops.js` | for, nested for, while, star triangle |
| `demo_functions.js` | declarations, expressions, recursion, closures, arrows |
| `demo_arrays.js` | push, pop, splice, spread, reverse, join, sort |
| `demo_map_filter_reduce.js` | map, filter, reduce, find, some, every |

Run all demos:

```bat
run_demos.bat
```

Or one at a time:

```bat
build\jsruntime.exe demos\demo_map_filter_reduce.js
```

## Official test cases

| Test | Description | Expected output |
|------|-------------|-----------------|
| tc1 | Odd/even checker | `7 is Odd` |
| tc2 | Triangle pattern | 5 rows of `*` |
| tc3 | Armstrong number | `true` / `false` |
| tc4 | Array reverse + spread | Original + Reversed lines |
| tc5 | Palindrome check | `racecar is a Palindrome` |

Run with output verification:

```bat
run_tests.bat
```

Run with benchmark:

```powershell
powershell -File run_all_tests.ps1 -Benchmark
```

## Architecture

```
Source (.js)
    │
    ▼
 Lexer (tokenize)
    │
    ▼
 Parser (recursive descent → AST)
    │
    ▼
 Interpreter (evaluate AST, environments, closures)
    │
    ▼
 stdout (console.log)
```

### Modules

| File | Role |
|------|------|
| `src/lexer.cpp` | Tokenizes JS source (keywords, operators, literals) |
| `src/parser.cpp` | Builds AST from tokens |
| `src/interpreter.cpp` | Executes AST, builtins, native methods |
| `src/value.cpp` | Runtime values, environments, type coercion |
| `src/main.cpp` | CLI entry point (file arg or stdin) |

## Supported JavaScript features

- **Variables:** `let`, `const`, `var`
- **Types:** number, string, boolean, null, undefined, object, array, function
- **Operators:** arithmetic, comparison (`===`, `==`), logical, assignment, `**`, ternary
- **Control flow:** `if/else`, `switch`, `for`, `while`, `do...while`, `break`, `continue`, `return`
- **Functions:** declarations, expressions, arrow functions (`x => ...`, `(a, b) => ...`)
- **Arrays:** literals, spread (`[...arr]`), `push`, `pop`, `shift`, `unshift`, `slice`, `splice`, `concat`, `reverse`, `sort`, `join`, `map`, `filter`, `reduce`, `find`, `some`, `every`, `includes`, `indexOf`
- **Strings:** `split`, `replace`, `replaceAll`, `substring`, `slice`, `trim`, `toUpperCase`, `toLowerCase`, `includes`, `startsWith`, `endsWith`, `indexOf`
- **Objects:** literal syntax, property get/set
- **Builtins:** `console.log`, `Math` (`floor`, `random`, `pow`, `max`, `min`, …), `Date` (basic)
- **Closures:** lexical scoping with captured environments

## Edge-case test suite

Additional tests under `tests/edge/` cover patterns similar to hidden evaluation cases:

- `edge_switch.js` — switch/case + break
- `edge_loops.js` — while, do-while, for + continue
- `edge_hof.js` — map, filter, reduce, find, some, every + arrow functions
- `edge_strings.js` — string methods
- `edge_objects.js` — object properties
- `edge_coercion.js` — `==` vs `===`, ternary, `||`
- `edge_closures.js` — nested functions and mutable closure state
- `edge_arrays.js` — push/pop/shift/splice/spread
- `edge_math_date.js` — Math and Date

Expected outputs live in `tests/expected/` and are checked by `run_all_tests.ps1`.

## Performance notes

- Compiled with `-O3`
- Fast integer `toString` via `snprintf`
- Token vector pre-reserved from source size
- `std::ios::sync_with_stdio(false)` for faster console output

## Submission checklist

1. Push to Git: source, tests, demos, `CMakeLists.txt`, `build.sh`, `build.bat`, `README.md`
2. Do **not** commit `build/` (already in `.gitignore`)
3. After clone, build: `./build.sh` or `build.bat`
4. Verify: `./build/jsruntime tests/tc1.js` → `7 is Odd`
5. Judges run: `jsruntime test.js` — your binary must be named **`jsruntime`**

## License

Hackathon submission — use as needed for evaluation.
=======
# js-runtime-cpp
>>>>>>> 5b47bc91f344a7ed4ddc03f8843e720c632abbc3
