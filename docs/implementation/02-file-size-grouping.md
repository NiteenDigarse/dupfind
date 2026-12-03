# 02 – File Size Grouping Implementation

## 1. Objective

Group files according to their sizes using C++20 STL containers.

File-size grouping is the first optimization stage of duplicate detection in dupfind.

It reduces unnecessary hashing by ensuring that only files with matching sizes become candidates for further comparison.

## 2. Architecture

The file-size grouping functionality is implemented as part of the scanning module.

The production architecture uses:

- `include/dupfind.hpp` – Declares `FileGroups`, `ScanOptions`, and scanner-related function interfaces.
- `src/main.cpp` – Implements directory scanning, file-size collection, grouping, and other application functionality.
- `tests/` – Contains automated tests for scanning and duplicate detection.

The scanner provides two overloads:

```cpp
FileGroups scan_files_by_size(const fs::path& root);

FileGroups scan_files_by_size(
    const fs::path& root,
    const ScanOptions& options
);
```

The second overload supports configurable scanning options.

## 3. Data Structure

```cpp
using FileGroups =
    std::map<std::uintmax_t, std::vector<fs::path>>;
```

### Understanding the structure

- `std::map` stores file sizes as keys.
- `std::uintmax_t` represents file size in bytes.
- `std::vector<fs::path>` stores paths of files having the same size.

Example:

```text
11 bytes:
    group_a.txt
    group_b.txt

14 bytes:
    file1.txt
```

The map automatically maintains keys in sorted order.

## 4. File Insertion

The scanner inserts eligible file paths into their corresponding size groups.

```cpp
files_by_size[size].push_back(entry.path());
```

This operation:

1. Uses the file size as a map key.
2. Creates a new map entry if the key does not exist.
3. Adds the file path to the corresponding vector.

If multiple files have the same size, their paths are stored in the same vector.

## 5. Structured Bindings

C++17 structured bindings can unpack each map entry.

```cpp
for (const auto& [size, paths] : files_by_size)
{
    // size contains the file-size key.
    // paths contains the associated file paths.
}
```

- `size` – Map key representing file size.
- `paths` – Vector containing paths of files with that size.

This makes iteration over the grouped data easier to understand.

## 6. Scan Options and Filtering

The scanner supports configurable options through `ScanOptions`.

```cpp
struct ScanOptions
{
    std::uintmax_t min_size = 0;
    std::vector<std::string> exclude_patterns;
};
```

### Minimum-size filtering

Files smaller than the configured minimum size are skipped.

### Exclusion filtering

Files and directories matching configured exclusion patterns are skipped.

These filters are applied during scanning, before eligible files are added to their size groups.

## 7. Implementation Flow

1. Receive the target directory and scan options.
2. Validate the root directory.
3. Traverse directories using the explicit directory stack.
4. Skip symbolic links and non-regular files.
5. Apply exclusion patterns.
6. Apply the minimum-size filter.
7. Retrieve eligible file sizes.
8. Insert file paths into their corresponding size groups.
9. Return the `FileGroups` collection to the caller.
10. Pass the grouped files to the duplicate-detection stage.

## 8. Important Design Decision

Files having the same size are only duplicate candidates.

File size alone cannot confirm identical content.

For example:

```text
file_a.txt = "Hello World"
file_b.txt = "Hello There"
```

Both files may have the same size but different contents.

Therefore, dupfind uses multiple verification stages:

1. File-size grouping.
2. SHA-256 hashing.
3. Byte-by-byte content verification.

This approach avoids unnecessary content hashing and prevents different files from being incorrectly classified as duplicates.

## 9. Complexity Considerations

For `N` eligible files:

- Each map insertion has approximately O(log G) complexity, where G is the number of distinct file-size groups.
- The map stores one key per distinct file size.
- Each file path is stored once in its corresponding vector.

File-size grouping reduces the number of files that need to proceed to hashing when their sizes differ.

## 10. Current Limitations

- Files with identical sizes may still contain different content.
- File-size grouping cannot independently confirm duplicate files.
- Filesystem contents may change during scanning.

These limitations are addressed by subsequent hashing and byte-by-byte verification stages.

## 11. Project Connection

File-size grouping is the first optimization stage of dupfind's duplicate-detection pipeline.

It provides candidate groups for:

- SHA-256 content hashing.
- Hash-based duplicate candidate grouping.
- Byte-by-byte file verification.
- Duplicate group generation.
- Storage statistics and reporting.

**Implementation Status:** File Size Grouping – Completed