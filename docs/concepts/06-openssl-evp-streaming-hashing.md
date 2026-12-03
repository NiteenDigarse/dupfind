# 06 – OpenSSL EVP and Streaming Hashing

## 1. What is OpenSSL?

OpenSSL is an open-source cryptographic library.

It provides functionality for:

- Hashing
- Encryption and decryption
- TLS/SSL communication
- Digital signatures

### Project Connection

In dupfind, we use OpenSSL to calculate SHA-256 hashes of file contents.

## 2. What is EVP?

EVP stands for Envelope and is OpenSSL's high-level cryptographic API.

We use the EVP API for SHA-256 hashing instead of directly implementing the SHA-256 algorithm ourselves.

Benefits:

- Established cryptographic implementation
- Streaming hashing support
- Cross-platform support
- High-level API

## 3. What is a Hashing Context?

A hashing context is an object that maintains the internal state of a hashing operation.

Think of it as a workspace that remembers the data processed so far.

OpenSSL provides:

```cpp
EVP_MD_CTX_new();
```

This creates a new hashing context.

One context will be used for one file's hashing operation in our implementation.

## 4. EVP SHA-256 Functions

### A. EVP_MD_CTX_new()

Creates a new hashing context.

```cpp
EVP_MD_CTX* context = EVP_MD_CTX_new();
```

### B. EVP_DigestInit_ex()

Initializes the context with the SHA-256 algorithm.

```cpp
EVP_DigestInit_ex(
    context,
    EVP_sha256(),
    nullptr
);
```

Call this once at the beginning of a file's hashing operation.

### C. EVP_DigestUpdate()

Processes input data and updates the current hashing state.

```cpp
EVP_DigestUpdate(
    context,
    buffer,
    bytes_read
);
```

Call this repeatedly for every file chunk.

### D. EVP_DigestFinal_ex()

Finalizes the hashing operation and generates the final digest.

```cpp
unsigned char hash[EVP_MAX_MD_SIZE];
unsigned int hash_length = 0;

EVP_DigestFinal_ex(
    context,
    hash,
    &hash_length
);
```

### E. EVP_MD_CTX_free()

Releases the context resources.

```cpp
EVP_MD_CTX_free(context);
```

## 5. Streaming Hashing

Streaming hashing means processing file data in smaller chunks instead of loading the entire file into memory.

Example:

A file of 5 GB can be processed using a 64 KB buffer.

```text
5 GB File
    |
    v
Read 64 KB
    |
    v
EVP_DigestUpdate()
    |
    v
Read Next 64 KB
    |
    v
EVP_DigestUpdate()
    |
    v
Repeat Until EOF
    |
    v
EVP_DigestFinal_ex()
    |
    v
Final SHA-256 Hash
```

### Benefits

- Lower memory consumption
- Supports very large files
- Suitable for duplicate-file scanning

## 6. Important Context Rules

For one file:

1. Create one context.
2. Initialize SHA-256 once.
3. Update the context for every chunk.
4. Finalize once after reading the complete file.
5. Free the context.

Do not initialize the context again between chunks because doing so resets the hashing state.

For a new file, our implementation will create a fresh context.

## 7. SHA-256 Output

SHA-256 generates a 256-bit digest.

Its hexadecimal representation contains 64 characters.

Each hexadecimal character represents 4 bits.

Therefore:

256 / 4 = 64 hexadecimal characters.

## 8. Project Connection

In dupfind, the hashing module will:

1. Open a file in binary mode.
2. Create an EVP context.
3. Initialize SHA-256.
4. Read the file in 64 KB chunks.
5. Update the hashing context for each chunk.
6. Generate the final digest.
7. Convert the digest into a hexadecimal string.
8. Release resources.

Files with matching sizes will be hashed and their hashes compared to identify duplicate candidates.

## 9. Important Notes

- File size comparison is an optimization, not proof of equality.
- SHA-256 collisions are theoretically possible.
- File read errors must be handled.
- Context resources must always be released.
- Hashing must not modify the original files.

**Learning Status:** Concept 06 – Completed