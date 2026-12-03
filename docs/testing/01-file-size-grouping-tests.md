# 01 – File Size Grouping Tests

## 1. Testing Objective

Verify that dupfind correctly discovers regular files recursively, retrieves their sizes, and groups eligible files according to file size.

The tests also verify important scanner behaviours such as filtering, empty-file handling, and symbolic-link safety.

## 2. Test Environment

- Language: C++20
- Compiler: GCC 15.2.0
- Build System: CMake
- Platform: Ubuntu (WSL)
- Testing Framework: Project test executables with CTest

## 3. File Scanning and Grouping Test Cases

### Test 01 – Recursive Directory Scanning

**Input:** Files inside a test directory and its nested directories.

**Expected:** Eligible regular files inside nested directories should be discovered.

**Result:** Passed.

### Test 02 – File Size Retrieval

**Input:** Files containing different amounts of data.

**Expected:** Correct file sizes should be retrieved in bytes.

**Result:** Passed.

### Test 03 – Empty File

**Input:** An empty file containing 0 bytes.

**Expected:** The file should be accepted as a valid regular file with size 0 bytes when the minimum-size filter is zero.

**Result:** Passed.

### Test 04 – Same-Size Grouping

**Input:**
- `group_a.txt` – 11 bytes.
- `group_b.txt` – 11 bytes.

**Expected:** Both files should appear under the same file-size map key.

**Result:** Passed.

### Test 05 – Different-Size Grouping

**Input:** Files with sizes 0, 10, 11, 14 and 22 bytes.

**Expected:** Files with different sizes should appear under separate map keys.

**Result:** Passed.

## 4. Advanced Scanner Test Cases

### Test 06 – Minimum-Size Filter

**Input:** Files smaller than and larger than the configured minimum size.

**Expected:** Files below the minimum-size threshold should be skipped.

**Result:** Passed.

### Test 07 – Exclusion Pattern

**Input:** A directory containing files and a subdirectory matching an exclusion pattern.

**Expected:** Matching entries should be excluded from scanning.

**Result:** Passed.

### Test 08 – Symbolic Link Safety

**Input:** Symbolic-link files and symbolic-link directories.

**Expected:** Symbolic links should be skipped without following them.

**Result:** Passed.

### Test 09 – Inaccessible Subdirectory Isolation

**Input:** A directory tree containing an inaccessible nested directory.

**Expected:** A warning should be displayed, and scanning should continue with other accessible directories.

**Result:** Passed.

## 5. Manual Error-Handling Verification

The following behaviours were manually checked:

| Test | Expected Result | Status |
|---|---|---|
| Invalid directory path | Clear error message | Passed |
| Unreadable file | Warning and skip affected file | Passed |
| Inaccessible root directory | Scanning fails with an error | Passed |

These tests verify that filesystem errors do not always require the entire scan to terminate.

An inaccessible root directory is different from an inaccessible nested directory: the former prevents traversal from starting.

## 6. Build Verification

Commands:

```bash
cmake -S . -B build
cmake --build build
```

**Result:** Build successful.

## 7. Automated Test Suite Verification

The project currently contains two test executables:

- `tests/test_main.cpp` – 11 tests.
- `tests/test_advanced.cpp` – 9 tests.

Total automated tests: 20.

CTest command:

```bash
ctest --test-dir build --output-on-failure
```

**Observed Result:** Both test executables passed.

```text
100% tests passed, 0 tests failed out of 2
```

The two CTest entries represent test executables; the combined test cases inside them total 20.

## 8. Current Testing Limitations and Pending Tests

The following tests require additional verification:

- Empty-directory scanning.
- Large-file scanning with substantially larger test files.
- Additional filesystem error scenarios.
- Cross-platform scanner behaviour on Windows.
- Additional edge cases involving filesystem changes during scanning.

Tests should be marked as passed only after their execution and results have been recorded.

## 9. Overall Result

File discovery, file-size retrieval, size-based grouping, and the currently tested scanner behaviours are working as expected.

The automated test suites and manual error-handling checks provide coverage for the core scanning and grouping functionality.

**Testing Status:** File Size Grouping and Core Scanner Tests – Passed; additional edge-case verification pending.

## 10. Related Files

- `implementation/01-recursive-file-scanner.md`
- `implementation/02-file-size-grouping.md`
- `implementation/03-sha256-duplicate-detection.md`
- `02-automated-test-suite.md`

**Status:** Updated testing documentation