# 06 — Human-Readable Reporting

**Project:** dupfind — Duplicate File Finder  
**Category:** Implementation  
**Language:** C++20  
**Source File:** `src/main.cpp`  
**Feature:** Terminal Report Generation

---

## 1. Objective

After scanning files and identifying verified duplicate groups, dupfind presents the results in a human-readable format.

The purpose of reporting is to help users understand:

- Which files are duplicates.
- Which duplicate group each file belongs to.
- The SHA-256 digest of the group.
- The size of each file.
- The estimated recoverable storage.
- The overall scan summary.

The report must be clear, structured, and easy to read in a terminal.

## 2. Reporting Flow

```text
Directory Scanning
       |
       v
File Size Grouping
       |
       v
SHA-256 Hashing
       |
       v
Content Verification
       |
       v
Verified Duplicate Groups
       |
       v
Human-Readable Report
       |
       v
Scan Summary
```

Reporting happens after duplicate detection has completed.

## 3. Duplicate Group Information

Each verified duplicate group contains:

1. Group number.
2. SHA-256 digest.
3. File size.
4. Estimated recoverable storage.
5. Paths of duplicate files.

Example:

```text
Group 1
SHA-256: b40fce434e89849109084ef4c3d9bffaa793cfc6d8df8bc5a0e3d504c9fa36da
File size: 18 B
Recoverable: 36 B

  cli_test_data/small2.txt
  cli_test_data/small1.txt
  cli_test_data/backup/copy.txt
```

This makes it easy to understand which files belong to the same verified duplicate group.
## 4. File Size Formatting

Displaying file sizes only in bytes can become difficult when dealing with large files.

For example:

```text
2048 bytes
```

A human-readable representation is easier to understand:

```text
2.00 KiB
```

dupfind displays sizes using readable units:

- B — Bytes
- KiB — Kibibytes
- MiB — Mebibytes
- GiB — Gibibytes
- TiB — Tebibytes

The conversion is based on powers of 1024.

\[
1\ KiB = 1024\ bytes
\]

\[
1\ MiB = 1024\ KiB
\]

\[
1\ GiB = 1024\ MiB
\]

\[
1\ TiB = 1024\ GiB
\]

Non-byte units are displayed with two decimal places.

## 5. Recoverable Storage Calculation

For a duplicate group containing N identical files, each having size S:

\[
\text{Recoverable Bytes} = (N-1)\times S
\]

Example:

```text
Number of identical files = 3
File size = 18 bytes

Recoverable = (3 - 1) × 18
            = 36 bytes
```

The calculation assumes that one copy is retained and the remaining copies could be removed.

**Important:** This is a potential storage recovery estimate. dupfind does not delete files automatically.

The estimate is calculated independently for each verified
duplicate group and then added to obtain the total potential
storage recovery.

It does not account for filesystem metadata, compression,
or storage allocation differences.

## 6. Scan Summary

After displaying all duplicate groups, dupfind displays an overall scan summary.

The `Files discovered` field represents regular files that:

- Were successfully identified and sized.
- Passed the configured minimum-size filter.
- Were not excluded by the configured exclusion patterns.

Files skipped because of inaccessible paths, filesystem errors, symbolic-link handling, or filtering are not included in this count.

Example:

```text
========== SCAN SUMMARY ==========

Files discovered: 7
Duplicate groups: 2
Files in duplicate groups: 5
Potentially recoverable storage: 2.04 KiB

Scan completed successfully.
```

### Summary Fields

| Field | Meaning |
|---|---|
| Files discovered | Number of successfully sized regular files passing scan filters |
| Duplicate groups | Number of verified duplicate groups |
| Files in duplicate groups | Total files belonging to verified duplicate groups |
| Potentially recoverable storage | Estimated storage from retaining one copy per group |

The summary provides a quick overview without requiring the user to inspect every file path.
```

### Summary Fields

| Field | Meaning |
|---|---|
| Files discovered | Number of files included in the scan's discovered-file count |
| Duplicate groups | Number of verified duplicate groups |
| Files in duplicate groups | Total files belonging to verified duplicate groups |
| Potentially recoverable storage | Estimated storage from retaining one copy per group |

The summary provides a quick overview without requiring the user to inspect every file path.

## 7. Empty Duplicate Results

A scan may complete successfully without finding any duplicates.

In that situation, the application should display a clear message:

```text
========== DUPLICATE FILES ==========

No duplicate files found.
```

The scan summary should still be displayed.

An empty duplicate result is not an application error.

## 8. Terminal Output Structure

The human-readable report follows this general structure:

```text
dupfind - Duplicate File Finder
Scanning: <directory>

========== DUPLICATE FILES ==========

Group 1
SHA-256: <digest>
File size: <size>
Recoverable: <estimated-size>
  <file-path-1>
  <file-path-2>

========== SCAN SUMMARY ==========

Files discovered: <count>
Duplicate groups: <count>
Files in duplicate groups: <count>
Potentially recoverable storage: <size>

Scan completed successfully.
```

The actual report includes only the duplicate groups found during the scan.

The human-readable report is generated after scanning and duplicate detection have completed.

When JSON output is requested using `--json`, the application still prints the human-readable report to the terminal before writing the JSON report file.
## 9. Why Separate Reporting from Detection?

Duplicate detection and report presentation have different responsibilities.

### Detection responsibility

- Discover files.
- Group by size.
- Calculate hashes.
- Verify actual contents.
- Produce verified duplicate groups.

### Reporting responsibility

- Display group information.
- Format file sizes.
- Calculate and display storage estimates.
- Present the overall summary.

Keeping these responsibilities conceptually separate makes the application easier to maintain and extend.

## 10. Read-Only Safety

The human-readable report is informational.

The application does not:

- Delete duplicate files.
- Move files.
- Rename files.
- Modify scanned file contents.

Users remain responsible for deciding what to do with the reported duplicates.

## 11. Manual Verification

The reporting feature was manually tested with:

```bash
./build/dupfind cli_test_data
```

Observed output included:

- Two verified duplicate groups.
- Five files in duplicate groups.
- A file-size display of 18 B for the first group.
- A file-size display of 2.00 KiB for the second group.
- An estimated recoverable storage of 2.04 KiB.

The output was readable and included the expected scan summary.

## 12. Key Takeaways

1. Reporting presents verified duplicate results.
2. Each group displays its SHA-256 digest and file paths.
3. File sizes use human-readable units.
4. Recoverable storage is calculated by retaining one copy.
5. The scan summary provides an overall result.
6. No-duplicate scans should produce a clear message.
7. Reporting does not modify or delete scanned files.

---

**Related Files:**

- `implementation/03-sha256-duplicate-grouping.md`
- `implementation/04-byte-by-byte-file-verification.md`
- `implementation/05-hash-collision-handling.md`
- `concepts/07-dupfind_concept_notes.md`

**Status:** Documented
