# 05 — CLI and Error Handling Tests

**Project:** dupfind — Duplicate File Finder  
**Category:** Testing  
**Language:** C++20  
**Source File:** `src/main.cpp`  
**Feature:** Command-Line Interface and Error Handling

---

## 1. Objective

The purpose of these tests is to verify that dupfind correctly handles command-line arguments and filesystem errors.

Testing covers:

- Help command.
- Version command.
- Invalid directory paths.
- Invalid minimum-size values.
- Unknown command-line options.
- Missing option values.
- Unreadable files.
- Inaccessible directories.
- Symbolic link handling.
- CLI argument formats.

The objective is to provide clear error messages, isolate recoverable filesystem errors, and prevent unexpected application termination.

## 2. Help Command Test

**Purpose:** Verify that the application displays usage instructions.

Command:

```bash
./build/dupfind --help
```

Expected result:

- Application displays its usage syntax.
- Supported options are documented.
- Examples are displayed.
- Safety information is included.

**Status:** Manually verified earlier; retain as a CLI regression test.

## 3. Version Command Test

**Purpose:** Verify that the application displays its version.

Command:

```bash
./build/dupfind --version
```

Observed output:

```text
dupfind version 1.0.0
```

**Status:** Passed.

## 4. Invalid Directory Test

**Purpose:** Verify that an invalid directory path is handled correctly.

Command:

```bash
./build/dupfind nonexistent_directory
```

Expected result:

- Application reports that the directory cannot be accessed.
- Directory traversal does not proceed.
- Application exits with a non-zero status.

**Status:** Manually verified earlier; retain as a CLI regression test.

## 5. Invalid Minimum-Size Test

**Purpose:** Verify that invalid values supplied to `--min-size` are rejected.

Example command:

```bash
./build/dupfind cli_test_data --min-size invalid
```

Expected result:

- Application reports an invalid size value.
- Scanning does not start.
- Application exits with an error.

**Status:** Passed.

## 6. Unknown Option Test

**Purpose:** Verify that unsupported command-line options are rejected.

Command:

```bash
./build/dupfind cli_test_data --unknown
```

Expected error:

```text
Error: Unknown option: --unknown
```

The application must not silently ignore an unknown option.

**Status:** Passed.

## 7. Missing Option Value Test

**Purpose:** Verify that options requiring values report an error when the value is missing.

Examples:

```bash
./build/dupfind cli_test_data --min-size
```

```bash
./build/dupfind cli_test_data --exclude
```

Expected result:

- `--min-size` reports that a value is required.
- `--exclude` reports that a pattern is required.
- Scanning does not start.

**Status:** Pending explicit manual verification.

## 8. Unreadable File Test

**Purpose:** Verify that one unreadable file does not unnecessarily terminate the entire scan.

Test preparation:

```bash
printf '123456789012345678' > cli_test_data/unreadable.txt
chmod 000 cli_test_data/unreadable.txt
```

Run:

```bash
./build/dupfind cli_test_data
```

Restore permissions:

```bash
chmod 644 cli_test_data/unreadable.txt
```

Expected result:

- Application displays a warning for the inaccessible file.
- The affected file is skipped.
- Other accessible files continue to be processed.
- Remaining duplicate groups can still be detected.

Observed behavior:

- An unreadable file was skipped.
- The application continued scanning.
- Remaining duplicate groups were detected.

**Status:** Passed.

## 9. Inaccessible Root Directory Test

**Purpose:** Verify that the application reports an error when the root directory cannot be accessed.

Test preparation:

```bash
mkdir -p root_permission_test
printf 'test content' > root_permission_test/file.txt
chmod 000 root_permission_test
```

Run:

```bash
./build/dupfind root_permission_test
```

Restore permissions:

```bash
chmod 755 root_permission_test
```

Observed error:

```text
Error: Cannot start directory traversal: root_permission_test (Permission denied)
```

Expected result:

- Application reports that traversal cannot start.
- No successful scan report is generated.
- Application exits with an error.

**Status:** Passed.

## 10. Inaccessible Nested Directory Test

**Purpose:** Verify that an inaccessible nested directory is skipped without stopping the complete scan.

Expected behavior:

- Application displays a warning.
- Inaccessible subdirectory is skipped.
- Other accessible directories continue to be scanned.

Observed warning:

```text
Warning: Cannot access subdirectory; skipping: .../restricted (Permission denied)
```

The exact path depends on the test environment.

**Status:** Passed.

## 11. Symbolic Link Safety Test

**Purpose:** Verify that symbolic links are not followed by default.

Test data includes:

- Symbolic link to a regular file.
- Symbolic link to a directory.

Expected result:

- Symbolic links are ignored.
- Linked directories are not recursively scanned.
- Normal files remain discoverable.

**Status:** Passed in the advanced automated test suite.

## 12. CLI Argument Format Coverage

The application supports the following argument formats:

| Option | Supported format |
|---|---|
| Help | `--help` |
| Version | `--version` |
| Minimum size | `--min-size VALUE` |
| Minimum size | `--min-size=VALUE` |
| Exclusion | `--exclude PATTERN` |
| Exclusion | `--exclude=PATTERN` |
| JSON report | `--json FILE` |
| JSON report | `--json=FILE` |
| Positional-only arguments | `--` |

These formats should be included in CLI regression testing.

## 13. CLI Regression Test Commands

Run the following commands to check common CLI behavior:

```bash
./build/dupfind --help
./build/dupfind --version
./build/dupfind nonexistent_directory
./build/dupfind cli_test_data --min-size invalid
./build/dupfind cli_test_data --unknown
./build/dupfind cli_test_data --min-size
./build/dupfind cli_test_data --exclude
```

Additional argument-format checks:

```bash
./build/dupfind cli_test_data --min-size=1KB
./build/dupfind cli_test_data --exclude=backup
./build/dupfind cli_test_data --help
```

## 14. Automated Test Execution

Build:

```bash
cmake --build build
```

Run all registered tests:

```bash
ctest --test-dir build --output-on-failure
```

The automated test suite and manual CLI checks serve different purposes.

Passing CTest does not automatically mean every manual error-handling scenario has been tested.

## 15. Additional Tests Pending

| Test case | Status |
|---|---|
| Missing `--min-size` value | Pending explicit verification |
| Missing `--exclude` value | Pending explicit verification |
| Empty exclude pattern | Pending |
| Minimum-size numeric overflow | Pending |
| Very large minimum-size input | Pending |
| Path containing spaces | Pending |
| Windows permission behavior | Pending |
| Windows invalid path behavior | Pending |
| Windows symbolic link behavior | Pending |
| `--option=value` argument regression tests | Pending |
| Positional-only `--` argument regression test | Pending |

## 16. Key Takeaways

1. CLI arguments must be validated before scanning.
2. Unknown options must not be silently ignored.
3. Missing option values must produce clear errors.
4. Unreadable files should be isolated where possible.
5. Inaccessible root directories should produce a clear failure.
6. Inaccessible nested directories should be skipped where possible.
7. Symbolic links are not followed by default.
8. Manual tests and automated tests must be tracked separately.
9. CLI argument formats should be tested independently.
10. Error messages should help users understand what went wrong.

---

**Related Files:**

- `tests/02-automated-test-suite.md`
- `tests/03-duplicate-detection-and-verification-tests.md`
- `tests/04-reporting-and-json-tests.md`
- `implementation/01-recursive-file-scanner.md`
- `implementation/07-json-reporting.md`

**Status:** Core error-handling scenarios documented; additional CLI regression tests pending.