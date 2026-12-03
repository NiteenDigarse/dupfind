# 04 — Reporting and JSON Tests

**Project:** dupfind — Duplicate File Finder  
**Category:** Testing  
**Language:** C++20  
**Source File:** `src/main.cpp`  
**Feature:** Human-Readable and JSON Reporting

---

## 1. Objective

The purpose of these tests is to verify that dupfind generates correct reports and safely handles JSON output destinations.

Testing covers:

- Human-readable terminal reports.
- Duplicate group information.
- Scan summary calculations.
- JSON report generation.
- JSON structure and parsing.
- Existing-file overwrite protection.
- Invalid output directory handling.
- Preflight validation before scanning.

## 2. Human-Readable Report Test

**Purpose:** Verify that duplicate detection results are displayed correctly in the terminal.

Command:

```bash
./build/dupfind cli_test_data
```

Observed results:

```text
========== DUPLICATE FILES ==========

Group 1
SHA-256: b40fce434e89849109084ef4c3d9bffaa793cfc6d8df8bc5a0e3d504c9fa36da
File size: 18 B
Recoverable: 36 B

Group 2
SHA-256: e5a00aa9991ac8a5ee3109844d84a55583bd20572ad3ffcd42792f3c36b183ad
File size: 2.00 KiB
Recoverable: 2.00 KiB
```

**Expected result:**

- Duplicate groups are displayed.
- SHA-256 digests are displayed.
- File sizes use readable units.
- File paths are displayed under their groups.

**Status:** Passed.

## 3. Scan Summary Test

**Purpose:** Verify the summary statistics displayed after scanning.

Observed output:

```text
========== SCAN SUMMARY ==========

Files discovered: 7
Duplicate groups: 2
Files in duplicate groups: 5
Potentially recoverable storage: 2.04 KiB
```

Expected values:

| Metric | Expected |
|---|---:|
| Files discovered | 7 |
| Duplicate groups | 2 |
| Files in duplicate groups | 5 |
| Reclaimable bytes | 2084 |

The reclaimable storage is an estimate assuming one copy is retained from each duplicate group.

**Status:** Passed.

## 4. JSON Report Generation Test

**Purpose:** Verify that the application successfully creates a JSON report.

Command:

```bash
./build/dupfind cli_test_data --json fresh_report.json
```

Observed result:

- The scan completes successfully.
- The human-readable report is printed to the terminal.
- `fresh_report.json` is created.
- The JSON report contains scan metadata, summary statistics and duplicate groups.

Abbreviated final output:

```text
Scan completed successfully.
JSON report written to: fresh_report.json
```

**Status:** Passed.

## 5. JSON Structure Test

**Purpose:** Verify that the generated JSON contains the expected fields.

Expected top-level fields:

```json
{
    "schema_version": 1,
    "application": "dupfind",
    "version": "1.0.0",
    "scan_directory": "cli_test_data",
    "summary": {},
    "duplicates": []
}
```

Expected summary fields:

- `files_discovered`
- `total_bytes_discovered`
- `duplicate_groups`
- `duplicate_files`
- `reclaimable_bytes`
- `reclaimable_human`

Expected duplicate group fields:

- `sha256`
- `file_size_bytes`
- `reclaimable_bytes`
- `files`

The generated report was inspected and contained these fields.

**Status:** Passed.

## 6. JSON Parsing Test

**Purpose:** Verify that the generated report is syntactically valid JSON.

Command:

```bash
python3 -m json.tool fresh_report.json
```

Observed result:

- Python successfully parsed the JSON.
- The complete formatted JSON document was displayed.
- No parsing error occurred.

**Status:** Passed.

## 7. Existing JSON File Protection Test

**Purpose:** Ensure that an existing report file is not overwritten.

Test preparation:

```bash
printf 'DO NOT OVERWRITE\n' > protected.json
wc -c protected.json
```

Expected initial file size:

```text
17 protected.json
```

Command:

```bash
./build/dupfind cli_test_data --json protected.json
```

Observed error:

```text
Error: JSON report path already exists; refusing to overwrite: protected.json
```

After the application exited:

```bash
wc -c protected.json
cat protected.json
```

Observed result:

```text
17 protected.json
DO NOT OVERWRITE
```

The original file size and contents remained unchanged.

**Status:** Passed.

## 8. Preflight Validation Test

**Purpose:** Verify that invalid JSON destinations are rejected before scanning begins.

Command:

```bash
./build/dupfind cli_test_data --json protected.json
```

Observed output:

```text
Error: JSON report path already exists; refusing to overwrite: protected.json
```

Important observations:

- No scanning output was displayed.
- `Scanning: cli_test_data` was not displayed.
- The scan did not start.
- The existing destination was rejected during initial preflight validation.

The implementation also performs a second destination validation immediately before opening the JSON output file.

**Status:** Passed.

## 9. Missing Output Directory Test

**Purpose:** Verify that the application handles a nonexistent parent directory.

Command:

```bash
./build/dupfind cli_test_data --json missing_folder/report.json
```

Observed error:

```text
Error: Cannot access JSON report directory:
missing_folder (No such file or directory)
```

Expected result:

- Application reports the missing directory.
- JSON report is not created.
- Scanning does not start.

**Status:** Passed.

## 10. Additional Tests and Limitations

The following cases still need separate verification:

| Test case | Status |
|---|---|
| Empty-directory JSON report | Pending |
| Filename containing spaces | Pending |
| Filename containing double quotes | Pending |
| Filename containing backslashes | Pending |
| Filename containing control characters | Pending |
| Output path whose parent is a regular file | Pending |
| Dangling symbolic link as output destination | Pending verification |
| Windows JSON path behaviour | Pending |
| Non-UTF-8 filename behaviour on POSIX | Pending |

### Known Implementation Limitation

The current implementation validates the destination before scanning and immediately before opening the output file.

However, validation and file creation are separate operations.

A time-of-check/time-of-use (TOCTOU) race remains possible.

Atomic no-overwrite file creation is not currently implemented and remains a potential future improvement.

These tests and limitations must not be marked as resolved until appropriate verification or implementation changes have been completed.

## 11. Test Execution Commands

Build:

```bash
cmake --build build
```

Run automated tests:

```bash
ctest --test-dir build --output-on-failure
```

Generate a JSON report:

```bash
./build/dupfind cli_test_data --json fresh_report.json
```

Validate JSON:

```bash
python3 -m json.tool fresh_report.json
```

## 12. Key Takeaways

1. Human-readable reports display verified duplicate groups.
2. Summary statistics must match the detected files and groups.
3. JSON reports must contain the expected schema.
4. Generated JSON must be parseable.
5. Existing output files must not be overwritten.
6. Invalid destinations must be rejected before scanning.
7. Destination validation is repeated immediately before writing.
8. Recoverable storage remains an estimate.
9. Special-character and cross-platform tests remain pending.
10. Atomic no-overwrite creation is not currently implemented.

---

**Related Files:**

- `tests/01-file-size-grouping-tests.md`
- `tests/02-automated-test-suite.md`
- `tests/03-duplicate-detection-and-verification-tests.md`
- `implementation/06-human-readable-reporting.md`
- `implementation/07-json-reporting.md`

**Status:** Initial reporting tests passed; additional edge-case tests pending.