# 04 – SHA-256 Hashing

## 1. What is SHA-256?

SHA-256 stands for Secure Hash Algorithm 256.

It is a cryptographic hash function that converts input data into a fixed-size 256-bit hash value.

Regardless of input size, the output is always 256 bits.

## 2. SHA-256 Output

A 256-bit hash is commonly represented as 64 hexadecimal characters.

Calculation:

- 1 hexadecimal character = 4 bits
- 256 bits / 4 = 64 hexadecimal characters

Example:

```text
ba7816bf8f01cfea414140de5dae2223
b00361a396177a9cb410ff61f20015ad
```

## 3. Important Properties

| Property | Explanation |
|---|---|
| Fixed output | Always produces 256 bits |
| Deterministic | Same input produces the same hash |
| Avalanche effect | Small input changes cause significant hash changes |
| One-way | Original data cannot practically be recovered |
| Collision resistance | Finding two different inputs with the same hash is computationally extremely difficult |

## 4. Why Does dupfind Need SHA-256?

dupfind needs to identify files containing identical data, even when their filenames or locations differ.

SHA-256 allows us to compare file content through their hashes.

Example:

```text
A.txt = Hello World
B.txt = Hello World
C.txt = Hello C++
```

Expected result:

- A.txt and B.txt produce the same hash.
- C.txt produces a different hash.

## 5. File Size Optimization

Before calculating SHA-256, dupfind will compare file sizes.

Example:

```text
A.txt = 10 MB
B.txt = 20 MB
```

These files cannot contain identical complete data because their sizes differ.

Therefore, hashing both files is unnecessary.

Planned pipeline:

1. Compare file sizes.
2. Skip hashing when sizes differ.
3. Hash files with matching sizes.
4. Group files with matching SHA-256 hashes.

## 6. Collision Limitation

A hash collision occurs when two different inputs produce the same hash.

SHA-256 is designed to make such collisions computationally extremely difficult, but it does not mathematically guarantee that collisions are impossible.

## 7. Role in dupfind

SHA-256 will be the core content-verification mechanism of dupfind.

It will help identify duplicate files independently of their filenames and directory locations.

## 8. Key Takeaways

- SHA-256 produces a 256-bit hash.
- Its hexadecimal representation contains 64 characters.
- Identical inputs produce identical hashes.
- Different file sizes can be filtered before hashing.
- Hash collisions are theoretically possible.
- SHA-256 is suitable for practical duplicate detection.

## 9. Learning Status

- [x] SHA-256 fundamentals
- [x] Hash properties
- [x] Hexadecimal representation
- [x] File-size optimization
- [x] Collision limitation
- [ ] SHA-256 implementation
- [ ] Hash engine testing
