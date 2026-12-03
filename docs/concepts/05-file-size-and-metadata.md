# 05 – File Size and Metadata

## 1. What is File Metadata?

File metadata means information about a file that describes the file itself, rather than its actual content.

Common file metadata:

- File name
- File path
- File size
- File type
- Last modification time
- File permissions

In `dupfind`, file metadata helps us inspect files before calculating their content hashes.

## 2. Why Do We Need File Size?

Calculating SHA-256 for every file can take time, especially when scanning large directories.

We can optimize this process by comparing file sizes first.

**Important rule:**

- Different file sizes → Files cannot have identical complete content.
- Same file sizes → Files may be duplicates, but content comparison is still necessary.

Example:

| File | Size | Result |
|---|---:|---|
| A.txt | 10 MB | Candidate |
| B.txt | 10 MB | Candidate |
| C.txt | 20 MB | Different size |

A and B need hash comparison. C can be skipped when comparing against A and B.

## 3. C++ std::filesystem::file_size()

C++ provides `file_size()` through the `<filesystem>` library.

### Syntax

```cpp
auto size = fs::file_size("file.txt");
```

It returns the file size in bytes.

Example:

```cpp
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

int main()
{
    fs::path file = "test_data/file1.txt";

    auto size = fs::file_size(file);

    std::cout << "File size: " << size << " bytes\n";

    return 0;
}
```

## 4. Understanding File Size Units

| Unit | Bytes |
|---|---:|
| 1 KB | 1,024 |
| 1 MB | 1,048,576 |
| 1 GB | 1,073,741,824 |

Note: These are binary units commonly used in computing.

## 5. Empty Files

An empty file is a valid file whose size is exactly 0 bytes.

Example:

```cpp
auto size = fs::file_size("empty.txt");

if (size == 0)
{
    std::cout << "File is empty\n";
}
```

**Important:** A file with size 0 is not automatically an error.

## 6. Error Handling with file_size()

If the file does not exist or its size cannot be determined, the throwing version of `file_size()` can throw `std::filesystem::filesystem_error`.

Example:

```cpp
try
{
    auto size = fs::file_size("missing.txt");
}
catch (const fs::filesystem_error& error)
{
    std::cerr << error.what() << '\n';
}
```

### Using std::error_code

An alternative overload accepts an error code.

```cpp
std::error_code ec;

auto size = fs::file_size("file.txt", ec);

if (ec)
{
    std::cerr << "File size error: " << ec.message() << '\n';
}
else if (size == 0)
{
    std::cout << "Valid empty file\n";
}
else
{
    std::cout << "File size: " << size << " bytes\n";
}
```

This allows us to distinguish between:

- Successful operation with a zero-byte file.
- Failed operation with an error.

## 7. File Size Optimization in dupfind

Our duplicate detection pipeline will use this logic:

1. Discover files recursively.
2. Collect their file sizes.
3. Group candidate files by size.
4. Skip groups containing fewer than two files.
5. Calculate SHA-256 only for files in groups with matching sizes.
6. Compare hashes to identify duplicate candidates.

Example:

```text
A.txt → 10 MB
B.txt → 10 MB
C.txt → 20 MB
D.txt → 10 MB
E.txt → 5 MB
```

Only A, B and D need hash comparison with each other.

## 8. Important Safety Considerations

- A file can become inaccessible during scanning.
- A file may be deleted after directory discovery.
- File permissions may prevent metadata access.
- File size may change while scanning.

Therefore, `dupfind` must handle filesystem errors gracefully instead of crashing.

## 9. Project Connection

In dupfind, file size comparison is an optimization before SHA-256 hashing.

It reduces unnecessary hashing and helps improve scanning performance.

However, file size alone can never confirm that two files are duplicates.

## 10. Key Takeaways

- Metadata describes information about a file.
- `fs::file_size()` returns file size in bytes.
- Different-sized files cannot have identical complete content.
- Same-sized files still require content comparison.
- Empty files are valid files.
- Filesystem errors must be handled safely.
- File size comparison reduces unnecessary SHA-256 calculations.

**Learning Status:** Concept 05 – Completed