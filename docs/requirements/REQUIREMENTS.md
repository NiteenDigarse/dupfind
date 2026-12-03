# dupfind — Product Requirements Document

**Project:** dupfind  
**Version:** 1.0.0  
**Language:** C++20  
**Build System:** CMake  
**Platforms:** Linux and Windows  
**License:** MIT (release preparation pending)

---

## 1. Project Overview

dupfind is a cross-platform command-line utility that identifies duplicate files by comparing their SHA-256 content hashes and verifying file contents byte by byte.

Its primary goal is to help users discover duplicate files, understand potentially wasted disk space, and make informed storage-management decisions.

dupfind is a read-only scanning utility. It never automatically deletes, moves, or modifies scanned files.

The application can generate human-readable terminal reports and machine-readable JSON reports.

## 2. Target Users

### Primary Users

- Software developers
- Linux and Windows technical users
- Users managing project backups and large directories

### Secondary Users

- Students managing documents and notes
- Users managing photos, videos, and personal files

## 3. Core Features

### 3.1 Recursive Directory Scanning

- Scan a user-provided directory.
- Discover files inside nested directories.
- Use iterative directory traversal.
- Skip unsupported filesystem entries.
- Skip symbolic links by default.
- Handle inaccessible files and nested directories safely.
- Report an error when the root directory cannot be accessed.

### 3.2 Duplicate Detection

- Use SHA-256 content hashing.
- Identify files with identical content.
- Group identical files together.
- Never rely only on filenames for duplicate identification.
- Use file size as an initial candidate filter.
- Verify matching hashes through byte-by-byte comparison.
- Handle theoretical SHA-256 collisions by separating files with different contents.

### 3.3 Memory-Efficient Hashing

- Read files in fixed-size chunks.
- Use a 64 KB streaming buffer.
- Avoid loading entire large files into memory.
- Use OpenSSL EVP for SHA-256 hashing.
- Handle empty files correctly.
- Report hashing and reading failures without unnecessarily terminating the complete scan.

### 3.4 File Filtering

Support the following filters:

**Minimum file size**

- `--min-size VALUE`
- `--min-size=VALUE`

**Exclusion**

- `--exclude PATTERN`
- `--exclude=PATTERN`

Current exclusion behaviour uses substring matching against the generic path representation.

Glob matching, such as wildcard interpretation of `*.tmp`, is not currently implemented.

### 3.5 Reporting

Provide two output formats.

**Human-readable report**

- Duplicate groups
- SHA-256 digests
- File paths
- File sizes
- Number of copies
- Recoverable storage estimate
- Scan summary

**JSON report**

- Schema version
- Application name and version
- Scan directory
- Summary statistics
- Duplicate group information
- SHA-256 digests
- File sizes
- File paths
- Recoverable storage information

JSON output must be syntactically valid for supported path encodings.

### 3.6 Storage Statistics

Display the following summary information:

- Successfully discovered files passing scan filters.
- Total bytes of discovered files.
- Total duplicate groups.
- Total files belonging to duplicate groups.
- Estimated recoverable storage.

Recoverable storage is calculated by counting all but one copy in each duplicate group.

Formula:

`Recoverable Storage = (Number of Copies - 1) × File Size`

The application does not delete any files.

The recoverable storage value is an estimate, not a guarantee of actual disk space recovery.

### 3.7 CLI Options

Supported commands:

```bash
dupfind <path>
dupfind <path> --json <output-file>
dupfind <path> --min-size 1MB
dupfind <path> --exclude backup
dupfind --help
dupfind --version
```

Supported alternative formats:

```bash
dupfind <path> --min-size=1MB
dupfind <path> --exclude=backup
dupfind <path> --json=report.json
```

Additional CLI behaviour:

- `--help` displays usage information.
- `--version` displays application version.
- `--` separates options from positional arguments.
- Unknown options must produce errors.
- Missing option values must produce errors.
- Invalid minimum-size values must be rejected.

The JSON option requires an output filename.

### 3.8 Safety

