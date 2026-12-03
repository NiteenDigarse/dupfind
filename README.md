# dupfind

**A Cross-Platform Duplicate File Finder Built with C++20**

`dupfind` is a command-line utility that identifies duplicate files by combining file-size grouping, SHA-256 hashing, and byte-by-byte content verification.

It is designed with a focus on correctness, efficient file processing, filesystem safety, and maintainable C++ engineering.

---

## Features

- **Recursive Directory Scanning** – Scans directory trees to discover regular files.
- **File-Size Grouping** – Uses file sizes as an initial filter to reduce unnecessary hashing.
- **SHA-256 Hashing** – Uses OpenSSL EVP for cryptographic file hashing.
- **Streaming File Processing** – Processes files using a 64 KiB buffer instead of loading entire files into memory.
- **Byte-by-Byte Verification** – Verifies file contents after hash matching to protect against theoretical hash collisions.
- **Duplicate Group Detection** – Organizes identical files into duplicate groups.
- **Human-Readable Reports** – Displays duplicate groups, file sizes, and recoverable storage estimates.
- **JSON Reporting** – Exports structured scan results to JSON.
- **Minimum File Size Filter** – Ignores files below a specified size.
- **Exclusion Filter** – Excludes paths containing specified substrings.
- **Symbolic Link Safety** – Does not follow symbolic links.
- **Error Handling** – Handles inaccessible directories, file read failures, and invalid paths.
- **Read-Only Operation** – Never deletes, moves, or modifies scanned files.

---

## How It Works

`dupfind` uses a multi-stage duplicate detection process.

```text
                 Input Directory
                        |
                        v
               Recursive Scanning
                        |
                        v
                File Size Grouping
                        |
                        v
                 SHA-256 Hashing
                        |
                        v
                Hash-Based Grouping
                        |
                        v
              Byte-by-Byte Verification
                        |
                        v
                Duplicate Groups
                        |
                        v
                 Report Generation
                  /           \
                 v             v
          Human Report      JSON Report
```

### Detection Pipeline

1. Scan the directory and discover eligible regular files.
2. Group files by their sizes.
3. Skip files that cannot have same-size duplicates.
4. Calculate SHA-256 hashes using OpenSSL EVP.
5. Group files with matching hashes.
6. Compare file contents byte by byte.
7. Generate duplicate groups and reporting statistics.

SHA-256 provides an efficient way to identify potential duplicates. Byte-by-byte verification provides an additional content check before files are classified as identical.

---

## Technology Stack

| Technology | Purpose |
|---|---|
| C++20 | Core application |
| STL | Data structures and utilities |
| `std::filesystem` | Filesystem operations |
| OpenSSL EVP | SHA-256 hashing |
| CMake | Build configuration |
| CTest | Automated test execution |
| GCC | C++ compilation |

---

## Project Structure

```text
dupfind/
│
├── benchmarks/
│   └── benchmark.cpp
│
├── docs/
│   ├── concepts/
│   ├── implementation/
│   ├── requirements/
│   └── testing/
│
├── include/
│   └── dupfind.hpp
│
├── src/
│   └── main.cpp
│
├── tests/
│   ├── test_main.cpp
│   └── test_advanced.cpp
│
├── CMakeLists.txt
└── README.md
```

The production implementation is organized around one common header and one implementation file. Tests and benchmarks are maintained separately.

---

## Requirements

- C++20-compatible compiler
- CMake 3.20 or newer
- OpenSSL development libraries
- Linux or Windows development environment

The project has been developed and benchmarked in Ubuntu under WSL2. Native Windows build verification is a separate validation task.

---

## Build Instructions

### 1. Clone the repository

```bash
git clone <YOUR_GITHUB_REPOSITORY_URL>
cd dupfind
```

### 2. Configure the project

```bash
cmake -S . -B build
```

### 3. Build

```bash
cmake --build build
```

The build generates:

- `dupfind` – Main application
- `dupfind_tests` – Main automated test suite
- `dupfind_advanced_tests` – Advanced automated test suite
- `dupfind_benchmark` – Performance benchmark executable

---

## Usage

### Display help

```bash
./build/dupfind --help
```

