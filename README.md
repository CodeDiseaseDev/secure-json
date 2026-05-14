# sjson

`sjson` is a small, security-focused JSON parser written in modern C++.

It is designed around predictable parsing, explicit limits, arena-backed allocation, clear diagnostics, and strict validation behavior. The project was built as a low-level systems programming exercise with an emphasis on correctness, performance, memory control, and robust handling of hostile or malformed input.

At a glance:

- Written in modern C++
- No heavyweight runtime dependencies
- Arena-backed memory allocation
- Configurable parser and lexer limits
- Optional duplicate-key rejection
- JSONTestSuite-style validation support
- Human-readable parse error diagnostics
- Designed for secure parsing of untrusted JSON input

---

## Project Summary

`sjson` is a custom JSON parser built from scratch in C++.

The goal of the project is not simply to parse JSON, but to explore how a real parser should be structured when correctness, memory ownership, and malicious input handling matter. The parser includes a dedicated lexer, parser, arena allocator, JSON value model, string decoding logic, configurable parse limits, and diagnostic error reporting.

This project demonstrates practical systems-level C++ skills including:

- Lexical analysis and recursive descent parsing
- Manual memory management using a custom arena allocator
- Designing compact AST-style data structures
- Handling string escaping and Unicode edge cases
- Defending against excessive nesting and oversized inputs
- Implementing configurable parser limits
- Building reusable library-style C++ APIs
- Writing test runners and performance benchmarks
- Diagnosing parser failures with source spans and error messages

---

## Why This Project Exists

JSON parsers look simple from the outside, but the tricky parts live in the details:

- What happens when the input is deeply nested?
- Are duplicate object keys allowed?
- Are invalid UTF-8 bytes accepted?
- Are string and number token size limits enforced?
- Can malformed Unicode escapes bypass duplicate-key checks?
- Are parser error locations accurate and safe?
- Can the parser reject malicious input without excessive allocation?

`sjson` is an attempt to answer those questions directly with a parser that is intentionally explicit about its behavior.

---

## Current Status

`sjson` currently supports parsing standard JSON values including:

- Objects
- Arrays
- Strings
- Numbers
- Booleans
- Null

It also includes support for:

- Configurable maximum nesting depth
- Configurable maximum object members
- Configurable maximum array items
- Configurable maximum string token size
- Configurable maximum number token size
- Optional UTF-8 BOM handling
- Optional raw UTF-8 handling
- Optional duplicate-key rejection
- Arena-backed storage for parsed values
- Source-position-aware parse errors
- Pretty diagnostic printing

The parser has been tested against a JSON test corpus with implementation-defined UTF-16 cases skipped when UTF-8-only behavior is intended.

Example test output:

```txt
318 (3 skipped) tests passed out of 318
````

---

## Example Diagnostic Output

`sjson` includes a small diagnostic printer for parse errors.

Example:

```txt
error: unexpected token
  --> 1:6  byte 5
  |
1 | {"a":}
  |      ^
```

This makes parser failures easier to debug during development, fuzzing, and test-suite work.

---

## Example Usage

```cpp
#include <array>
#include <cstddef>
#include <iostream>
#include <string_view>

#include <sjson/parser.hpp>
#include <sjson/arena.hpp>
#include <sjson/json_document.hpp>
#include <sjson/parse_error.hpp>

