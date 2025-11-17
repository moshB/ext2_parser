# EXT2 Parser

## Overview

This project implements a lightweight EXT2 filesystem parser written in C. It enables reading, navigating, and modifying metadata inside a raw EXT2 filesystem image. The project uses Linux's original EXT2 structures from `ext2_correct.h` and includes custom logic for handling superblocks, group descriptors, inodes, directory entries, and file contents.

## Features

* **EXT2OpenFS** — Opens a RAW EXT2 disk image, loads superblock and group descriptors.
* **EXT2GetFileInode** — Resolves filesystem paths (e.g., `/dir1/another.txt`) and returns inode numbers.
* **EXT2ReadBytes** — Reads file data using direct block pointers.
* **EXT2GetFileSize** — Retrieves file size from the inode.
* **EXT2Chmod** — Modifies file permissions (i_mode) and writes them back to the inode table.

## Project Structure

```
ext2_parser/
├── bin/
│   ├── debug/
│   └── release/
├── include/
│   ├── ext2_correct.h
│   └── ext2.h
├── src/
│   └── ext2.c
├── test/
│   └── ext2_test.c
└── makefile
```

## Build Instructions

### Build the project

```
make
```

### Build a specific target

```
make TARGET=bin/debug/ext2.out
```

### Clean object files

```
make clean
```

## Usage Example

```c
ext2_t *fs = EXT2OpenFS("ext2.img");
int inode = EXT2GetFileInode(fs, "/dir1/another.txt");
int size = EXT2GetFileSize(fs, inode);
char *buf = malloc(4096);
ext2ReadBytes(fs, inode, buf, 4096);
EXT2Chmod(fs, inode, 1222);
EXT2CloseFS(fs);
```

## Implementation Details

* Superblock is read from offset **1024 bytes**.
* Group descriptors are loaded from the block following the superblock.
* Inodes are located in the inode table using the formula:

  ```
  inode_table_block + index * inode_size
  ```
* Directory traversal parses `ext2_dir_entry_2` entries.
* Supports only direct blocks (no indirection).

## Requirements

* Linux-based system
* GCC
* A valid EXT2 filesystem image

## Author

**Moshe Buyum**
