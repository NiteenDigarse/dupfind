# 03 – SHA-256 Duplicate Detection Implementation

## 1. Objective

Implement content-based duplicate file detection using SHA-256 hashing.

This stage processes file-size groups, calculates content hashes, and identifies candidate duplicate files.

Hash matches are subsequently verified through byte-by-byte comparison before files are classified as duplicates.

## 2. Functions Implemented

### 2.1 `calculate_sha256()`

This function calculates the SHA-256 hash of a file.

Implementation details:

- Opens files in binary mode.
- Uses the OpenSSL EVP API.
- Reads files in 64 KB chunks.
- Updates the SHA-256 digest incrementally.
- Generates a 32-byte binary digest.
- Converts the digest into a 64-character hexadecimal string.
- Returns the hexadecimal hash.
- Checks file metadata before and after hashing as a best-effort change-detection mechanism.
- Reports file-reading and hashing failures through exceptions.

The implementation uses streaming hashing instead of loading the complete file into memory.

### 2.2 `find_duplicates()`

This function receives files grouped by size and identifies duplicate candidates.

Implementation steps:

1. Receives the `FileGroups` collection.
2. Skips size groups containing fewer than two files.
3. Calculates SHA-256 hashes for candidate files.
4. Groups files according to their calculated hashes.
5. Handles hashing failures by warning and skipping affected files.
6. Performs byte-by-byte verification on files with matching hashes.
7. Separates files with different contents even if their hashes match.
8. Keeps only verified content groups containing at least two files.
9. Returns the final `DuplicateGroups` collection.

## 3. Optimization

### File-size prefiltering

File size is used as the first optimization stage.

Files with different sizes cannot have identical complete content, so their hashes do not need to be calculated.

Only files belonging to size groups containing at least two candidates proceed to hashing.

### Streaming SHA-256 hashing

The implementation reads files in 64 KB chunks.

This avoids loading entire files into memory and keeps the hashing buffer size independent of the total file size.

## 4. Hash Collision Handling

SHA-256 is designed to make collisions extremely unlikely, but a hash match is not mathematical proof that two files contain identical bytes.

Therefore, dupfind performs byte-by-byte verification after hash matching.

If files have the same hash but different contents:

- They are placed into separate content groups.
- Different content groups are not treated as duplicates.
- Collision-related group keys use a `#collision-N` suffix to distinguish groups.

This protects duplicate detection against theoretical hash collisions.

## 5. Byte-by-Byte Verification

Files with matching hashes are verified using `files_are_identical()`.

The function:

- Checks file metadata before comparison.
- Confirms that file sizes match.
- Reads both files in 64 KB chunks.
- Compares corresponding bytes.
- Checks for read errors.
- Performs a best-effort metadata check after successful comparison.

Only successfully verified identical files can belong to the same duplicate group.

If verification fails, the affected candidate is handled conservatively rather than being incorrectly classified as a duplicate.

## 6. Safety and Resource Management

- Files are opened in read-only binary mode.
- No files are deleted or modified.
- OpenSSL EVP resources are managed using RAII and `std::unique_ptr`.
- File-reading and hashing errors are reported.
- Hashing failures do not unnecessarily abort processing of all other candidates.
- Matching hashes alone are not considered sufficient proof of duplication.
- File metadata checks provide best-effort protection against files changing during processing.

**Important limitation:** Metadata checks use file size and last-write time. They cannot guarantee detection of every possible concurrent file modification or replacement.

## 7. Result

SHA-256-based duplicate candidate grouping is implemented and integrated with file-size grouping.

The duplicate-detection pipeline now follows these stages:

1. Recursive file scanning.
2. File-size grouping.
3. SHA-256 hashing.
4. Hash-based candidate grouping.
5. Byte-by-byte content verification.
6. Final duplicate group generation.

**Implementation Status:** SHA-256 Duplicate Detection – Completed