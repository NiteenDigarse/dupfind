# 06 – Dupfind Performance Benchmark Results

## 1. Overview

This document records the performance benchmark results of **dupfind v1.0.0**.

The benchmark evaluates directory scanning, file-size grouping, SHA-256 duplicate detection, and byte-by-byte duplicate verification across three different datasets.

All measurements were collected from an actual benchmark execution.

**Benchmark status:** PASSED

**Correctness validation:** PASSED for all three scenarios.

## 2. Test Environment

### Hardware

| Component | Details |
|---|---|
| CPU | AMD Ryzen 5 5600H with Radeon Graphics |
| Architecture | x86_64 |
| CPU cores | 6 |
| Logical threads | 12 |
| L3 cache | 16 MiB |
| Virtualization | Microsoft Hypervisor (WSL2) |

### Memory

| Component | Details |
|---|---:|
| Total memory visible to WSL | 7.5 GiB |
| Memory used at inspection | 1.3 GiB |
| Available memory at inspection | 6.2 GiB |
| Swap | 2.0 GiB |

Memory values represent the WSL environment at the time of inspection.

### Software

| Component | Version |
|---|---|
| Operating System | Ubuntu 26.04.1 LTS |
| Codename | Resolute Raccoon |
| Compiler | GCC 15.2.0 |
| C++ Standard | C++20 |
| Build System | CMake 4.2.3 |
| Cryptographic Library | OpenSSL 3.5.5 |
| Application | dupfind 1.0.0 |

### Execution Environment

The benchmark was executed inside Ubuntu running under WSL2 on Windows.

These results represent this specific environment and should not be interpreted as native Linux or Windows benchmark results.

## 3. Benchmark Methodology

The benchmark uses the production implementation of dupfind.

It measures two primary phases:

1. **Scanning:** Directory traversal and file-size grouping.
2. **Duplicate Detection:** SHA-256 hashing and byte-by-byte content verification.

Total processing time is calculated as:

`Scan Time + Duplicate Detection Time`

### Execution Configuration

| Parameter | Value |
|---|---:|
| Runs per scenario | 3 |
| File hashing buffer | 64 KiB |
| Timing clock | `std::chrono::steady_clock` |
| Dataset creation | Excluded from timed measurements |
| Temporary dataset cleanup | Automatic |

The same generated dataset is used for all three runs of each scenario.

## 4. Benchmark Datasets

### Scenario A – Small Files

Purpose: Evaluate performance when processing a large number of small files.

| Parameter | Value |
|---|---:|
| Total files | 500 |
| File groups | 100 |
| Copies per group | 5 |
| File size per copy | 4 KiB |
| Total dataset size | 1.95 MiB |
| Expected duplicate groups | 100 |

### Scenario B – Large Files

Purpose: Evaluate streaming hashing and duplicate verification with files larger than the 64 KiB buffer.

| Parameter | Value |
|---|---:|
| Total files | 12 |
| File groups | 6 |
| Copies per group | 2 |
| File size per copy | 8 MiB |
| Total dataset size | 96 MiB |
| Expected duplicate groups | 6 |

### Scenario C – Mixed Files

Purpose: Evaluate duplicate detection across different file sizes.

| Parameter | Value |
|---|---:|
| Total files | 150 |
| File groups | 15 |
| Copies per group | 10 |
| File sizes | 1 KiB, 4 KiB, 16 KiB, 64 KiB, 256 KiB |
| Total dataset size | 9.99 MiB |
| Expected duplicate groups | 15 |

## 5. Performance Results

### 5.1 Small Files

Dataset: 500 files, 1.95 MiB.

| Run | Scan Time | Detection Time | Total Time |
|---|---:|---:|---:|
| Run 1 | 5.21341 ms | 22.9255 ms | 28.1389 ms |
| Run 2 | 4.43540 ms | 19.7177 ms | 24.1531 ms |
| Run 3 | 4.27626 ms | 19.7342 ms | 24.0105 ms |
| **Average** | **4.64169 ms** | **20.7925 ms** | **25.4342 ms** |

Minimum total time: 24.0105 ms

Maximum total time: 28.1389 ms

### 5.2 Large Files

Dataset: 12 files, 96 MiB.

