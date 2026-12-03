# 05 — Hash Collision Handling

**Project:** dupfind — Duplicate File Finder  
**Category:** Implementation  
**Language:** C++20  
**Source File:** `src/main.cpp`  
**Related Function:** `find_duplicates()`

---

## 1. Objective

dupfind uses SHA-256 to group files that are likely to contain identical content.

However, a hash collision is theoretically possible.

A hash collision occurs when two different inputs produce the same hash digest.

**Objective:** Avoid reporting files as duplicates based only on matching SHA-256 hashes. Actual file contents must also be verified.

## 2. Why Collision Verification Is Necessary

SHA-256 produces a fixed-size 256-bit digest.

Different input files can theoretically produce the same digest.

Therefore:

```text
Same SHA-256 hash
       does not always mean
Same file contents
```

A reliable duplicate finder should not depend only on hash equality.

## 3. dupfind's Verification Strategy

dupfind uses three stages:

1. Group files by file size.
2. Group candidate files by SHA-256 digest.
3. Verify candidate contents using byte-by-byte comparison.

Files with the same digest are not automatically accepted as duplicates.

They must pass content verification.

## 4. Collision Handling Flow

```text
Files with same size
        |
        v
Calculate SHA-256
        |
        v
Group files by hash
        |
        v
Find existing content clusters
        |
        v
Compare candidate against
each cluster representative
        |
   +----+----+
   |         |
 Identical  Different
   |         |
   v         v
Add to      Try next
matching    content cluster
cluster         |
                v
         Any cluster matches?
                |
          +-----+-----+
          |           |
         Yes          No
          |           |
          v           v
       Add to      Create new
       cluster     content cluster
          |
          v
  At least two files
  in a content cluster?
          |
          v
  Report duplicate group
```

## 5. Multiple Content Clusters

The current implementation supports multiple verified content groups under the same SHA-256 digest.

For example:

```text
File A → hash-X → Content ABC
File B → hash-X → Content ABC
File C → hash-X → Content XYZ
File D → hash-X → Content XYZ
```

The implementation creates separate content clusters:

```text
Content Cluster 1:
    File A
    File B

Content Cluster 2:
    File C
    File D
```

Each candidate is compared against the representative of existing content clusters.

If the candidate matches a representative, it joins that cluster.

If no existing cluster matches, a new content cluster is created.

Only content clusters containing at least two successfully verified files are reported as duplicates.

## 6. Representative-Based Verification

The implementation uses a representative file for each content cluster.

The representative is the first file in that cluster:

```cpp
group.front()
```

Each new candidate is compared against the representative of every existing content cluster belonging to the same hash.

Conceptually:

```cpp
for (auto& group : content_groups)
{
    if (files_are_identical(group.front(), candidate))
    {
        group.push_back(candidate);
        // Candidate matched this content cluster.
    }
}
```

If no existing representative matches, the candidate starts a new content cluster.

This ensures that files with different contents are not grouped together merely because their hashes match.

## 7. Internal Group Identification

The implementation uses the original SHA-256 digest as the base group key.

When multiple verified content clusters exist under the same digest, collision-related suffixes distinguish their internal keys.

Example:

```text
hash-X
hash-X#collision-1
hash-X#collision-2
```

The original digest is preserved.

The reporting logic removes the `#collision-N` suffix when displaying the SHA-256 value.

These suffixes are internal identifiers, not part of the actual SHA-256 digest.

## 8. Role of Byte-by-Byte Verification

Collision verification depends on the content comparison function:

```cpp
files_are_identical(first, second)
```

This function checks whether the complete byte sequences match.

It provides the evidence needed to decide whether a candidate can be added to an existing content cluster.

Related implementation:

`04-byte-by-byte-file-verification.md`

## 9. Error Handling

Content verification can fail if a file becomes inaccessible or a read operation fails.

The `files_are_identical()` function throws an exception when it cannot retrieve file sizes, open files, or read their contents reliably.

The current `find_duplicates()` implementation catches verification exceptions while processing candidates.

Its behaviour is conservative:

- A verification failure generates a warning.
- The affected candidate is not incorrectly accepted as a duplicate.
- If the candidate cannot be verified against existing clusters, it is not added to a new cluster.
- Processing of other candidates can continue.

This avoids treating an unsuccessful comparison as proof of identical content.

## 10. Important Design Principles

1. Hash equality is used for candidate grouping.
2. Actual content equality determines verified duplicate membership.
3. Different contents must never be accepted as identical based only on matching hashes.
4. Each content cluster has its own representative.
5. Multiple content clusters under one digest are supported.
6. Verification failures must not produce false duplicate results.

## 11. Performance Considerations

The normal workflow is:

- File-size prefilter reduces candidates.
- SHA-256 groups likely matches.
- Byte comparison verifies matching candidates.
- Multiple content clusters are maintained when necessary.

For each candidate, the implementation may compare it against the representative of multiple existing content clusters under the same digest.

If files are identical, comparison reads their complete contents.

If a mismatch is found, comparison stops early.

In the normal case, where all files with the same SHA-256 digest also have identical contents, candidates generally join the first content cluster.

## 12. Important Limitation

Multiple content clusters provide protection against theoretical hash collisions, but filesystem changes can still occur during scanning and verification.

The implementation uses best-effort metadata checks. These cannot guarantee detection of every possible concurrent file modification or replacement.

The application therefore avoids treating failed verification as a successful match.

## 13. Key Takeaways

- A hash collision means different content can theoretically produce the same digest.
- Matching hashes alone are not sufficient to confirm duplicates.
- dupfind uses byte-by-byte verification.
- Each content cluster has its own representative file.
- Multiple content clusters under one digest are supported.
- Internal `#collision-N` suffixes distinguish separate content groups.
- Verification failures are handled conservatively.
- Only successfully verified groups containing at least two files are reported.

---

**Related Files:**

- `concepts/04-sha256-hashing.md`
- `concepts/06-openssl-evp-streaming-hashing.md`
- `implementation/03-sha256-duplicate-detection.md`
- `implementation/04-byte-by-byte-file-verification.md`

**Status:** Implemented; multiple content clusters with representative-based byte verification supported.