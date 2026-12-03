# 07 — JSON Reporting and Preflight Validation

**Project:** dupfind — Duplicate File Finder  
**Category:** Implementation  
**Language:** C++20  
**Source File:** `src/main.cpp`  
**Feature:** JSON Report Generation

---

## 1. Objective

dupfind supports JSON report generation through the `--json` command-line option.

JSON (JavaScript Object Notation) is a structured data format that allows applications to exchange and process information.

The purpose of JSON reporting is to make duplicate detection results usable by:

- Other programs
- Scripts
- Automation tools
- Data processing applications
- Future reporting interfaces

Unlike terminal output, JSON provides structured fields that software can parse.

## 2. Command-Line Usage

JSON reporting is requested using:

```bash
./build/dupfind cli_test_data --json fresh_report.json
```

Here:

- `cli_test_data` is the directory to scan.
- `--json` enables JSON report generation.
- `fresh_report.json` is the output file.

The application validates the requested output destination before scanning.

After scanning and duplicate detection, it prints the human-readable report and generates the requested JSON report.

## 3. JSON Report Structure

The report contains the following top-level fields:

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

### Field Responsibilities

| Field | Purpose |
|---|---|
| schema_version | Version of the JSON report structure |
| application | Application name |
| version | Application version |
| scan_directory | Directory that was scanned |
| summary | Overall scan statistics |
| duplicates | Verified duplicate groups |

## 4. Summary Object

Example:

```json
{
    "files_discovered": 7,
    "total_bytes_discovered": 4183,
    "duplicate_groups": 2,
    "duplicate_files": 5,
    "reclaimable_bytes": 2084,
    "reclaimable_human": "2.04 KiB"
}
```

### Field Explanation

- `files_discovered`: Number of successfully sized regular files that passed the configured scan filters.
- `total_bytes_discovered`: Total bytes represented by the discovered-file count.
- `duplicate_groups`: Number of verified duplicate groups.
- `duplicate_files`: Number of files belonging to duplicate groups.
- `reclaimable_bytes`: Estimated potentially reclaimable storage in bytes.
- `reclaimable_human`: Human-readable representation of the estimate.

Files skipped because of inaccessible paths, filesystem errors, symbolic-link handling, or configured filters are not included in the discovered-file count.

## 5. Duplicate Group Object

Each duplicate group contains:

```json
{
    "sha256": "example_sha256_digest",
    "file_size_bytes": 18,
    "reclaimable_bytes": 36,
    "files": [
        "cli_test_data/small2.txt",
        "cli_test_data/small1.txt",
        "cli_test_data/backup/copy.txt"
    ]
}
```

### Field Explanation

| Field | Purpose |
|---|---|
| sha256 | SHA-256 digest of the verified content |
| file_size_bytes | Size of each file in the group |
| reclaimable_bytes | Estimated storage from retaining one copy |
| files | Paths of verified duplicate files |

The SHA-256 field contains the original digest, not any internal collision-group suffix.

## 6. Report Schema Versioning

The report includes:

```json
"schema_version": 1
```

This identifies the structure of the JSON report.

If the report format changes incompatibly in the future, the schema version can be incremented.

The application version and report schema version represent different things:

- Application version identifies the dupfind release.
- Schema version identifies the JSON structure.

This distinction helps external applications handle future report formats.

## 7. JSON Escaping

File paths and other strings may contain special characters.

Examples include:

- Double quotes
- Backslashes
- Newline characters
- Tabs
- Other control characters

These characters must be escaped correctly when writing JSON.

For example, a quote inside a JSON string must be represented using `\"`.

The current implementation provides a JSON escaping function that:

- Escapes double quotes.
- Escapes backslashes.
- Handles common control characters such as newline, carriage return, and tab.
- Converts remaining control characters below `0x20` into `\u00XX` escape sequences.
- Preserves other bytes.

### UTF-8 Consideration

The implementation preserves non-control bytes and assumes that path strings contain valid UTF-8.

It does not validate or normalize arbitrary invalid UTF-8 byte sequences.

This is relevant because POSIX filenames can contain byte sequences that are not valid UTF-8.

### Verification Status

The JSON output was successfully parsed using Python's JSON parser.

However, this does not prove that every possible special-character filename is handled correctly.

Dedicated tests are still required for:

- Double quotes in filenames.
- Backslashes in filenames.
- Newline characters.
- Tab characters.
- Other control characters.
- Non-UTF-8 filename behaviour on supported platforms.

Do not mark these tests as passed until they have been executed.

## 8. JSON Output Preflight Validation

Generating a report should not accidentally overwrite an existing file.

Therefore, dupfind validates the requested JSON destination before starting the directory scan.

The preflight validation checks:

