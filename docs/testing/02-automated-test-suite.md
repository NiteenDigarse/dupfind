# 02 – Automated Test Suite

## 1. Purpose

This document describes the automated testing system for dupfind.

The testing system validates the correctness and reliability of the duplicate-file detection engine, including file scanning, hashing, duplicate detection, content verification, and error handling.

## 2. Test Architecture

The project currently contains two automated test executables.

### Test Files

- `tests/test_main.cpp` – Contains the primary automated test runner and 11 test cases.
- `tests/test_advanced.cpp` – Contains 9 additional advanced test cases.
- `src/main.cpp` – Contains the application implementation.
- `include/dupfind.hpp` – Contains public declarations.
- Temporary test directories – Used by test programs to create isolated test files and directory structures.

### Test Execution Architecture

CMake builds both test executables and registers them with CTest.

CTest runs the registered test executables and reports their results.

## 3. Primary Test Suite

**Source:** `tests/test_main.cpp`

This test executable contains 11 test cases.

| Test | Purpose |
|---|---|
| File Size Grouping | Verify files are grouped by size |
| SHA-256 Hash | Verify hash correctness |
| Empty File Hash | Verify hashing of empty files |
| Duplicate Detection | Verify identical file detection |
| Empty Files | Verify empty-file duplicates |
| Nested Directories | Verify recursive scanning |
| Large Files | Verify streaming hash for large files |
| Different Content Same Size | Prevent false duplicate detection |
| Empty Directory | Verify empty directory handling |
| Single File | Verify no false duplicates |
| Invalid Directory | Verify invalid path handling |

## 4. Advanced Test Suite

**Source:** `tests/test_advanced.cpp`

This test executable contains 9 additional test cases.

| Test | Purpose |
|---|---|
| Identical Files | Verify detection of identical files |
| Different Content Same Size | Verify files with equal sizes but different contents are not duplicates |
| Identical Empty Files | Verify identical empty files are detected |
| Different File Sizes | Verify files with different sizes are not grouped as duplicates |
| Minimum Size Filter | Verify minimum-size filtering |
| Exclude Directory | Verify excluded directories are skipped |
| Symlink Safety | Verify symbolic links are not followed |
| Duplicate Detection Verification | Verify duplicate groups using content comparison |
| Inaccessible Subdirectory Isolation | Verify scanning continues after an inaccessible nested directory |

## 5. Running Tests

### Step 1 – Configure

```bash
cmake -S . -B build
```

### Step 2 – Build

```bash
cmake --build build
```

### Step 3 – Run Automated Tests

```bash
ctest --test-dir build --output-on-failure
```

CTest executes both registered test executables.

## 6. Current Test Results

The latest recorded automated test execution produced:

| Test Executable | Test Cases | Result |
|---|---:|---|
| `test_main.cpp` | 11 | Passed |
| `test_advanced.cpp` | 9 | Passed |
| **Total** | **20** | **Passed** |

Observed CTest summary:

```text
100% tests passed, 0 tests failed out of 2
```

The two CTest entries represent the two test executables, not the total number of individual test cases.

## 7. Additional Testing Areas

The following areas require further verification before the v1.0 release:

- Concurrent file modification during scanning and hashing.
- Additional filesystem iterator error scenarios.
- Additional permission-denied scenarios across supported platforms.
- Windows-specific filesystem behaviour.
- Large-file testing with substantially larger test data.
- JSON reporting edge cases.
- Special-character filename handling.
- Hash collision testability using controlled test inputs.

These areas should be tracked separately from the existing automated test results.

## 8. Testing Policy

All tests must be repeatable.

Temporary test files and directories should be cleaned automatically.

The test suite must never delete or modify user files outside its own temporary test directories.

Tests should use controlled input data and verify expected output or behaviour.

A test must only be marked as passed after it has actually been executed successfully.

## 9. Overall Status

The automated test infrastructure currently consists of two test executables containing 20 test cases.

Both executables have successfully passed the latest recorded CTest run.

Additional edge-case and cross-platform testing remains part of the v1.0 release verification process.

**Testing Status:** Automated Test Suite – 20 Tests Passed; Additional Edge-Case Testing Pending.

## 10. Related Files

- `01-file-size-grouping-tests.md`
- `03-duplicate-detection-and-verification-tests.md`
- `04-reporting-and-json-tests.md`
- `05-cli-and-error-handling-tests.md`

**Status:** Updated