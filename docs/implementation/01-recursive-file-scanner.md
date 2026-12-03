# 01 – Recursive File Scanner Implementation

## 1. Objective

Implement a robust recursive file scanner for dupfind using C++20 and `std::filesystem`.

The scanner discovers regular files inside a target directory, including nested directories, and retrieves their file sizes.

The implementation uses an explicit directory stack to perform iterative depth-first traversal instead of relying on `std::filesystem::recursive_directory_iterator`.

## 2. Implemented Features

- Directory path representation using `std::filesystem::path`.
- Root directory validation.
- Iterative depth-first directory traversal using an explicit stack.
- Regular file filtering.
- File path retrieval.
- File size collection in bytes.
- Error handling for filesystem status and file-size operations.
- Inaccessible child-directory isolation.
- Symbolic link detection and skipping.
- Minimum file-size filtering.
- Exclusion pattern filtering.
- Empty-file handling.

## 3. Important C++ Components

| Component | Purpose |
|---|---|
| `fs::path` | Represents filesystem paths |
| `fs::status()` / filesystem status operations | Retrieves filesystem entry information |
| `fs::is_directory()` | Identifies directories |
| `fs::is_regular_file()` | Identifies regular files |
| `fs::symlink_status()` | Retrieves entry status without following a symbolic link |
| `fs::directory_iterator` | Iterates through entries in one directory |
| `std::vector<std::pair<fs::path, bool>>` | Maintains pending directories for iterative traversal |
| `fs::file_size()` | Retrieves file size in bytes |
| `std::error_code` | Stores filesystem operation errors |

## 4. Implementation Flow

1. Receive the target directory and scan options.
2. Validate the root directory.
3. Initialize the pending-directory stack.
4. Retrieve the next directory from the stack.
5. Iterate through its entries.
6. Detect and skip symbolic links.
7. Identify directories and regular files.
8. Apply exclusion patterns.
9. Add eligible nested directories to the stack.
10. Apply the minimum-size filter to regular files.
11. Retrieve file sizes.
12. Store eligible file paths and sizes.
13. Handle filesystem errors without unnecessarily aborting the complete scan.

The traversal uses an explicit stack, producing iterative depth-first directory traversal.

## 5. Error Handling

The scanner handles filesystem errors using `std::error_code` and exception handling where appropriate.

Examples of handled situations:

- Invalid or inaccessible root directory.
- Inaccessible nested directory.
- Filesystem status retrieval failure.
- File-size retrieval failure.
- Directory iterator errors.

### Root directory errors

An invalid or inaccessible root directory causes the scan to fail because traversal cannot begin.

### Nested directory errors

When a nested directory cannot be accessed, the scanner reports a warning and skips that directory while continuing with other pending directories.

### File-size errors

If file-size retrieval fails, the affected entry is skipped and the scanner continues where possible.

## 6. Symbolic Link Handling

The scanner does not follow symbolic links.

Both symbolic-link files and symbolic-link directories are skipped.

This policy prevents the scanner from unintentionally traversing linked directory trees or repeatedly visiting the same directory through links.

## 7. Empty File Handling

An empty file is a valid regular file with a size of zero bytes.

Example:

```text
Path: "test_data/empty.txt"
Size: 0 bytes
```

A zero-byte result is not automatically an error. The error code determines whether the operation succeeded.

Empty files remain eligible for scanning when the minimum-size filter is zero.

## 8. Testing Results

| Test | Expected Result | Status |
|---|---|---|
| Normal files | Paths and sizes discovered | Passed |
| Nested directory | Nested files discovered | Passed |
| Directory filtering | Directories are not treated as files | Passed |
| Empty file | Size recorded as 0 bytes | Passed |
| Inaccessible nested directory | Warning displayed; other directories continue | Passed |
| Symbolic link file | Skipped | Passed |
| Symbolic link directory | Skipped | Passed |
| Exclusion pattern | Matching entries skipped | Passed |
| Minimum-size filter | Files below configured size skipped | Passed |
| Normal build | Successful compilation | Passed |

## 9. Current Limitations

- Filesystem contents can change during scanning.
- Filesystem metadata checks cannot guarantee that a file remains unchanged throughout the entire scan.
- Exclusion patterns use substring matching rather than a full glob-pattern implementation.
- File hashing and duplicate detection are handled in later implementation stages.

## 10. Project Connection

This scanner is the foundation of dupfind.

It provides the candidate files and metadata required by later stages:

- File-size grouping.
- SHA-256 content hashing.
- Duplicate group detection.
- Byte-by-byte file verification.
- Storage statistics.
- Human-readable and JSON reports.

**Implementation Status:** Recursive File Scanner – Completed