1. Whether the destination already exists.
2. Whether the parent directory can be accessed.
3. Whether the parent path is actually a directory.
4. Whether the destination is an existing filesystem entry.
5. Whether the destination is a symbolic link, including a dangling symbolic link.

The implementation uses `fs::symlink_status()` for destination checking so that a dangling symbolic link is not mistaken for a nonexistent destination.

If validation fails, the application reports an error and stops before scanning.

### Existing File Example

Command:

```bash
./build/dupfind cli_test_data --json protected.json
```

Expected error:

```text
Error: JSON report path already exists; refusing to overwrite: protected.json
```

The existing report must remain unchanged.

### Missing Parent Directory Example

Command:

```bash
./build/dupfind cli_test_data --json missing_folder/report.json
```

Expected error:

```text
Error: Cannot access JSON report directory:
missing_folder (No such file or directory)
```

The application must not start scanning.

## 9. Why Validate Before Scanning?

Scanning a directory may require reading and hashing many files.

If the requested output path is invalid, performing the scan first wastes time.

Preflight validation provides:

- Faster failure for invalid destinations.
- Better user experience.
- Protection against accidental overwrite.
- Less unnecessary filesystem work.

## 10. Second Validation Before Writing

The destination is checked again immediately before report creation.

Why?

Another process could create the destination after the initial preflight check.

Checking again reduces this risk.

However, a check followed by a separate file-creation operation still has a time-of-check/time-of-use (TOCTOU) race.

The current implementation opens the output file using binary and truncation modes after the second validation.

A stronger no-overwrite guarantee requires an atomic create-new operation supported by the target platform.

This remains an important implementation consideration for cross-platform reliability.

## 11. Manual Testing

The following tests have been performed.

### Test 1 — Existing File Protection

Command:

```bash
./build/dupfind cli_test_data --json protected.json
```

Observed result:

```text
Error: JSON report path already exists; refusing to overwrite: protected.json
```

The existing file was checked afterward:

```bash
wc -c protected.json
cat protected.json
```

Observed:

```text
17 protected.json
DO NOT OVERWRITE
```

**Result:** Passed.

### Test 2 — Missing Parent Directory

Command:

```bash
./build/dupfind cli_test_data --json missing_folder/report.json
```

Observed result:

```text
Error: Cannot access JSON report directory:
missing_folder (No such file or directory)
```

Scanning did not start.

**Result:** Passed.

### Test 3 — Valid JSON Report Generation

Command:

```bash
./build/dupfind cli_test_data --json fresh_report.json
```

Observed result:

```text
Scan completed successfully.
JSON report written to: fresh_report.json
```

**Result:** Passed.

### Test 4 — JSON Parsing

Command:

```bash
python3 -m json.tool fresh_report.json
```

The command successfully parsed and displayed the complete JSON document.

**Result:** Passed.

## 12. Observed Report Results

The manual test produced:

| Metric | Observed value |
|---|---:|
| Files discovered | 7 |
| Total discovered bytes | 4183 |
| Duplicate groups | 2 |
| Duplicate files | 5 |
| Reclaimable bytes | 2084 |
| Human-readable estimate | 2.04 KiB |

The results matched the duplicate groups displayed in the terminal report.

## 13. Read-Only Safety

JSON reporting only writes the requested report file.

It does not modify or delete scanned files.

The recoverable storage field is an estimate based on retaining one copy of each verified duplicate group.

dupfind does not automatically remove duplicate files.

## 14. Important Limitations and Future Verification

The following items should receive additional testing before v1.0 release:

1. Special-character filename escaping.
2. Empty-directory JSON report.
3. Invalid output destinations.
4. Destination path that is a regular file rather than a directory.
5. Dangling symbolic-link destination behaviour.
6. Cross-platform path behaviour on Windows.
7. Atomic no-overwrite file creation to reduce race conditions.
8. Empty duplicate results must produce a valid JSON report with an empty `duplicates` array.
9. Non-UTF-8 filename behaviour on POSIX systems.

Do not consider these items verified until the corresponding tests are performed.

## 15. Key Takeaways

1. JSON reporting makes results machine-readable.
2. `schema_version` identifies the report structure.
3. Application version and schema version are separate.
4. JSON strings require correct escaping.
5. Existing report files must not be overwritten.
6. Output destinations are validated before scanning.
7. Destination validation is repeated before writing.
8. Dangling symbolic links are checked using `symlink_status()`.
9. JSON parsing should be tested independently.
10. Report generation must preserve dupfind's read-only scanning behavior.

---

**Related Files:**

- `implementation/06-human-readable-reporting.md`
- `implementation/05-hash-collision-handling.md`
- `concepts/07-dupfind_concept_notes.md`

**Status:** Implemented; initial manual tests passed. Additional edge-case verification pending.