- Read-only scanning by default.
- No automatic file deletion.
- No automatic file movement.
- Do not follow symbolic links by default.
- Handle filesystem errors without unnecessarily terminating the complete scan.
- Do not intentionally modify scanned files.
- Reject existing JSON report destinations rather than intentionally overwriting them.
- Validate JSON output destinations before scanning and again before opening the output file.

The current JSON destination validation is not an atomic no-overwrite guarantee. A time-of-check/time-of-use race remains possible.

## 4. Platform Support

Target platforms:

- Linux
- Windows

The implementation should use portable C++20 facilities wherever possible.

Platform compatibility must be verified through actual builds and tests on both operating systems.

Linux verification alone is not sufficient to claim complete cross-platform validation.

## 5. Technical Stack

| Component | Technology |
|---|---|
| Language | C++20 |
| Build | CMake |
| Filesystem | std::filesystem |
| Hash algorithm | SHA-256 |
| Hashing API | OpenSSL EVP |
| Version Control | Git |
| Testing | Automated and manual tests |
| License | MIT |

### Production Architecture

The production implementation uses:

- `include/dupfind.hpp` — common declarations and data structures.
- `src/main.cpp` — application implementation and CLI.

The v1.0 production architecture is intentionally kept to one common header and one production implementation file.

## 6. Performance Requirements

- Stream large files in fixed-size chunks.
- Avoid loading complete files into memory.
- Use file-size grouping to reduce unnecessary hashing.
- Use SHA-256 hashing for candidate files.
- Compare file contents byte by byte after matching hashes.
- Handle large directory trees through iterative traversal.
- Use overflow checks for storage calculations.

## 7. Testing Requirements

Testing must include the following cases.

### 7.1 File Scanning

- Empty directories.
- Nested directories.
- Inaccessible nested directories.
- Invalid root directory paths.
- Inaccessible files.
- Symbolic links to files.
- Symbolic links to directories.

### 7.2 Duplicate Detection

- Empty files.
- Identical files with different names.
- Identical files in different directories.
- Files with different content but identical sizes.
- Files with different sizes.
- Large files exceeding the 64 KB hashing buffer.
- Byte-by-byte content verification.
- Hash collision handling.

### 7.3 Filtering

- Minimum-size filtering.
- Exclusion matching.
- Combined filters.
- Empty exclusion patterns.
- Invalid minimum-size values.

### 7.4 Reporting

- Human-readable reports.
- JSON report generation.
- JSON parsing.
- Empty-directory JSON reports.
- Existing output-file protection.
- Invalid output directory handling.
- Special-character filenames.

### 7.5 CLI and Error Handling

- Help command.
- Version command.
- Invalid directory paths.
- Unknown options.
- Missing option values.
- Invalid size values.
- Unreadable files.
- Inaccessible directories.
- Invalid JSON output destinations.

Automated and manual test results must be tracked separately.

## 8. Acceptance Criteria

The v1.0 release is ready when:

- Duplicate files are identified correctly.
- SHA-256 hashing works correctly.
- Matching hashes are verified byte by byte.
- Duplicate groups are reported accurately.
- Storage calculations are correct and overflow-safe.
- CLI options work as documented.
- Invalid CLI arguments produce clear errors.
- JSON output is valid.
- Existing JSON destinations are protected against intentional overwriting.
- Linux build and tests pass.
- Windows build and tests pass.
- Automated tests pass.
- Required edge-case tests are completed.
- Scanning does not intentionally modify or delete scanned files.
- Documentation is complete.
- MIT License is included.
- Release binaries and release notes are prepared.

## 9. Release Strategy

The first public release will be a complete, polished v1.0.0.

The release must prioritize:

- Correctness
- Reliability
- Safety
- Cross-platform compatibility
- Clear documentation
- Reproducible builds
- Verified test results

Future versions will be driven by user feedback, bug fixes, and meaningful new features.

## 10. Development Philosophy

**Build useful software. Keep it safe. Make it reliable.**

dupfind is intended to be a genuinely useful free and open-source utility for the developer community.