### Display version

```bash
./build/dupfind --version
```

### Scan a directory

```bash
./build/dupfind /path/to/directory
```

### Set minimum file size

```bash
./build/dupfind /path/to/directory --min-size 1MB
```

Files smaller than the specified minimum size are excluded.

Supported size units include:

- B
- KB
- KiB
- MB
- MiB
- GB
- GiB

### Exclude paths

```bash
./build/dupfind /path/to/directory --exclude backup
```

The exclusion filter uses substring matching against paths, not glob-pattern matching.

### Generate a JSON report

```bash
./build/dupfind /path/to/directory --json report.json
```

The JSON output destination must not already exist.

### Combine filters

```bash
./build/dupfind /path/to/directory \
    --min-size 1MB \
    --exclude backup
```

---

## Reporting

### Human-Readable Report

The application reports:

- Duplicate group identification
- SHA-256 digest
- File size
- Duplicate file paths
- Recoverable storage estimate
- Scan summary

### JSON Report

JSON reports include:

- Schema version
- Application name and version
- Scanned directory
- Summary statistics
- Duplicate groups
- File paths and associated metadata

The JSON report uses schema version `1`.

### Recoverable Storage Estimate

The estimated recoverable space is calculated as:

\[
\text{Recoverable Space} =
\sum_{i=1}^{n}
(\text{File Count}_i - 1)
\times
\text{File Size}_i
\]

One copy of each duplicate group is assumed to be retained.

**Important:** This is an estimate only. `dupfind` never deletes or modifies files.

---

## Testing

The project includes two automated test suites.

| Test Suite | Test Cases |
|---|---:|
| `test_main.cpp` | 11 |
| `test_advanced.cpp` | 9 |
| **Total** | **20** |

Run the automated tests:

```bash
ctest --test-dir build --output-on-failure
```

Latest recorded test result:

```text
100% tests passed, 0 tests failed out of 2
```

The two CTest entries represent the two test executables, containing 20 individual test cases in total.

---

## Performance Benchmark

A dedicated C++ benchmark executable evaluates three workloads.

| Scenario | Files | Dataset Size | Average Processing Time |
|---|---:|---:|---:|
| Small Files | 500 | 1.95 MiB | 25.4342 ms |
| Large Files | 12 | 96 MiB | 73.3477 ms |
| Mixed Files | 150 | 9.99 MiB | 15.0108 ms |

Each scenario was executed three times.

### Benchmark Environment

| Component | Details |
|---|---|
| CPU | AMD Ryzen 5 5600H |
| Environment | WSL2 |
| OS | Ubuntu 26.04.1 LTS |
| Compiler | GCC 15.2.0 |
| C++ Standard | C++20 |
| CMake | 4.2.3 |
| OpenSSL | 3.5.5 |

All three benchmark scenarios passed their automated correctness validation.

These measurements are specific to the recorded environment and are not universal performance guarantees.

Detailed methodology and individual run results:

`docs/testing/06-benchmark-results.md`

### Run the Benchmark

```bash
./build/dupfind_benchmark
```

---

## Safety and Limitations

- The application operates in read-only mode.
- Symbolic links are skipped rather than followed.
- Inaccessible files and directories may be skipped with warnings.
- File metadata checks provide best-effort protection against changes during processing; they cannot detect every possible concurrent modification.
- JSON output destination validation has a check-to-open race limitation.
- Exclusion filters use substring matching rather than glob expressions.
- Recoverable storage values are estimates, not guaranteed disk-space savings.

---

## Documentation

Detailed project documentation is available under `docs/`:

- `docs/concepts/` – Core concepts and technical foundations.
- `docs/implementation/` – Implementation design and algorithms.
- `docs/requirements/` – Project requirements and acceptance criteria.
- `docs/testing/` – Test cases, test results, and benchmark evidence.

---

## Project Status

**Version:** 1.0.0

**Status:** v1.0.0 development and validation

The project focuses on reliable duplicate detection, safe filesystem handling, and reproducible testing.

---

## License

MIT License. See the `LICENSE` file in the repository.

---

## Author

**Niteen Digarse**

C++ Systems Engineering | Linux | System Programming

