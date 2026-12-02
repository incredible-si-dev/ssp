# Engineering Task: Configurable CSV Comment Lines

## Context

This repository is a header-only C++17 CSV parser. Extend the existing parser with an opt-in facility for skipping physical comment lines. Preserve existing behavior for users who do not enable the new option.

This is an implementation task, not a redesign. Work within the existing public API and parser architecture. Do not add a third-party runtime dependency.

## Required public API

Add a setup option that accepts one or more comment marker characters:

```cpp
ss::parser<ss::comment<'#'>> parser{"data.csv"};
ss::parser<ss::comment<'#', ';'>> parser{"data.csv"};
```

The option must be usable with the parser's existing setup options and in any option order.

## Required behavior

1. **Opt-in and backward compatibility**
   - Comment handling is disabled unless the new option is supplied.
   - With no comment option, marker-prefixed lines remain ordinary CSV input.
   - Existing parser APIs and behavior must remain compatible.

2. **Comment recognition**
   - A physical line is a comment when its first physical character is one of the configured markers.
   - Recognition is exact: leading spaces or tabs prevent a line from being a comment, even when trimming is enabled.
   - A marker appearing later in an unquoted field is ordinary data.
   - A physical line consumed as a continuation of a quoted or escaped multiline field is data, even if its first character is a configured marker.

3. **Where comments are skipped**
   - Skip comments before the header and between data records.
   - The first non-comment physical line is the header unless the existing `ignore_header` option is enabled.
   - Header-related APIs (`raw_header()`, `header()`, `field_exists()`, and `use_fields()`) must operate on that first non-comment line.
   - The feature must work for both file input and in-memory buffer input.

4. **Interaction with existing options**
   - Work with `ignore_header`, `ignore_empty`, `trim`, quoting, escaping, and multiline parsing.
   - The order of setup options must not change behavior.
   - Empty physical lines remain records unless `ignore_empty` is enabled.

5. **Position and errors**
   - Skipped comments still count as physical input lines.
   - The parser's reported line number and byte position must remain consistent with the original input, including skipped comments.
   - Conversion and syntax errors after comments must report the correct physical line number.

6. **Line endings and end of input**
   - Support LF and CRLF input.
   - A final comment line without a trailing newline must be skipped cleanly.
   - Comment-only input must reach EOF cleanly.

7. **Invalid configurations**
   - A comment marker may not collide with a configured quote or escape character; reject such configurations at compile time.
   - A comment marker may not collide with the runtime CSV delimiter; reject such a parser configuration with `std::invalid_argument` during construction.

## Implementation and submission expectations

- Keep the implementation focused and consistent with the project's existing style.
- Update the modular headers and regenerate the single-header distribution so both interfaces behave identically.
- Add automated tests for the required behavior, including boundary cases and interactions with existing options.
- Document the new option and its semantics in the README.
- Do not weaken or remove existing tests to make the change pass.

## How the change will be evaluated

Evaluation will include:
- Compilation and execution with C++17.
- Existing regression tests and new behavior tests.
- Both modular-header and generated single-header usage.
- File and buffer input.
- Header handling, option interactions, multiline data, physical line/position accounting, and error reporting.
- Compile-time rejection of quote/escape conflicts and runtime rejection of delimiter conflicts.
- Generated-header consistency.

A solution that only filters lines before passing input to the parser, changes behavior when the option is absent, or treats marker-looking multiline continuation lines as comments is incomplete.
