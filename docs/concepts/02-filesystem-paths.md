# 02 – C++ Filesystem Paths

## 1. What is a Filesystem Path?

A filesystem path represents the location of a file or directory in a computer's filesystem.

Example:

```text
/home/niteen/Projects/dupfind/main.cpp
```

## 2. C++ Filesystem Library

C++ provides the `<filesystem>` header for working with files and directories.

```cpp
#include <filesystem>

namespace fs = std::filesystem;
```

## 3. fs::path

`fs::path` represents a filesystem path as an object.

```cpp
fs::path filePath = "/home/niteen/Documents/notes.txt";
```

Important: Creating a path object does not automatically open or read the file.

## 4. Important Path Operations

```cpp
fs::path p = "/home/niteen/Projects/dupfind/main.cpp";

p.filename();    // main.cpp
p.extension();   // .cpp
p.parent_path(); // /home/niteen/Projects/dupfind
```

| Function | Purpose |
|---|---|
| `filename()` | Returns the final path component |
| `extension()` | Returns the file extension |
| `parent_path()` | Returns the parent directory path |

## 5. Why dupfind Needs fs::path

dupfind will receive directory paths from users.

We need to represent and manipulate those paths safely and consistently across Linux and Windows.

## 6. Key Takeaways

- A path identifies a file or directory location.
- `fs::path` represents filesystem paths.
- Path operations help extract filenames, extensions and parent directories.
- A path object alone does not verify that a file exists.