int main() {
  constexpr std::string_view source = R"({
    "name": "sjson",
    "secure": true,
    "version": 1
  })";

  std::array<std::byte, 1024 * 1024> buffer{};
  sjson::arena memory(buffer.data(), buffer.size());

  sjson::parse_options options{
    .limits = {
      .max_depth = 512,
      .max_object_members = 64,
      .max_array_items = 128,
      .max_string_bytes = 4096,
      .max_number_bytes = 1024,
    },
    .lexer = {
      .max_string_bytes = 4096,
      .max_number_bytes = 1024,
      .allow_raw_utf8 = true,
      .allow_utf8_bom = true,
    },
    .reject_duplicate_keys = true
  };

  sjson::json_document document;
  sjson::parser parser(source, options, memory);

  sjson::parser_result result = parser.parse(document);

  if (!result.success) {
    sjson::print_error(source, result);
    return 1;
  }

  std::cout << "JSON parsed successfully\n";
  return 0;
}
```

---

## Design Goals

### Security-oriented parsing

`sjson` is designed to handle untrusted input safely by making parser limits explicit.

Supported limits include:

```cpp
sjson::parse_options options{
  .limits = {
    .max_depth = 512,
    .max_object_members = 64,
    .max_array_items = 128,
    .max_string_bytes = 4096,
    .max_number_bytes = 1024,
  }
};
```

These limits help prevent inputs that attempt to exhaust stack, CPU, or memory resources.

### Arena-backed allocation

Parsed JSON values are stored using a caller-provided arena.

This gives the caller control over:

* Maximum memory available to the parser
* Allocation lifetime
* Reset/reuse behavior
* Avoiding many small heap allocations

Example:

```cpp
std::array<std::byte, 1024 * 1024> buffer{};
sjson::arena memory(buffer.data(), buffer.size());
```

### Explicit parser result

Parsing returns a structured result instead of throwing exceptions.

```cpp
sjson::parser_result result = parser.parse(document);

if (!result.success) {
  sjson::print_error(source, result);
}
```

This makes parsing suitable for performance-sensitive or low-level code where exceptions may be undesirable.

### Duplicate-key handling

JSON technically allows duplicate object keys depending on parser interpretation, but duplicate keys can cause security issues when different systems interpret the same JSON differently.

`sjson` supports optional duplicate-key rejection:

```cpp
.reject_duplicate_keys = true
```

This is useful for security-sensitive parsing where ambiguous objects should be rejected.

---

## Library Structure

Typical project layout:

```txt
include/
  sjson/
    arena.hpp
    arena_vector.hpp
    json_array.hpp
    json_document.hpp
    json_member.hpp
    json_number.hpp
    json_object.hpp
    json_string.hpp
    json_value.hpp
    lexer.hpp
    parse_error.hpp
    parse_error_code.hpp
    parser.hpp
    parser_result.hpp

src/
  arena.cpp
  lexer/
    lexer.cpp
  parser/
    parser.cpp
  string_decoder.cpp
```

The exact file layout may change as the project evolves.

---

## Core Components

### Lexer

The lexer converts raw input bytes into JSON tokens.

Responsibilities include:

* Reading punctuation tokens
* Reading strings
* Reading numbers
* Handling whitespace
* Handling EOF
* Enforcing token size limits
* Rejecting invalid token forms

### Parser

The parser consumes tokens and builds a JSON document.

Responsibilities include:

* Parsing objects and arrays
* Parsing primitive values
* Enforcing nesting depth limits
* Enforcing object member limits
* Enforcing array item limits
* Optionally rejecting duplicate object keys
* Producing structured error results

### Arena

The arena provides fixed-size memory storage for parsed JSON data.

This keeps allocation behavior predictable and avoids spreading parsed values across many heap allocations.

### JSON Value Model

`sjson` stores parsed values using a compact tagged representation.

Example recursive value types include:

* `json_type::object`
* `json_type::array`
* `json_type::string`
* `json_type::number`
* `json_type::boolean`
* `json_type::null`

---

## Parser Options

### `parse_options`

```cpp
sjson::parse_options options{
  .limits = {
    .max_depth = 512,
    .max_object_members = 64,
    .max_array_items = 128,
    .max_string_bytes = 4096,
    .max_number_bytes = 1024,
  },
  .lexer = {
    .max_string_bytes = 4096,
    .max_number_bytes = 1024,
    .allow_raw_utf8 = true,
    .allow_utf8_bom = true,
  },
  .reject_duplicate_keys = true
};
```

### `max_depth`

Controls the maximum allowed nesting depth for arrays and objects.

This prevents inputs like:

```json
[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]
```

from causing excessive recursion.

### `max_object_members`

Controls how many key/value members a single object may contain.

### `max_array_items`

Controls how many items a single array may contain.

### `max_string_bytes`

Controls the maximum size of a string token.

### `max_number_bytes`

Controls the maximum size of a number token.

### `allow_raw_utf8`

Controls whether raw UTF-8 bytes are accepted in strings.

When enabled, raw UTF-8 should still be validated. Invalid byte sequences should be rejected.

### `allow_utf8_bom`

Controls whether an optional UTF-8 BOM is accepted at the start of input.

### `reject_duplicate_keys`

Controls whether objects with duplicate keys are rejected.

Example rejected input when enabled:

```json
{
  "name": "first",
  "name": "second"
}
```

---

## Error Codes

`sjson` reports parser failures using `parse_error_code`.

Current error categories include:

```cpp
enum class parse_error_code {
  none,
  unexpected_token,
  unexpected_end,
  invalid_token,
  max_depth_exceeded,
  max_object_members_exceeded,
  max_array_items_exceeded,
  out_of_memory,
  duplicate_key,
  string_decode_failed
};
```

These codes are designed to be simple enough for programmatic handling while still being useful for diagnostics.

---

## Printing Parse Errors

```cpp
if (!result.success) {
  sjson::print_error(source, result);
}
```

Example output:

```txt
error: duplicate object key
  --> example.json:4:5  byte 42
  |
