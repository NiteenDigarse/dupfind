# dupfind --- Concept Notes

**Project:** dupfind --- Duplicate File Finder\
**Version target:** v1.0.0\
**Language:** C++20\
**Platform goal:** Linux and Windows\
**Purpose:** Understand the important concepts behind the current
duplicate-detection and reporting implementation.

------------------------------------------------------------------------

## 1. What Is a Duplicate File Finder?

A duplicate file finder identifies files that have identical content,
even when:

-   Their filenames are different.
-   They are stored in different directories.
-   Their paths are different.

For example:

``` text
Documents/report.txt
Backup/report-copy.txt
Downloads/old-report.txt
```

These files are duplicates only if their actual contents match. Matching
filenames or file sizes alone is not enough to prove that two files are
identical.

**Core idea:** Compare file metadata first to reduce work, then compare
file content to establish identity.

## 2. Duplicate Detection Pipeline

The high-level detection pipeline is:

1.  Traverse the requested directory.
2.  Identify eligible regular files.
3.  Group files by file size.
4.  Ignore size groups containing fewer than two files.
5.  Calculate SHA-256 hashes for candidates.
6.  Group candidates by hash.
7.  Verify matching-hash candidates byte by byte.
8.  Report verified duplicate groups.

``` text
Directory
   |
   v
File discovery
   |
   v
Group by file size
   |
   v
SHA-256 hashing
   |
   v
Group by hash
   |
   v
Byte-by-byte verification
   |
   v
Verified duplicate groups
```

Each stage reduces unnecessary work or increases confidence in the
result.

## 3. File-Size Prefilter

File size is a cheap first filter.

If two files have different sizes, they cannot have identical
byte-for-byte contents.

Example:

``` text
file-A.txt = 100 bytes
file-B.txt = 100 bytes
file-C.txt = 250 bytes
```

Only `file-A.txt` and `file-B.txt` need to be compared as possible
duplicates.

**Important:** Equal size does not prove equality. Two unrelated files
can have the same size.

The size prefilter improves performance by avoiding hashing files that
cannot possibly match another file by size.

## 4. Cryptographic Hashing --- SHA-256

A cryptographic hash function maps input data of arbitrary length to a
fixed-size digest.

SHA-256 produces a 256-bit digest, normally represented as 64
hexadecimal characters.

Example:

``` text
Input:  hello
SHA-256:
2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824
```

The same input produces the same digest. A small change in input
normally produces a very different digest.

### Why use hashing?

Comparing complete contents of every possible file pair would be
expensive. Hashing gives a compact fingerprint that helps group likely
matches.

### Important limitation

A hash match is strong evidence, but it is not a mathematical proof that
two files are identical. Hash collisions are theoretically possible:
different inputs can produce the same digest.

That is why dupfind performs an additional byte-by-byte comparison
before reporting duplicates.

## 5. Streaming Hashing and the 64 KB Buffer

A large file should not be loaded entirely into memory just to calculate
its hash.

Instead, dupfind reads the file in chunks using a 64 KB buffer:

``` text
File
 |
 +--> Read 64 KB --> Update SHA-256 state
 |
 +--> Read 64 KB --> Update SHA-256 state
 |
 +--> Read remaining bytes
 |
 v
Finalize digest
```

The hash state is updated after each chunk. The final digest represents
the complete file.

**Benefits:**

-   Memory use does not grow with file size.
-   Large files can be processed.
-   The same fixed-size buffer can be reused.

The implementation uses OpenSSL's EVP digest interface:

-   `EVP_MD_CTX_new()` creates a digest context.
-   `EVP_DigestInit_ex()` initializes SHA-256.
-   `EVP_DigestUpdate()` feeds file chunks into the digest.
-   `EVP_DigestFinal_ex()` produces the final digest.
-   `EVP_MD_CTX_free()` releases the context.

The context is managed with RAII (`std::unique_ptr` and a custom
deleter) so it is released automatically.

## 6. Byte-by-Byte Verification

After two files have the same size and SHA-256 digest, dupfind compares
their contents directly.

The comparison also uses fixed-size buffers rather than loading both
files completely into memory.

Conceptually:

``` text
Read chunk from file A
Read matching chunk from file B
Compare the bytes
 |
 +--> Different: files are not identical
 |
 +--> Same: continue
 |
 v
Both files reach EOF together: identical
```

