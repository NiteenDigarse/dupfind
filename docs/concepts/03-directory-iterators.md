# 03 – C++ Directory Iterators

## 1. What is a Directory Entry?

A directory contains entries such as files and subdirectories.

Example:

```text
test_data/
├── a.txt
├── b.txt
└── docs/
    └── c.txt
```

Direct entries of `test_data` are:
- `a.txt`
- `b.txt`
- `docs/`

The file `c.txt` is a nested entry.

## 2. directory_iterator

`std::filesystem::directory_iterator` iterates over entries directly inside a directory.

It does not automatically traverse nested directories.

Example:

```cpp
for (const auto& entry : fs::directory_iterator("test_data"))
{
    std::cout << entry.path() << '\n';
}
```

For the previous directory structure, it accesses:
- `a.txt`
- `b.txt`
- `docs/`

It does not directly access `c.txt`.

## 3. recursive_directory_iterator

`std::filesystem::recursive_directory_iterator` traverses a directory and its nested subdirectories.

Example:

```cpp
for (const auto& entry : fs::recursive_directory_iterator("test_data"))
{
    std::cout << entry.path() << '\n';
}
```

It can access:
- `a.txt`
- `b.txt`
- `docs/`
- `c.txt`

It continues into deeper nested directories as well.

## 4. directory_entry

The iterator provides a `directory_entry` object representing the current filesystem entry.

Example:

```cpp
entry.path();
entry.is_regular_file();
entry.is_directory();
```

These operations help us inspect the current entry.

## 5. is_regular_file()

`is_regular_file()` checks whether the current entry represents a regular file.

Example:

```cpp
if (entry.is_regular_file())
{
    std::cout << entry.path() << '\n';
}
```

This condition excludes directories from regular-file processing.

Example:

| Entry | Result |
|---|---|
| a.txt | true |
| b.txt | true |
| docs/ | false |
| images/ | false |

## 6. Difference Between Iterators

| Feature | directory_iterator | recursive_directory_iterator |
|---|---|---|
| Current directory entries | Yes | Yes |
| Nested directories | No automatic traversal | Yes |
| Deep directory traversal | No | Yes |

## 7. Why dupfind Needs recursive_directory_iterator

Users may store files across multiple nested directories.

dupfind must discover files at every directory level to identify duplicates accurately.

Therefore, `recursive_directory_iterator` is suitable for our recursive scanning feature.

## 8. Key Takeaways

- A directory contains files and subdirectories.
- `directory_iterator` accesses direct entries.
- `recursive_directory_iterator` traverses nested directories.
- `directory_entry` represents the current entry.
- `is_regular_file()` identifies regular files.
- Directories should not be processed as regular files.

## 9. Learning Status

- [x] Directory entries
- [x] directory_iterator
- [x] recursive_directory_iterator
- [x] directory_entry
- [x] is_regular_file()
- [ ] File scanner implementation
- [ ] File scanner testing