| Run | Scan Time | Detection Time | Total Time |
|---|---:|---:|---:|
| Run 1 | 0.183049 ms | 74.4335 ms | 74.6165 ms |
| Run 2 | 0.157830 ms | 72.6685 ms | 72.8263 ms |
| Run 3 | 0.170575 ms | 72.4297 ms | 72.6003 ms |
| **Average** | **0.170485 ms** | **73.1772 ms** | **73.3477 ms** |

Minimum total time: 72.6003 ms

Maximum total time: 74.6165 ms

### 5.3 Mixed Files

Dataset: 150 files, 9.99 MiB.

| Run | Scan Time | Detection Time | Total Time |
|---|---:|---:|---:|
| Run 1 | 1.26286 ms | 14.0376 ms | 15.3004 ms |
| Run 2 | 1.20616 ms | 13.6967 ms | 14.9029 ms |
| Run 3 | 1.20535 ms | 13.6236 ms | 14.8290 ms |
| **Average** | **1.22479 ms** | **13.7860 ms** | **15.0108 ms** |

Minimum total time: 14.8290 ms

Maximum total time: 15.3004 ms

## 6. Consolidated Results

| Scenario | Files | Dataset Size | Average Total Time | Duplicate Groups |
|---|---:|---:|---:|---:|
| Small Files | 500 | 1.95 MiB | 25.4342 ms | 100 |
| Large Files | 12 | 96 MiB | 73.3477 ms | 6 |
| Mixed Files | 150 | 9.99 MiB | 15.0108 ms | 15 |

## 7. Duplicate Detection and Storage Results

| Scenario | Duplicate Groups | Files in Duplicate Sets | Recoverable Space |
|---|---:|---:|---:|
| Small Files | 100 | 500 | 1.56 MiB |
| Large Files | 6 | 12 | 48.00 MiB |
| Mixed Files | 15 | 150 | 8.99 MiB |

Recoverable space is an estimate calculated by retaining one copy of each duplicate file group.

The application does not delete or modify any files.

## 8. Correctness Validation

The benchmark validates expected file counts, duplicate groups, and files belonging to duplicate groups.

| Scenario | Expected Files | Actual Files | Expected Groups | Actual Groups | Result |
|---|---:|---:|---:|---:|---|
| Small Files | 500 | 500 | 100 | 100 | PASSED |
| Large Files | 12 | 12 | 6 | 6 | PASSED |
| Mixed Files | 150 | 150 | 15 | 15 | PASSED |

All three scenarios passed the benchmark's automated correctness checks.

### Final Execution Status

- Small Files: PASSED
- Large Files: PASSED
- Mixed Files: PASSED
- Overall Benchmark: PASSED

## 9. Observations

1. All three workloads completed successfully.
2. The large-file scenario processed 96 MiB of test data.
3. The small-file scenario tested directory traversal across 500 files.
4. The mixed-file scenario tested five different file sizes.
5. Duplicate groups and file counts matched the expected dataset structure.
6. The benchmark measured scanning separately from hashing and duplicate verification.

These observations describe the measured workloads only. They do not establish a universal performance ranking against other duplicate-file-finder applications.

## 10. Limitations

- Results are specific to the recorded WSL2 environment.
- Only three measured runs were performed per scenario.
- The same generated datasets were reused across runs.
- Filesystem caching can influence subsequent run times.
- Dataset creation and cleanup were excluded from measurements.
- No comparison against competing applications was performed.
- No native Windows or native Linux benchmark was performed.
- Build optimization configuration was not independently recorded.
- Results may vary with CPU load, storage performance, filesystem, and memory availability.

## 11. Reproducibility

Build the benchmark:

```bash
cmake -S . -B build
cmake --build build --target dupfind_benchmark
```

Execute:

```bash
./build/dupfind_benchmark
```

The benchmark generates temporary datasets, executes three runs per scenario, validates expected duplicate counts, and removes its temporary data after completion.

## 12. Final Conclusion

The dupfind v1.0.0 benchmark completed all three workloads successfully in the recorded environment.

All benchmark correctness validations passed, and the application correctly identified the expected duplicate groups and estimated recoverable storage.

These results provide an initial, reproducible performance baseline for future dupfind improvements.

---

**Project:** dupfind

**Version:** 1.0.0

**Benchmark Status:** PASSED

**Environment:** Ubuntu 26.04.1 LTS under WSL2

**Compiler:** GCC 15.2.0

**C++ Standard:** C++20