This final check protects the result against a theoretical SHA-256
collision.

## 7. Hash Collisions and Multiple Content Clusters

A hash collision occurs when two different contents produce the same
hash.

If several files share a digest, they must not automatically be treated
as one duplicate group.

The safe approach is to compare actual content and form separate
verified clusters when necessary.

**Rule:** A duplicate group must contain files that have matching
content, not merely matching hashes.

## 8. Filesystem Traversal and File Types

A directory scan can encounter:

-   Regular files
-   Directories
-   Symbolic links
-   Inaccessible entries
-   Entries that disappear or change while scanning

dupfind is intended to process regular files and traverse directories
without following symbolic links by default.

### Why avoid following symbolic links?

A symbolic link points to another filesystem path. Following it can:

-   Cause the same content to be scanned through multiple paths.
-   Lead outside the requested directory tree.
-   Create traversal cycles in some filesystem layouts.

The current safety policy is to skip symbolic links rather than follow
them.

### Inaccessible entries

A robust scanner should distinguish between:

-   An inaccessible root directory, where the scan cannot begin.
-   An inaccessible nested directory, which can be skipped while
    scanning other accessible directories.
-   An individual unreadable file, which can be skipped with a warning.

This allows the scan to continue where possible without silently
treating an incomplete scan as a fully successful read of every file.

## 9. File Changes During Scanning

A file may be modified while dupfind is hashing or comparing it.

This creates a consistency problem: the bytes read may not represent one
stable version of the file.

The implementation uses file metadata checks around content operations
as a best-effort way to detect changes.

**Limitation:** Metadata checks such as size and modification time
cannot guarantee detection of every possible concurrent modification.
For example, a same-size modification combined with a restored timestamp
may evade a simple metadata check.

Do not describe this as a perfect snapshot or a strict filesystem lock.

## 10. Recoverable Storage Estimate

For a verified duplicate group containing `N` files of size `S`, dupfind
estimates the potentially reclaimable storage as:

\[ `\text{Estimated reclaimable bytes}`{=tex} = (N - 1) `\times `{=tex}S
\]

Example:

``` text
Three identical files
Each file = 100 bytes

Estimated reclaimable = (3 - 1) × 100
                      = 200 bytes
```

This assumes one copy is retained and the other copies could be removed.

**Important:** This is an estimate, not a promise of actual storage
recovery. dupfind is read-only and does not delete files.

## 11. JSON Report Preflight Validation

When a user requests a JSON report, the output destination should be
checked before the potentially expensive scan begins.

The preflight validation checks that:

-   The destination does not already exist.
-   The parent directory can be accessed.
-   The parent path is a directory.
-   Unsafe destinations such as an existing path or dangling symbolic
    link are rejected.

The report writer should also validate the destination immediately
before creating the file. This second check helps reduce the chance of
overwriting a file if the filesystem changes between preflight and
writing.

**Important limitation:** A preflight check followed by file creation is
still subject to a time-of-check/time-of-use race if another process
creates the destination in between. Strong no-overwrite guarantees
require an atomic create-new operation supported by the platform.

## 12. Read-Only Safety Principle

dupfind's job is to find and report duplicates, not to decide which
files should be deleted.

The application should:

-   Read files for scanning and comparison.
-   Generate reports when requested.
-   Never automatically delete or modify scanned files.

Any future deletion feature would require a separate, explicit safety
design and user confirmation. It is not part of the current v1.0 goal.

## 13. Key Takeaways

1.  Different file sizes prove that files cannot be identical.
2.  Equal file sizes do not prove that files are identical.
3.  SHA-256 efficiently groups likely matches.
4.  A matching hash is not absolute proof because collisions are
    theoretically possible.
5.  Byte-by-byte verification confirms the content match.
6.  Streaming keeps memory usage bounded for large files.
7.  Symbolic links are skipped by default for safer traversal.
8.  Filesystem errors should be handled at the appropriate scope.
9.  Recoverable storage is an estimate based on retaining one copy.
10. dupfind remains read-only and never automatically deletes files.
11. JSON output paths should be validated before scanning and checked
    again before writing.

------------------------------------------------------------------------

## Suggested file location

Save this document as:

``` text
docs/notes/concept-notes.md
```
