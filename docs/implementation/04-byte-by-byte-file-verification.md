# 04 — Byte-by-Byte File Verification

**Project:** dupfind — Duplicate File Finder  
**Category:** Implementation  
**Language:** C++20  
**Source File:** `src/main.cpp`  
**Function:** `files_are_identical()`

---

## 1. Objective

SHA-256 hashing helps us identify files that are likely to contain identical data.

However, a matching SHA-256 hash does not provide absolute mathematical proof that two files are identical because hash collisions are theoretically possible.

To improve reliability, dupfind performs an additional byte-by-byte comparison.

**Objective:** Verify that two files contain exactly the same sequence of bytes before accepting them as duplicates.

## 2. Implementation Flow

## 2. Implementation Flow

The verification process follows these steps:

1. Retrieve metadata snapshots of both files.
2. Compare their file sizes.
3. If sizes differ, return `false`.
4. Open both files in binary mode.
5. Read both files using fixed-size buffers.
6. Compare the number of bytes read.
7. Compare the actual bytes using `std::equal()`.
8. Continue reading until both files reach EOF.
9. Check for read errors.
10. Verify file metadata again after successful comparison.
11. Return `true` only when the complete contents match and the final metadata checks succeed.
```text
        File A + File B
               |
               v
       Compare file sizes
               |
         +-----+-----+
         |           |
      Different    Same
         |           |
         v           v
      Return      Open both
      false        files
                      |
                      v
               Read both files
                 in chunks
                      |
                      v
                Compare bytes
                      |
                +-----+-----+
                |           |
             Different    Same
                |           |
                v           v
             Return      Continue
             false       reading
                            |
                            v
                     Both reach EOF?
                            |
                            v
                       Return true
```

## 3. Function Signature

```cpp
bool files_are_identical(
    const fs::path& first,
    const fs::path& second
);
```

### Parameters

- `first`: Path of the first file.
- `second`: Path of the second file.

### Return Value

- `true`: Both files contain identical bytes.
- `false`: Their sizes or contents differ.

### Exceptions

The function throws an exception if it cannot retrieve file sizes, open the files, or read their contents reliably.

## 4. File Size Check

Before comparing file contents, the implementation retrieves file metadata snapshots for both files.

Each snapshot contains:

- File size.
- Last modification time.

The implementation checks that both snapshots can be retrieved successfully.

If the file sizes differ:

```cpp
if (first_snapshot.size != second_snapshot.size)
{
    return false;
}
```

**Reason:** Two files with different sizes cannot have identical byte-for-byte contents.

The implementation also uses metadata snapshots to provide best-effort detection of file changes during verification.

This check avoids unnecessary file reading.

## 5. Binary File Opening

Both files are opened using:

```cpp
std::ifstream first_file(
    first,
    std::ios::binary
);

std::ifstream second_file(
    second,
    std::ios::binary
);
```

### Why binary mode?

Binary mode reads the actual bytes without text-mode transformations.

This is important because dupfind must compare all types of files:

- Text files
- Images
- Videos
- Archives
- Executables
- Other binary files

If either file cannot be opened, the function throws an exception.

## 6. Fixed-Size Buffers

The implementation uses two fixed-size buffers:

```cpp
std::array<char, BUFFER_SIZE> first_buffer{};
std::array<char, BUFFER_SIZE> second_buffer{};
```

The buffer size is:

```cpp
constexpr std::size_t BUFFER_SIZE = 64 * 1024;
```

Therefore, each buffer can hold 64 KB of data.

### Why use fixed-size buffers?

Loading two complete files into memory could consume a large amount of RAM.

Chunk-based comparison keeps memory usage bounded, regardless of file size.

## 7. Reading File Chunks

Both files are read in chunks:

```cpp
first_file.read(
    first_buffer.data(),
    static_cast<std::streamsize>(first_buffer.size())
);

second_file.read(
    second_buffer.data(),
    static_cast<std::streamsize>(second_buffer.size())
);
```

The number of bytes actually read is obtained using:

```cpp
const std::streamsize first_read =
    first_file.gcount();

const std::streamsize second_read =
    second_file.gcount();
```

**Important:** `gcount()` tells us how many bytes were extracted by the most recent unformatted input operation.

