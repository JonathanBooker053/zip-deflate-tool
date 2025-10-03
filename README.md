# Zip Deflate Tool

This project is a from-scratch implementation of the ZIP format and the DEFLATE algorithm, built for **CS137: Algorithms in the Real World** at the California Institute of Technology during the spring term of 2024.  
It reproduces core functionality of the `zip` and `unzip` utilities, gradually adding features:

- Creating and extracting simple `.zip` archives (`myzip0`, `myunzip0`)
- Implementing DEFLATE decompression (`inflate`)
- Implementing DEFLATE compression with fixed Huffman codes (`huffman`)
- Adding LZ77 compression (`lz77`)
- Combining everything into full-featured `myzip` and `myunzip`

The goal is educational: by the end you understand how ZIP really works at the byte and bit level.

---

## Build Instructions

Requires a C++17 compiler. On Linux or macOS:

```bash
make
```

This produces binaries in the `bin/` directory:

- `myzip0`, `myunzip0`
- `inflate`
- `huffman`
- `lz77`
- `myzip`, `myunzip`

To remove build artifacts:

```bash
make clean
```

---

## Usage

Each binary corresponds to a stage of the project. All commands are run from the project root.

### 1. Basic Zip and Unzip

#### Create a simple archive (no compression):

```bash
bin/myzip0 archive.zip input.txt
```

This produces `archive.zip` containing `input.txt` (stored only, no compression).

#### Extract a simple archive:

```bash
bin/myunzip0 archive.zip
```

- If the archive used compression method `0` (stored), it outputs the original file.  
- If the archive used method `8` (DEFLATE), it outputs `<filename>.deflate` for later inflation.

---

### 2. DEFLATE Decompression

#### Inflate a `.deflate` file:

```bash
bin/inflate file.deflate
```

Outputs the decompressed file with `.deflate` stripped (e.g., `file.deflate → file`).

---

### 3. Compression Components

#### Huffman coding only:

```bash
bin/huffman input.txt
```

Outputs `input.txt.deflate` (Huffman-compressed, no LZ77).

#### LZ77 encoding only:

```bash
bin/lz77 input.txt
```

Outputs `input.txt.lz77` in human-readable format (e.g., `a<5,1>` for runs).

---

### 4. Full Zip/Unzip with Compression

#### Create compressed zip:

```bash
bin/myzip archive.zip input.txt
```

- Compresses with LZ77 + Huffman (DEFLATE, method 8).
- Produces a valid `.zip` archive with one file.

#### Extract compressed zip:

```bash
bin/myunzip archive.zip
```

Restores the file inside the archive.

---

## Notes and Limitations

- Only single-file `.zip` archives are supported.
- Compression is limited to method 0 (stored) and method 8 (DEFLATE).  
- Multi-file, multi-disk, encrypted, or corrupted archives are **not** supported.  
- Huffman uses fixed codes per spec; dynamic Huffman is not implemented for compression.  
- LZ77 uses a baseline algorithm (not fully optimal but spec-compliant).  

---

## References

- [ZIP file format (PKWARE APPNOTE)](https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT)  
- [DEFLATE format RFC 1951](https://www.ietf.org/rfc/rfc1951.txt)  