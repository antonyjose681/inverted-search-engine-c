# Inverted Search Engine

![Language](https://img.shields.io/badge/Language-C11-blue.svg)
![Build](https://img.shields.io/badge/Build-Makefile-brightgreen.svg)
![License](https://img.shields.io/badge/License-MIT-yellow.svg)

A fast, modular, memory-safe **Inverted Index Search Engine** written in strict ISO **C11** by **Antony**.

It parses multiple `.txt` documents, builds a sorted hash-table-backed inverted index mapping every unique word to the files in which it appears (along with per-file occurrence frequencies), supports case-insensitive lookups, and persists/restores the index via structured backup files.

---

## Features

- **27-Bucket Hash Table + Nested Linked Lists**:
  - Buckets `0–25` map alphabetic words (`a–z` / `A–Z`).
  - Bucket `26` safely stores numeric and non-alphabetic tokens (e.g., `2026`).
  - Words inside each bucket (`MainNode`) and filenames per word (`SubNode`) are maintained in **sorted order** for deterministic display and early-exit search.
- **Robust File Validation**: Verifies `.txt` extensions, rejects unreadable or empty files, and deduplicates command-line input files before indexing.
- **Incremental Indexing & Deduplication**: Tracks already-indexed files so restoring from a backup and then running **Create Database** only indexes new files without double-counting existing ones.
- **Fast Search**: Case-insensitive lookup across the target hash bucket with per-file word frequency reporting.
- **Atomic Backup Persistence**: Exports the index to a clean delimited `.txt` backup file and validates backups in a staged index before loading so corrupt files never leave partial state.
- **Strict C11 & Memory-Safe**: Builds with `-std=c11 -Wall -Wextra -Werror -pedantic` and passes AddressSanitizer & UndefinedBehaviorSanitizer checks with zero leaks.

---

## Architecture

```text
Hash Table (27 buckets)
┌──────┐     ┌─────────────────────────────┐     ┌────────────────────────────┐
│ [00] │ ──► │ MainNode: "and"             │ ──► │ MainNode: "Antony"         │ ──► NULL
│ (a)  │     │ file_count: 2               │     │ file_count: 2              │
└──────┘     │ sub_list ──┐                │     └────────────────────────────┘
  ...        └────────────┼────────────────┘
┌──────┐                  ▼
│ [26] │     ┌─────────────────────────┐     ┌─────────────────────────┐
│(0-9) │     │ SubNode                 │ ──► │ SubNode                 │ ──► NULL
└──────┘     │ file: file1.txt         │     │ file: file2.txt         │
             │ word_count: 2           │     │ word_count: 2           │
             └─────────────────────────┘     └─────────────────────────┘
```

---

## Project Structure

```text
.
├── .github/
│   └── workflows/
│       └── ci.yml                  # GitHub Actions CI (GCC & Clang + ASan/UBSan)
├── include/
│   └── inverted_search.h           # Public structs, enums, and function prototypes
├── src/
│   ├── main.c                      # CLI argument handling & interactive menu
│   ├── file_list.c                 # Input file validation & singly linked list
│   ├── database.c                  # Hash table, word tokenizer, sorted insert, display
│   ├── search.c                    # Bucket lookup with early-exit traversal
│   └── persistence.c               # Backup save & atomic restore/update
├── sample_data/
│   ├── file1.txt                   # Sample input document 1
│   ├── file2.txt                   # Sample input document 2
│   └── file3.txt                   # Sample input document 3
├── tests/
│   └── test_inverted_search.c      # Automated unit & integration test suite
├── .gitignore
├── LICENSE
├── Makefile
└── README.md
```

---

## Getting Started

### Prerequisites

- A C11-compatible compiler (`gcc` or `clang`)
- `make` (optional; you can also compile directly with `gcc`)

### Build

```bash
make
```

Or compile manually without `make`:

```bash
mkdir -p build
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude src/*.c -o build/inverted_search
```

### Run

Run with the bundled sample files:

```bash
make run
```

Or pass your own `.txt` files:

```bash
./build/inverted_search sample_data/file1.txt sample_data/file2.txt sample_data/file3.txt
```

You can also start with no arguments to restore an existing backup or add files interactively:

```bash
./build/inverted_search
```

---

## Sample Session

```text
============================================================
                 INVERTED SEARCH ENGINE
                    Author: Antony
============================================================

Validating command-line input files...
[OK]    Added 'sample_data/file1.txt' to the indexing queue.
[OK]    Added 'sample_data/file2.txt' to the indexing queue.
[OK]    2 valid file(s) ready for indexing.

---------------------- MAIN MENU ---------------------------
  1. Create Database
  2. Display Database
  3. Search Database
  4. Update Database (Restore from Backup)
  5. Save Database   (Export to Backup)
  6. Exit
------------------------------------------------------------
Enter your choice (1-6): 1
[OK]    Indexed 'sample_data/file1.txt'.
[OK]    Indexed 'sample_data/file2.txt'.
[OK]    Database creation completed.

Enter your choice (1-6): 3
Enter the word to search: Antony

Match found: "Antony" (Bucket [00], appears in 2 file(s))
  -> sample_data/file1.txt          : 1 time(s)
  -> sample_data/file2.txt          : 1 time(s)

Enter your choice (1-6): 5
Enter the filename (.txt) to save database: backup.txt
[OK]    Database saved successfully to 'backup.txt'.
```

---

## Backup File Format

Saved backup files store one indexed word per line in the following delimited format:

```text
#<bucket_index>;<word>;<file_count>;<filename_1>;<word_count_1>;...;#
```

Example:

```text
#0;accurately;1;sample_data/file2.txt;1;#
#0;and;2;sample_data/file1.txt;2;sample_data/file2.txt;2;#
#0;Antony;2;sample_data/file1.txt;1;sample_data/file2.txt;1;#
#26;2026;1;sample_data/file2.txt;1;#
```

---

## Testing & Verification

Run the automated unit & integration test suite:

```bash
make test
```

Run tests with **AddressSanitizer** and **UndefinedBehaviorSanitizer**:

```bash
make sanitize
```

Clean build artifacts:

```bash
make clean
```

---

## Author

**Antony**

## License

This project is licensed under the [MIT License](LICENSE).
