# 01 – C++ Filesystem Fundamentals

## 1. What is a Filesystem?

A filesystem is a way an operating system organizes and manages files and directories on storage devices.

Example:

```text
MyComputer/
├── Documents/
│   ├── notes.txt
│   └── resume.pdf
├── Projects/
│   └── dupfind/
│       └── main.cpp
└── Images/
    └── photo.png
```

Here:
- `Documents`, `Projects`, and `Images` are directories.
- `notes.txt`, `resume.pdf`, `main.cpp`, and `photo.png` are files.

## 2. Why Does dupfind Need Filesystem Access?

dupfind is a duplicate file finder.

It needs to:
1. Identify the target directory.
2. Find files inside that directory.
3. Scan nested directories.
4. Access file information.
5. Identify duplicate files.

Without filesystem access, dupfind cannot perform these operations.

## 3. C++ Filesystem Library

C++17 introduced the standard `<filesystem>` library.

C++20 also supports this library.

Header:

```cpp
#include <filesystem>
```

Namespace:

```cpp
std::filesystem
```

Namespace alias:

```cpp
namespace fs = std::filesystem;
```

The alias `fs` makes filesystem operations shorter to write.

## 4. Verify a Directory

Before scanning a directory, we should verify that the given path exists and represents a directory.

```cpp
fs::path directory = "test_data";

if (!fs::exists(directory) || !fs::is_directory(directory))
{
    std::cerr << "Invalid directory\n";
    return 1;
}
```

### Important functions

| Function | Purpose |
|---|---|
| `fs::exists()` | Checks whether a filesystem path exists |
| `fs::is_directory()` | Checks whether a path represents a directory |
| `fs::is_regular_file()` | Checks whether a path represents a regular file |

## 5. Directory Iterators

C++ provides two important directory iterators:

### directory_iterator

Iterates over entries directly inside a directory.

It does not automatically enter nested directories.

### recursive_directory_iterator

Iterates over entries inside a directory and its nested subdirectories.

Example:

```text
test_data/
├── file1.txt
├── file2.txt
└── documents/
    └── notes.txt
```

A `directory_iterator` can access `file1.txt`, `file2.txt`, and the `documents` directory entry.

A `recursive_directory_iterator` can also reach `notes.txt`.

## 6. Why Use std::filesystem?

Without a standard filesystem library, handling paths, directories, and files manually would be inconvenient and error-prone.

The standard library provides portable filesystem operations for supported operating systems.

## 7. Key Takeaways

- A filesystem organizes files and directories.
- C++ provides `<filesystem>` for filesystem operations.
- `std::filesystem` is the filesystem namespace.
- `fs` can be used as a namespace alias.
- Always validate user-provided directory paths.
- `directory_iterator` scans direct entries.
- `recursive_directory_iterator` scans nested directories too.

## 8. Project Connection

In dupfind, filesystem functionality will be used to:

- Scan user-provided directories.
- Discover files.
- Access file paths and metadata.
- Prepare files for duplicate detection.

## 9. Learning Status

- [x] Filesystem fundamentals
- [x] Filesystem namespace
- [x] Directory validation
- [x] Directory iterator introduction
- [ ] File path operations
- [ ] Recursive scanning implementation