4 |     "name": "bob"
  |     ^~~~~~
```

The error printer supports:

* Line and column reporting
* Byte offset reporting
* Source-line display
* Caret diagnostics
* Optional color output
* Optional source name display

---

## Building

This project uses CMake.

```bash
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug -j
```

Run the test or benchmark executable:

```bash
./cmake-build-debug/secure_json
```

Project-specific target names may vary depending on the current CMake configuration.

---

## Adding `sjson` to Another Project

Once this repository is hosted on GitHub, it can be added to another CMake project using a Git submodule.

From the consuming project:

```bash
git submodule add git@github.com:CodeDiseaseDev/secure-json.git external/sjson
git submodule update --init --recursive
```

Then in the consuming project's `CMakeLists.txt`:

```cmake
add_subdirectory(external/sjson)

target_link_libraries(MyApp PRIVATE sjson::sjson)
```

The `sjson` repository should expose a CMake library target similar to:

```cmake
add_library(sjson
  src/arena.cpp
  src/lexer/lexer.cpp
  src/parser/parser.cpp
  src/string_decoder.cpp
)

target_include_directories(sjson
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(sjson PUBLIC cxx_std_20)

add_library(sjson::sjson ALIAS sjson)
```

---

## Performance Testing

`sjson` can be benchmarked by repeatedly parsing a preloaded JSON corpus and measuring parse operations per second.

Example benchmark output:

```txt
parses/sec: 22836 | MB/s: 23.9726 | parses: 22837 | passed: 20192 | skipped: 2501 | failed: 0
```

For accurate parser benchmarking:

* Preload files into memory before timing
* Do not benchmark filesystem reads
* Reuse arena memory where possible
* Avoid zeroing large buffers inside the hot loop unless required
* Separate correctness validation from performance timing
* Build in release mode for realistic numbers

Example release build:

```bash
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release -j
./cmake-build-release/secure_json
```

---

## Testing

`sjson` has been tested against a JSON corpus containing valid, invalid, and implementation-defined files.

The expected convention is:

```txt
y_*.json  must parse successfully
n_*.json  must be rejected
i_*.json  implementation-defined behavior
```

Implementation-defined tests may be skipped depending on the parser policy. For example, UTF-16 encoded JSON files may be skipped if `sjson` is intentionally UTF-8-only.

Example result:

```txt
318 (3 skipped) tests passed out of 318
```

---

## Security Notes

`sjson` is designed with security in mind, but it should still be treated as experimental unless audited and fuzzed thoroughly.

Important security-sensitive areas include:

* UTF-8 validation
* Unicode escape decoding
* Surrogate pair handling
* Duplicate key canonicalization
* Token size limit enforcement
* Arena allocation failure behavior
* Integer overflow in span and allocation arithmetic
* Deep nesting and recursion limits
* Number parsing edge cases

Recommended validation tools:

```txt
ASAN
UBSAN
Fuzzing
JSONTestSuite
Static analysis
Manual code review
```

Suggested sanitizer build:

```bash
cmake -S . -B cmake-build-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"

cmake --build cmake-build-asan -j
./cmake-build-asan/secure_json
```

---

## Duplicate Key Policy

Duplicate JSON keys can be dangerous in security-sensitive software.

For example:

```json
{
  "role": "user",
  "role": "admin"
}
```

Different parsers may interpret this differently:

* First key wins
* Last key wins
* Both keys are preserved
* Input is rejected

`sjson` can reject duplicate keys when configured with:

```cpp
.reject_duplicate_keys = true
```

For robust duplicate-key detection, keys must be compared in their decoded canonical form. This means these keys should be treated as equivalent:

```json
{
  "a": 1,
  "\u0061": 2
}
```

---

## Unicode Handling

JSON strings may include Unicode escapes:

```json
"\u0041"
```

which represents:

```txt
A
```

Characters outside the Basic Multilingual Plane are represented using UTF-16 surrogate pairs:

```json
"\uD83D\uDE00"
```

which represents:

```txt
😀
```

A strict decoder should:

* Combine valid surrogate pairs
* Reject lone high surrogates
* Reject lone low surrogates
* Reject invalid Unicode scalar values
* Reject malformed raw UTF-8 when raw UTF-8 is enabled

---

## Example Recursive Printer

A simple recursive printer can be useful while debugging parsed values:

```cpp
void print_indent(int depth) {
  for (int i = 0; i < depth; ++i) {
    std::cout << "  ";
  }
}

void print_recursion(const sjson::json_value* value, int depth = 0) {
  if (value == nullptr) {
    print_indent(depth);
    std::cout << "<null value pointer>\n";
    return;
  }

  switch (value->type) {
    case sjson::json_type::object: {
      std::cout << "{\n";

      for (std::uint32_t i = 0; i < value->object_value.count; ++i) {
        const auto& member = value->object_value.members[i];

        print_indent(depth + 1);
        std::cout << member.key.raw_unquoted() << ": ";

        print_recursion(&member.value, depth + 1);
      }

      print_indent(depth);
      std::cout << "}\n";
      break;
    }

    case sjson::json_type::array: {
      std::cout << "[\n";

      for (std::uint32_t i = 0; i < value->array_value.count; ++i) {
        print_indent(depth + 1);
        std::cout << "- ";

        print_recursion(&value->array_value.values[i], depth + 1);
      }

      print_indent(depth);
      std::cout << "]\n";
      break;
    }

    case sjson::json_type::null:
      std::cout << "null\n";
      break;

    case sjson::json_type::boolean:
      std::cout << (value->bool_value ? "true" : "false") << "\n";
      break;

    case sjson::json_type::string:
      std::cout << '"' << value->string_value.raw_unquoted() << '"' << "\n";
      break;

    default:
      std::cout << "<value>\n";
      break;
  }
}
```

---

## Roadmap

Potential future improvements:

* More complete fuzzing harness
* CTest integration
* Continuous integration
* Better release-mode benchmarks
* More precise parse error spans
* Optional checked accessors for arrays and objects
* Fully canonical key comparison for duplicate rejection
* More detailed number parsing APIs
* Package manager support
* Single-header distribution option
* Documentation site or generated API docs

---

## License

License not yet specified.

Before publishing or using this library in other projects, add a license such as MIT, Apache-2.0, or BSD-2-Clause.

---

## Author

Created by Deacon Taylor.

`sjson` is a personal C++ systems project focused on parser implementation, secure input handling, and low-level library design.