This matters especially when the final chunk contains fewer than 64 KB.

## 8. Read Error Handling

The implementation checks stream states:

```cpp
if (first_file.bad() || second_file.bad())
{
    throw std::runtime_error(
        "Error while reading files during verification"
    );
}
```

It also checks failed reads that are not normal EOF conditions.

```cpp
if ((first_file.fail() && !first_file.eof()) ||
    (second_file.fail() && !second_file.eof()))
{
    throw std::runtime_error(
        "File read failed during verification"
    );
}
```

### Why distinguish EOF from an error?

Reaching the end of a file is normal.

An actual read failure is different and must not be treated as a successful comparison.

## 9. Comparing the Number of Bytes

```cpp
if (first_read != second_read)
{
    return false;
}
```

Both files should provide the same number of bytes for the corresponding read operation.

If the counts differ, their contents cannot match completely.

## 10. Comparing Actual Bytes

The implementation uses `std::equal()`:

```cpp
if (!std::equal(
        first_buffer.begin(),
        first_buffer.begin() + first_read,
        second_buffer.begin()))
{
    return false;
}
```

This compares the bytes that were actually read from the first buffer with the corresponding bytes in the second buffer.

If even one byte differs within the current chunks,
the function returns `false`.

The mismatch is detected after both current chunks
have been read.

If the current chunks match, reading continues.

## 11. End-of-File Verification

After comparing the current chunks, the implementation checks:

```cpp
if (first_file.eof() && second_file.eof())
{
    // Final metadata verification is performed here.
}
```

Both files must reach EOF after all their bytes have matched.

After successful comparison, the implementation retrieves their metadata again and compares it with the original snapshots.

This checks whether file size or last modification time changed during verification.

If the final metadata checks succeed, the function returns `true`.

If only one file reaches EOF, the function returns `false`.

This provides best-effort protection against concurrent file modifications.

## 12. Why This Verification Is Important

Consider these two files:

```text
File A: Hello World
File B: Hello World
```

Their sizes and SHA-256 hashes match, and their bytes also match.

Result:

```text
files_are_identical() = true
```

Now consider:

```text
File A: Hello World
File B: Hello World!
```

Their sizes differ, so the function returns `false` immediately.

For two files with equal sizes but different contents, the byte comparison identifies the difference.

## 13. Performance and Memory

The comparison reads both files sequentially.

For files of size N:

- Time complexity: O(N)
- Auxiliary buffer memory: 2 × 64 KB
- First buffer: 64 KB
- Second buffer: 64 KB
- Total comparison buffer memory: 128 KB

This excludes stream buffers and other implementation-dependent
memory overhead.

The comparison stops early when it finds a mismatch.

If the files are identical, the complete contents must be read.

## 14. Role in Duplicate Detection

Byte-by-byte verification is the final content verification stage in dupfind.

The overall process is:

1. File-size prefilter reduces candidates.
2. SHA-256 hashing groups likely matches.
3. Byte-by-byte verification confirms matching content.
4. Only verified files are reported as duplicates.

This makes duplicate detection more reliable than relying on file sizes or hashes alone.

## 15. Important Limitation

The comparison reads files sequentially, but it does not create an immutable filesystem snapshot.

Another process could modify or replace a file while verification is running.

The implementation checks file size and last modification time before and after comparison. These checks provide best-effort detection of file changes.

However, they cannot guarantee detection of every possible concurrent modification, such as changes that preserve the checked metadata or certain path-replacement races.

Therefore, byte-by-byte verification should not be considered an atomic snapshot of filesystem contents.

## 16. Key Takeaways

1. Matching file sizes do not prove identical contents.
2. Matching SHA-256 hashes are not absolute proof.
3. Binary mode is necessary for byte-accurate comparison.
4. `gcount()` provides the actual number of bytes read.
5. `std::equal()` compares the corresponding bytes.
6. Fixed-size buffers prevent memory usage from growing with file size.
7. Both files must reach EOF after matching completely.
8. Byte-by-byte verification provides an additional safeguard against theoretical hash collisions.

---

**Related Files:**

- `concepts/04-sha256-hashing.md`
- `concepts/06-openssl-evp-streaming.md`
- `implementation/03-sha256-duplicate-grouping.md`

**Status:** Documented
