# 03 — Duplicate Detection and Verification Tests

**Project:** dupfind — Duplicate File Finder  
**Category:** Testing  
**Language:** C++20  
**Test Files:** `tests/test_main.cpp`, `tests/test_advanced.cpp`

---

## 1. Objective

The purpose of these tests is to verify that dupfind correctly identifies duplicate files based on their actual contents.

The tests cover:

- Identical files.
- Different contents with equal file sizes.
- Empty files.
- Different file sizes.
- Minimum file-size filtering.
- Excluded directories.
- Symbolic link safety.
- Byte-by-byte duplicate verification.
- Inaccessible subdirectory handling.

The goal is to prevent false duplicate detection and verify reliable filesystem scanning.

## 2. Existing Automated Test Coverage

The project currently has two test executables:

| Test executable | Individual test cases |
|---|---:|
| `dupfind_tests` | 11 |
| `dupfind_advanced_tests` | 9 |
| Total | 20 |

CTest runs both executables.

## 3. Duplicate Detection Tests

### Test 1 — Identical Files

**Purpose:** Verify that files with identical content are detected as duplicates.

Example:

```text
file1.txt → Hello World
file2.txt → Hello World
```

Expected result:

- Both files have equal sizes.
- Both files produce matching SHA-256 hashes.
- Byte-by-byte verification succeeds.
- One duplicate group is returned.

**Status:** Passed.

### Test 2 — Different Content with Same Size

**Purpose:** Ensure that equal file sizes do not cause false duplicate detection.

Example:

```text
file1.txt → Hello World
file2.txt → Hello There
```

Both files have the same size but different contents.

Expected result:

- Size prefilter allows both files as candidates.
- SHA-256 hashes differ.
- Files are not reported as duplicates.

**Status:** Passed.

### Test 3 — Identical Empty Files

**Purpose:** Verify duplicate detection for zero-byte files.

Example:

```text
empty1.txt → 0 bytes
empty2.txt → 0 bytes
```

Expected result:

- Both files are processed correctly.
- Their SHA-256 hashes match.
- Byte-by-byte verification succeeds.
- Both files are reported as duplicates.

**Status:** Passed.

### Test 4 — Different File Sizes

**Purpose:** Verify that files with different sizes are not grouped as possible duplicates.

Example:

```text
small.txt → 10 bytes
large.txt → 100 bytes
```

Expected result:

- Files are placed in different size groups.
- They are not compared as duplicate candidates.

**Status:** Passed.

## 4. Filtering Tests

### Test 5 — Minimum Size Filter

**Purpose:** Verify the `--min-size` filtering functionality.

Command:

```bash
./build/dupfind cli_test_data --min-size 1KB
```

Expected result:

- Files smaller than 1 KB are excluded.
- Files of at least 1 KB remain eligible for scanning.

**Status:** Passed.

### Test 6 — Exclude Directory

**Purpose:** Verify that excluded paths are not scanned.

Command:

```bash
./build/dupfind cli_test_data --exclude backup
```

Expected result:

- Files under matching excluded paths are ignored.
- Other eligible files continue to be scanned.

**Status:** Passed.

## 5. Filesystem Safety Tests

### Test 7 — Symbolic Link Safety

**Purpose:** Verify that symbolic links are not followed by default.

Test data includes:

- A symbolic link to a regular file.
- A symbolic link to a directory.

Expected result:

- Symbolic links are skipped.
- The scanner does not follow linked directories.

**Status:** Passed.

### Test 8 — Inaccessible Subdirectory Isolation

**Purpose:** Verify that an inaccessible nested directory does not stop scanning of other accessible directories.

Expected result:

- A warning is displayed for the inaccessible subdirectory.
- Other accessible directories continue to be scanned.
- The scan completes.

Observed warning:

```text
Warning: Cannot access subdirectory;
skipping: restricted (Permission denied)
```

**Status:** Passed.

### Additional Manual Test — Inaccessible Root Directory

**Purpose:** Verify that scanning fails clearly when the root directory cannot be accessed.

Commands:

```bash
mkdir -p root_permission_test
printf 'test content' > root_permission_test/file.txt
chmod 000 root_permission_test
./build/dupfind root_permission_test
chmod 755 root_permission_test
```

Expected result:

- Directory traversal cannot start.
- A clear permission error is reported.

Observed result:

```text
Error: Cannot start directory traversal:
root_permission_test (Permission denied)
```

**Status:** Passed.

## 6. Verification Tests

### Test 9 — Duplicate Detection Verification

**Purpose:** Verify that duplicate candidates are checked using actual file contents.

Expected result:

- Matching hashes alone are not treated as sufficient proof.
- Byte-by-byte verification determines whether files are identical.
- Only verified duplicate files are returned.

**Status:** Passed.

## 7. Large File and Streaming Verification

The project uses a 64 KB buffer for streaming file operations.

Large-file testing should verify:

- Files larger than the buffer are processed correctly.
- Multiple read operations produce the correct final SHA-256 digest.
- Duplicate detection works for large identical files.
- Memory usage does not grow with the complete file size.

The manual CLI test included two identical 2 KB files, which were correctly detected.

**Status:** 2 KB duplicate detection manually verified. Larger-than-buffer edge-case verification should be tracked separately until executed.

## 8. Test Execution

Build the project:

```bash
cmake --build build
```

Run all tests:

```bash
ctest --test-dir build --output-on-failure
```

Run the advanced test executable directly:

```bash
./build/dupfind_advanced_tests
```

## 9. Recorded Test Results

The advanced test executable reported:

```text
[PASS] Identical Files
[PASS] Different Content Same Size
[PASS] Identical Empty Files
[PASS] Different File Sizes
[PASS] Minimum Size Filter
[PASS] Exclude Directory
[PASS] Symlink Safety
[PASS] Duplicate Detection Verification
[PASS] Inaccessible Subdirectory Isolation

Passed: 9 Failed: 0 Skipped: 0
```

The existing test executable also passed all 11 individual tests.

CTest reported:

```text
100% tests passed, 0 tests failed out of 2
```

This means both test executables passed. It does not mean there were only two individual test cases.

## 10. Key Takeaways

1. Equal file sizes do not prove identical content.
2. Empty files must be handled correctly.
3. Minimum-size filtering must preserve the intended threshold.
4. Excluded directories must not be scanned.
5. Symbolic links must not be followed by default.
6. Inaccessible nested directories should be isolated where possible.
7. An inaccessible root directory should produce a clear error.
8. Byte-by-byte verification protects against false duplicate results.
9. Large-file testing must include files larger than the streaming buffer.

---

**Related Files:**

- `tests/01-file-size-grouping-tests.md`
- `tests/02-automated-test-suite.md`
- `implementation/03-sha256-duplicate-grouping.md`
- `implementation/04-byte-by-byte-file-verification.md`
- `implementation/05-hash-collision-handling.md`

**Status:** Existing test coverage documented; additional edge-case testing pending.