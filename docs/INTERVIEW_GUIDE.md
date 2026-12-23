# Inverted Search Engine — Layman's & Interview Preparation Guide

**Project:** Inverted Search Engine in **C11** *(the 2011 official international standard version of the C programming language — modern, clean, and portable across computers)*  
**Author:** Antony  

---

## 1. Introduction, Abstract & How to Describe It in an Interview

### Plain-English Abstract
Imagine you have 500 text documents and want to find which documents mention the word **"Antony"**.  
- The slow way is opening all 500 files and reading every single line every time you search.
- The smart way is building a **book index** (just like the alphabetical index at the back of a textbook) **once**. After that, whenever you search a word, you jump straight to that letter's section and immediately see **which files contain the word** and **how many times** it appears in each file.

That "back-of-the-book index" for text files is called an **Inverted Index** *(a lookup table that maps each word to the files where it appears)*, and searching through it is called **Inverted Search**.

---

### How to Describe This Project to an Interviewer (Ready-to-Speak Scripts)

Use the script that matches how much time the interviewer gives you:

#### A. 30-Second Pitch *(Best for HR rounds or "Give me a quick overview")*
> *"I built an **Inverted Search Engine** in **C11** *(the 2011 ISO standard version of C)* using a **27-bucket Hash Table** *(an array of 27 slots for A–Z plus numbers/symbols)* and **sorted nested Linked Lists**. Normally, searching text across multiple files means scanning every file from start to finish every time. My engine reads the files once, builds an alphabetical word-to-file index with per-file occurrence counts, and lets you search any word almost instantly—plus save and restore the database from a backup file. I also wrote 75 automated tests and verified zero memory leaks using **ASan/UBSan** *(runtime memory and bug sanitizers)* and **GitHub Actions CI** *(automated cloud build/test checks)*."*

#### B. 2-Minute Technical Walkthrough *(Best for Technical / Core C Interviews)*
Speak in this exact **4-part order (Problem → Design → Key Features → Engineering Quality)**:

1. **The Problem (15 sec):**  
   > *"When you search for a word across many text files using brute-force scanning, you re-read every file on every query. Search engines like Google and Elasticsearch solve this using an **Inverted Index**, which flips the mapping from `File → Words` to `Word → Files and Counts`."*

2. **My Architecture & Data Structures (40 sec):**  
   > *"I implemented this in strict **ISO C11** with zero external libraries, split cleanly into 5 modules (`file_list.c`, `database.c`, `search.c`, `persistence.c`, `main.c`). In memory, I use a **27-bucket Hash Table**—buckets `0–25` for `a–z` (case-insensitive) and bucket `26` for numbers and non-alphabetic tokens. Each bucket stores a sorted linked list of `MainNode`s (one per unique word), and each `MainNode` points to a sorted linked list of `SubNode`s storing each filename and its word count."*

3. **Core Features & Edge Cases Solved (40 sec):**  
   > *"The CLI supports 5 main operations: **Create**, **Display**, **Search**, **Update (Restore)**, and **Save**. While building it, I handled real-world edge cases: strict `.txt` validation and duplicate filtering, a punctuation-stripping tokenizer so tokens like `easy!!!` don't pollute the index, case-insensitive search with **early exit** *(stopping as soon as alphabetical order passes the target word)*, **atomic staged backup restore** *(loading into a temporary copy first so corrupt backups never break live data)*, and tracking already-indexed files so running Create after Restore never double-counts old files."*

4. **Testing & Reliability (25 sec):**  
   > *"I compiled everything with `-Wall -Wextra -Werror -pedantic`, built a 75-assertion automated test suite, verified zero memory leaks or undefined behavior with **AddressSanitizer** and **UndefinedBehaviorSanitizer**, and added a **GitHub Actions CI** workflow that tests every push on both **GCC** and **Clang**."*

#### C. 5-Step Speaking Checklist *(If You Ever Get Nervous)*
Just remember the acronym **P-D-W-E-T**:
1. **P — Purpose:** *"Like a textbook's back index — maps words to files + counts for fast lookup."*
2. **D — Data Structure:** *"27-bucket Hash Table → sorted `MainNode` (word) → sorted `SubNode` (file + count)."*
3. **W — Workflow:** *"Validate `.txt` files → Create → Display → Search → Save → Restore & extend."*
4. **E — Edge Cases:** *"Bucket 26 for digits, atomic rollback on corrupt backup, no double-counting after restore, safe `fgets`/`strtol` menu input."*
5. **T — Testing:** *"75 automated C tests + ASan/UBSan zero leaks + GitHub Actions CI on GCC & Clang."*

#### D. Ready-to-Use Resume Bullet Points
- **Inverted Search Engine (C11, Data Structures, Linux/WSL, GitHub Actions)**
  - Designed and built a modular full-text indexing engine in strict **ISO C11** using a **27-bucket Hash Table** with sorted nested **Singly Linked Lists** (`MainNode` → `SubNode`) for fast word lookup and per-file frequency tracking.
  - Implemented strict CLI file validation, punctuation-aware word tokenization, case-insensitive early-exit search, and **atomic staged backup persistence** with incremental indexing deduplication.
  - Authored a **75-assertion C test suite**, verified zero memory leaks and undefined behavior with **ASan/UBSan**, and automated cross-compiler builds (**GCC** & **Clang**) via **GitHub Actions CI**.

#### E. Interview Do's & Don'ts
- **Do** start with the 10-second **"back-of-the-book index"** analogy — interviewers love when you explain complex ideas simply.
- **Do** mention **why** you chose `MainNode` + `SubNode` (avoids wasting fixed array memory per word) and **how you tested** it (75 tests + ASan/UBSan).
- **Don't** dive straight into line-by-line C syntax before explaining *what* problem the project solves.
- **Don't** downplay it as *"just a basic student project"* — frame it accurately as a **memory-safe, tested, modular systems project in strict C11**.

---

## 2. What Is This Project?

This project is a **CLI** *(Command-Line Interface — a text-based program you run inside a terminal)* text indexing and search engine written in **C11** *(2011 standard C)* that turns raw `.txt` files into a fast, searchable **in-memory database** *(data stored directly in RAM for ultra-fast access while the program runs)*.

### Normal (Forward) Search vs. Inverted Search

| Feature | Normal (Forward) Search | Inverted Search (This Project) |
| :--- | :--- | :--- |
| **Mapping Direction** | `File ──► Words` | `Word ──► Files + Counts` |
| **Everyday Analogy** | Flipping every page of a book from page 1 | Looking up a topic in the back-of-book index |
| **Upfront Work** | None | One-time indexing (or quick restore from backup) |
| **Search Speed** | Slow — re-reads every file every query | Fast — jumps directly to 1 of 27 hash buckets |
| **Frequency Info** | Must recount every time | Stored directly per file |

### Simple 2-File Example

Suppose we have two tiny files:
- **`file1.txt`**: `"Antony loves C11 and C11"`
- **`file2.txt`**: `"Antony builds fast search"`

After indexing, the inverted index stores:

| Bucket *(Slot)* | Word | File Count | File Occurrences |
| :---: | :--- | :---: | :--- |
| `[00]` (A) | `and` | 1 | `file1.txt (1)` |
| `[00]` (A) | `Antony` | 2 | `file1.txt (1), file2.txt (1)` |
| `[01]` (B) | `builds` | 1 | `file2.txt (1)` |
| `[02]` (C) | `C11` | 1 | `file1.txt (2)` |
| `[05]` (F) | `fast` | 1 | `file2.txt (1)` |
| `[11]` (L) | `loves` | 1 | `file1.txt (1)` |
| `[18]` (S) | `search` | 1 | `file2.txt (1)` |

---

## 3. Uses of This Project (Real-World Relevance)

Inverted indexes are the backbone of almost every modern search product:

1. **Web Search Engines (Google, Bing):** Crawl billions of web pages once and map every word to the list of matching URLs.
2. **E-Commerce Search (Amazon, Flipkart):** Instantly match product keywords (e.g., `"wireless mouse"`) across millions of product listings.
3. **Code Editors & IDEs** *(Integrated Development Environments like VS Code, IntelliJ)*: Power fast "Search Across Project" and symbol lookup.
4. **Databases & Log Analytics** *(Elasticsearch, Apache Lucene, PostgreSQL **GIN** — Generalized Inverted Index)*: Search millions of server logs or documents in milliseconds.
5. **Interview / Portfolio Value:** Demonstrates hands-on mastery of C **pointers** *(variables that store memory addresses)*, **dynamic memory management** *(requesting RAM on demand with `malloc` and releasing it with `free`)*, **hashing** *(converting a word into a numeric bucket index)*, **separate chaining** *(linking multiple items that land in the same bucket)*, linked lists, **file I/O** *(reading/writing files on disk)*, input safety, and automated testing.

---

## 4. Implementation of This Project

### What Does "27-Bucket Hash Table" Mean? *(Plain-English Breakdown)*

Break the phrase into 3 simple parts:
1. **Hash Table:** An array of pointers (`MainNode *buckets[27]`) where a tiny formula (**hash function**) converts a word directly into an array index number in **1 instant step**.
2. **Bucket:** One numbered slot (like one drawer in a filing cabinet) inside that array. Every word that maps to the same slot number is stored inside that bucket's linked list.
3. **Why `27`?**
   - The English alphabet has **26 letters (`A` to `Z`)** → **Buckets `0` to `25`** (treating uppercase and lowercase as the same letter, e.g., `'A'` and `'a'` both go to Bucket `0`).
   - Text files can also contain words that do **not** start with a letter, like years (`"2026"`) or underscore identifiers (`"_temp"`) → **1 extra catch-all Bucket `26`**.
   - **26 alphabetic buckets + 1 non-alphabetic bucket = 27 buckets total (`0` through `26`).**

#### How the Formula Works in C (`compute_hash_index` in [database.c](../src/database.c))
In computers, lowercase letters have consecutive **ASCII** *(numeric character code)* values: `'a' = 97`, `'b' = 98`, `'c' = 99`, ..., `'z' = 122`.  
So subtracting `'a'` gives the exact bucket number:

| Word | First Letter | Formula (`tolower(word[0]) - 'a'`) | Bucket Index |
| :--- | :---: | :--- | :---: |
| `"Antony"` / `"and"` | `'A'` / `'a'` | `97 - 97` | **`0`** |
| `"built"` / `"buckets"` | `'b'` | `98 - 97` | **`1`** |
| `"C11"` / `"code"` | `'C'` / `'c'` | `99 - 97` | **`2`** |
| `"Search"` / `"search"` | `'S'` / `'s'` | `115 - 97` | **`18`** |
| `"zebra"` | `'z'` | `122 - 97` | **`25`** |
| `"2026"` / `"_id"` | `'2'` / `'_'` | Not a letter → catch-all | **`26`** |

**Why this makes search fast:** If your database has 1,000 words, searching `"Antony"` calculates `0` in one step and looks **only** inside `buckets[0]`, instantly skipping the other 26 buckets (~96% of all words).

---

### Core Data Structures ([inverted_search.h](../include/inverted_search.h))

Think of the data structure like a **27-drawer filing cabinet**:
- **Drawers `0` to `25`** hold words starting with letters `A` through `Z` (**case-insensitive** — treats `'A'` and `'a'` as the same drawer).
- **Drawer `26`** holds words starting with numbers or symbols (like `2026`).
- Inside each drawer is a **sorted chain of Word cards (`MainNode`)**.
- Attached to each Word card is a **sorted chain of File sticky-notes (`SubNode`)** recording each filename and how many times the word appeared in it.

```mermaid
flowchart LR
    subgraph HT["Hash Table (27 Buckets)"]
        B0["Bucket 00 (A/a)"]
        B1["Bucket 01 (B/b)"]
        B26["Bucket 26 (0-9 / Other)"]
    end

    B0 --> M1["MainNode: 'and'<br/>file_count: 2"]
    M1 --> M2["MainNode: 'Antony'<br/>file_count: 2"]
    M2 --> NULL1["NULL (end of list)"]

    M2 --> S1["SubNode: file1.txt<br/>word_count: 1"]
    S1 --> S2["SubNode: file2.txt<br/>word_count: 1"]
    S2 --> NULL2["NULL (end of list)"]

    B26 --> M3["MainNode: '2026'<br/>file_count: 1"]
    M3 --> S3["SubNode: file2.txt<br/>word_count: 1"]
```

| Struct *(Custom Data Type)* | Plain-English Role | Key Fields |
| :--- | :--- | :--- |
| `FileNode` | Queue of validated `.txt` files (and list of already-indexed files) | `filename`, `next` |
| `MainNode` | One unique word inside a hash bucket | `word`, `file_count`, `sub_list`, `next` |
| `SubNode` | One file entry for a word | `filename`, `word_count`, `next` |
| `InvertedIndex` | Master container holding the whole database state | `buckets[27]`, `indexed_files`, `total_words`, flags |

### Project Folders Explained *(Why the Project Is Organized This Way)*

Instead of dumping every file into one messy folder, the project follows **standard professional C project layout**:

| Folder | Tracked in Git? | Plain-English Purpose |
| :--- | :---: | :--- |
| **`include/`** | Yes | Holds public `.h` **header files** *(shared blueprints: structs, constants, and function declarations used by multiple `.c` files)* |
| **`src/`** | Yes | Holds all `.c` **source code files** *(the actual program logic, split cleanly by feature)* |
| **`sample_data/`** | Yes | Holds ready-to-use `.txt` input files so anyone cloning the repo can immediately run demos and tests |
| **`tests/`** | Yes | Holds automated test code kept separate from production `src/` code so tests never bloat the main binary |
| **`.github/workflows/`** | Yes | Special hidden folder recognized automatically by GitHub to run **GitHub Actions CI** *(cloud build & test robots)* on every push |
| **Root (`/`)** | Yes | Top-level project configuration and documentation (`Makefile`, `README.md`, `LICENSE`, `.gitignore`) |
| **`build/`** *(auto-created)* | No *(ignored)* | Created automatically by `make` to store compiled `.o` **object files** *(intermediate machine code)* and executable binaries (`inverted_search`, test binaries) — keeps the repo clean and is deleted by `make clean` |
| **`.git/`** *(hidden)* | Internal | Managed automatically by Git to store your commit history, branches (`main`), and repository metadata |

---

### Complete File-by-File Breakdown *(All 15 Project Files)*

| Folder / File | Plain-English Responsibility |
| :--- | :--- |
| **Header (`include/`)** | |
| [inverted_search.h](../include/inverted_search.h) | Shared blueprint defining constants (`HASH_TABLE_SIZE = 27`, `MAX_WORD_LEN`), `Status` **enum** *(named result codes)*, all 4 structs (`FileNode`, `SubNode`, `MainNode`, `InvertedIndex`), and public function declarations |
| **Core Source (`src/`)** | |
| [main.c](../src/main.c) | Entry point (`main()`). Handles **CLI** *(command-line)* arguments, displays the 6-option interactive menu, safely reads user input (`fgets` + `strtol`), and frees all RAM on exit |
| [file_list.c](../src/file_list.c) | Validates input filenames (strict `.txt` check, exists, non-empty, deduplicated) and manages the `FileNode` singly linked list |
| [database.c](../src/database.c) | Core indexing engine: initializes/frees the 27-bucket hash table, tokenizes `.txt` files (stripping punctuation), computes hash buckets (`0–26`), performs sorted insertion, and displays the formatted table |
| [search.c](../src/search.c) | Performs fast lookup (`search_database`) by hashing the query word directly to 1 bucket and scanning its sorted chain case-insensitively with **early exit** |
| [persistence.c](../src/persistence.c) | Exports the database (`save_database`) into `#bucket;word;fcount;file;count;#` lines and restores backups (`update_database`) using **atomic staged loading** *(all-or-nothing validation)* |
| **Sample Data (`sample_data/`)** | |
| [file1.txt](../sample_data/file1.txt) | First sample text document for demos and tests |
| [file2.txt](../sample_data/file2.txt) | Second sample document with shared words plus numeric token `2026` *(demonstrates Bucket `26`)* |
| [file3.txt](../sample_data/file3.txt) | Third sample document used to demonstrate incremental indexing after restoring a backup without double-counting |
| **Tests (`tests/`)** | |
| [test_inverted_search.c](../tests/test_inverted_search.c) | Automated unit & integration test suite running **75 assertions** *(pass/fail checks)*, verified with **ASan** *(AddressSanitizer)* and **UBSan** *(UndefinedBehaviorSanitizer)* |
| **Build, Docs & GitHub (Root & `.github/`)** | |
| [Makefile](../Makefile) | Build automation script providing one-command shortcuts: `make` (build), `make run` (demo), `make test` (unit tests), `make sanitize` (ASan/UBSan checks), and `make clean` (delete `build/`) |
| [README.md](../README.md) | GitHub homepage documentation showing project overview, architecture diagram, build/run steps, sample session, and backup file format |
| [LICENSE](../LICENSE) | Open-source **MIT License** *(allows others to use/learn from the code with attribution)* under `Copyright (c) 2026 Antony` |
| [.gitignore](../.gitignore) | Instructs Git to ignore compiled files (`build/`, `*.o`, `*.out`), temporary `backup.txt` files, and editor/OS clutter |
| [ci.yml](../.github/workflows/ci.yml) | **GitHub Actions CI** workflow that automatically builds, runs all 75 tests, and runs sanitizers on both **GCC** and **Clang** on every push/PR |

---

## 5. Technologies, Tech Stack, Libraries & Functions Used

### A. Tech Stack & Tools Used

| Category | Technology / Tool | Plain-English Role in This Project |
| :--- | :--- | :--- |
| **Programming Language** | **C (ISO C11)** *(2011 international standard C)* | Core language for high speed, direct memory control, and zero external dependencies |
| **Compilers** | **GCC** *(GNU C Compiler)* & **Clang** *(LLVM C Compiler)* | Translates `.c` source files into fast machine-code binaries (`build/inverted_search`) |
| **Build Automation** | **GNU Make** (`Makefile`) | Automates compiling, running, testing, sanitizer checks, and cleaning in 1 command (`make`) |
| **Memory & Bug Checkers** | **ASan** *(AddressSanitizer)* & **UBSan** *(UndefinedBehaviorSanitizer)* | Runtime tools that detect memory leaks, out-of-bounds access, and hidden C bugs |
| **Testing Framework** | **Custom C Test Harness** ([test_inverted_search.c](../tests/test_inverted_search.c)) | Lightweight zero-dependency test suite with 75 automated pass/fail assertions |
| **Version Control** | **Git** & **GitHub** | Tracks code history cleanly on `main` and hosts the project portfolio |
| **CI/CD Pipeline** | **GitHub Actions** ([ci.yml](../.github/workflows/ci.yml)) | Cloud automation that builds & tests every push on Ubuntu with both GCC and Clang |
| **Runtime Environment** | **Linux / WSL (Ubuntu 24.04)** *(Windows Subsystem for Linux)* | POSIX-compliant terminal environment for running `gcc`, `make`, and sanitizers |
| **Data Storage** | **Flat Delimited `.txt` Files** (`#bucket;word;...;#`) | Lightweight human-readable disk persistence without needing a heavy SQL server |

> [!NOTE]
> **Interview Highlight:** This project has **zero third-party library dependencies** — it runs purely on the **C11 Standard Library**, meaning anyone with a standard C compiler can build and run it anywhere.

---

### B. Standard C Libraries (`#include <...>`) Used

| Header File | Plain-English Purpose | Where It Is Used |
| :--- | :--- | :--- |
| `<stdio.h>` | **Standard Input/Output** *(reading/writing files and printing to the terminal)* | `inverted_search.h`, `test_inverted_search.c` (and transitively all `src/*.c`) |
| `<stdlib.h>` | **Standard Library** *(dynamic memory allocation `malloc`/`free`, string-to-number `strtol`, exit codes)* | `database.c`, `file_list.c`, `main.c`, `persistence.c`, `test_inverted_search.c` |
| `<string.h>` | **String & Memory Utilities** *(comparing, copying, measuring, splitting strings)* | `database.c`, `file_list.c`, `main.c`, `persistence.c`, `search.c`, `test_inverted_search.c` |
| `<ctype.h>` | **Character Helpers** *(checking letters/digits/spaces and converting to lowercase)* | `database.c`, `main.c`, `search.c` |
| `<stddef.h>` | **Standard Definitions** *(defines `size_t` for safe sizes and `NULL` for empty pointers)* | `inverted_search.h` |
| `<errno.h>` | **Error Number Flag** *(global `errno` variable checked after `strtol` to catch number overflows)* | `main.c`, `persistence.c` |
| `<limits.h>` | **Numeric Limits** *(provides `INT_MAX` so parsed backup counts never overflow `int`)* | `persistence.c` |

---

### C. Key Built-in C Standard Library Functions Used

| Group | Function(s) | Plain-English Explanation |
| :--- | :--- | :--- |
| **File Handling** | `fopen()`, `fclose()` | Opens a file from disk (read `"r"` or write `"w"`) and closes it cleanly when done |
| **File Inspection** | `fseek()`, `ftell()`, `feof()`, `ferror()` | Jumps to end of file to check byte size (`fseek`/`ftell`), detects end-of-file (`feof`), and catches disk write errors (`ferror`) |
| **Reading / Writing** | `fgetc()`, `fgets()`, `getchar()`, `printf()`, `fprintf()`, `fputs()` | Reads 1 character (`fgetc`/`getchar`) or 1 safe line (`fgets`), writes formatted output to terminal (`printf`) or files (`fprintf`/`fputs`) |
| **Dynamic Memory** | `malloc()`, `free()` | Allocates RAM on the **heap** *(flexible runtime memory)* for `FileNode`, `MainNode`, `SubNode`, and frees it before exit |
| **String Operations** | `strlen()`, `strcmp()`, `strncpy()`, `strchr()`, `strtok()`, `memmove()` | Measures length (`strlen`), compares strings (`strcmp`), bounded copy (`strncpy`), finds a character (`strchr`), splits backup lines on `";"` (`strtok`), shifts trimmed input safely (`memmove`) |
| **Safe Number Parsing** | `strtol()` | Safely converts user menu text and backup numbers to integers while detecting invalid letters or overflow |
| **Character Checks** | `isalpha()`, `isalnum()`, `isspace()`, `tolower()` | Checks if a character is a letter (`isalpha`), letter/digit (`isalnum`), whitespace (`isspace`), or converts uppercase to lowercase (`tolower`) |
| **Test Cleanup** | `remove()` | Deletes temporary test files created during automated test runs |

---

### D. Custom Functions Built in This Project (Module by Module)

#### 1. File Validation & Queue ([file_list.c](../src/file_list.c))
- `has_txt_extension()` — Checks that a filename strictly ends with `.txt` (and isn't just `".txt"`).
- `file_list_contains()` — Checks whether a filename is already in a `FileNode` linked list.
- `file_list_count()` — Counts total nodes in a file linked list.
- `file_list_append()` — Adds a unique filename to the end of the linked list.
- `validate_and_add_file()` — Runs all checks (`.txt`, exists, non-empty, not duplicate) and queues valid files.
- `validate_cli_arguments()` — Loops through all command-line `argv[]` filenames and validates each one.
- `free_file_list()` — Releases all `FileNode` memory to prevent leaks.

#### 2. Core Hash Table & Database ([database.c](../src/database.c))
- `init_index()` — Initializes all 27 buckets to `NULL` and resets counters/flags.
- `destroy_index()` — Frees every `SubNode`, `MainNode`, and `indexed_files` entry.
- `compute_hash_index()` — Maps `'a'..'z'`/`'A'..'Z'` to bucket `0..25` and digits/others to bucket `26`.
- `compare_words_ci()` — Portable case-insensitive string comparison (replaces non-standard `strcasecmp`).
- `compare_words_order()` — Case-insensitive primary sort with exact `strcmp` tie-breaker for deterministic order.
- `create_sub_node()` / `create_main_node()` *(internal `static` helpers)* — Allocates and safely initializes nodes with `next = NULL`.
- `upsert_sub_node()` *(internal `static` helper)* — Increments `word_count` if filename exists for a word, or inserts a sorted new `SubNode`.
- `insert_word_occurrence()` — Inserts or updates a `(word, filename, count)` entry in sorted order inside its bucket.
- `read_next_word()` *(internal `static` helper)* — Character-by-character punctuation-stripping tokenizer.
- `index_single_file()` — Skips already-indexed files, reads every word from one `.txt` file, and records it as indexed.
- `create_database()` — Iterates through queued files and builds/extends the inverted index.
- `display_database()` — Prints all buckets `00..26` in an aligned table with a summary footer.

#### 3. Fast Search ([search.c](../src/search.c))
- `search_database()` — Hashes the query word to 1 bucket and scans the sorted chain case-insensitively with early exit.

#### 4. Backup Save & Restore ([persistence.c](../src/persistence.c))
- `parse_non_negative_int()` *(internal `static` helper)* — Strictly validates integer tokens from backup files using `strtol` + `errno` + `INT_MAX`.
- `trim_trailing_newline()` *(internal `static` helper)* — Strips `\r` and `\n` cleanly (handles both Linux LF and Windows CRLF files).
- `save_database()` — Validates database & `.txt` filename, then serializes all buckets to `#bucket;word;fcount;file;count;#` lines.
- `parse_backup_line()` *(internal `static` helper)* — Strictly validates and parses one `#...#` record into the staged index.
- `update_database()` — Performs atomic staged restoration from a backup `.txt` file into an empty index.

#### 5. CLI & Interactive Menu ([main.c](../src/main.c))
- `read_line_trimmed()` *(internal `static` helper)* — Safe `fgets`-based line reader that flushes overflow and trims whitespace.
- `read_menu_choice()` *(internal `static` helper)* — Safe integer menu parser using `strtol` (never loops on invalid input).
- `print_banner()` / `print_menu()` — Displays the project header and 6-option menu.
- `main()` — Orchestrates CLI validation, menu dispatch, and leak-free shutdown.

#### 6. Automated Test Suite ([test_inverted_search.c](../tests/test_inverted_search.c))
- `test_extension_and_hashing()` — Verifies `.txt` checks and buckets `0..26`.
- `test_cli_validation()` — Verifies duplicates, missing files, wrong extensions, and empty files.
- `test_create_sorted_and_search()` — Verifies sorted bucket order, deduplication, exact/case-insensitive/bucket-26 search.
- `test_save_restore_and_incremental_update()` — Verifies backup save, corrupt backup rejection, restore, and incremental create without double-counting.

---

## 6. How the Project Works (Step-by-Step)

```mermaid
flowchart TD
    Start["Run ./build/inverted_search file1.txt file2.txt"] --> Val["1. Validate CLI Files<br/>(.txt? Exists? Non-empty? Not duplicate?)"]
    Val --> Menu["Interactive Main Menu"]
    Menu --> Opt1["Option 1: Create Database<br/>Skip already-indexed files, tokenize, hash, sort-insert"]
    Menu --> Opt2["Option 2: Display Database<br/>Print sorted buckets 00..26 & summary"]
    Menu --> Opt3["Option 3: Search Database<br/>Hash query -> scan 1 bucket -> early exit"]
    Menu --> Opt4["Option 4: Update Database<br/>Load backup into staged index -> validate -> commit"]
    Menu --> Opt5["Option 5: Save Database<br/>Write #bucket;word;fcount;file;wcount;# lines"]
    Menu --> Opt6["Option 6: Exit<br/>Free every FileNode, MainNode & SubNode"]
```

### Walkthrough of a Real Session
1. **Launch & Validate:** You run `./build/inverted_search sample_data/file1.txt sample_data/file2.txt`. The validator verifies both end with `.txt`, exist, aren't empty, and aren't duplicates.
2. **Create Database (Option 1):** Each file is read character-by-character. Punctuation (`!`, `,`, `.`, `;`, `#`) is stripped so `"search!"` and `"search"` are treated cleanly as `"search"`. Each word is hashed to bucket `0..26` and inserted in alphabetical order.
3. **Display Database (Option 2):** Walks buckets `0` through `26` and prints every word, how many files contain it, and each `(filename, count)` pair.
4. **Search Database (Option 3):** Typing `"antony"` hashes `'a'` → bucket `0`, walks the sorted list, finds `"Antony"`, prints matching files & counts, and stops as soon as words pass `"antony"` alphabetically.
5. **Save Database (Option 5):** Writes a flat backup file (`backup.txt`) where each line is `#bucket;word;file_count;file1;count1;...;#` (**serialization** — converting memory structures into savable text).
6. **Restore & Extend (Option 4 → Option 1):** On a future run, you restore `backup.txt` first (**deserialization** — turning saved text back into memory structures). All restored filenames are automatically recorded in `indexed_files`. If you then run **Create Database** with `file1.txt`, `file2.txt`, and a brand-new `file3.txt`, the engine **skips `file1.txt` and `file2.txt`** and indexes **only `file3.txt`**—preventing double-counting.

---

## 7. Time & Space Complexity (Interview Cheat Sheet)

> **What is Big-O notation (`O(...)`)?** It is a simple way to measure how fast an algorithm grows as data gets bigger. `O(1)` = instant/constant time, `O(N)` = grows directly with the number of items `N`.

Let $W$ be total unique words, $B = 27$ be the number of hash buckets, $k \approx W/27$ be average words per bucket, and $F$ be the number of files containing a word.

| Operation | Brute-Force File Scan | Inverted Search (This Project) |
| :--- | :--- | :--- |
| **Search a word** | $O(\text{total characters across all files})$ | $O(k)$ *(scans only 1 of 27 buckets, with early exit)* |
| **Insert a word occurrence** | N/A | $O(k + F)$ *(sorted bucket insert + sorted sub-list update)* |
| **Display entire index** | N/A | $O(W + \sum F)$ *(visits every `MainNode` and `SubNode` once)* |
| **Save / Restore backup** | N/A | $O(W + \sum F)$ |
| **Memory (Space)** | $O(1)$ | $O(W + \sum F)$ |

---

## 8. Layman & Interviewer Q&A Roleplay

Imagine I am a **curious layman / technical interviewer** grilling you about your project. Here are the most likely questions and crisp, confident answers you can give.

---

### Round 1: Layman Questions (Simple "Why & What" Questions)

#### Q1: *"I already have Ctrl+F or `grep` (a Linux command that searches text inside files) on my computer. Why does Inverted Search even exist?"*
**Answer:**  
`Ctrl+F` and `grep` scan every file line by line **every single time** you search. For 2 small files that feels instant, but across 100,000 files or millions of web pages, reading everything from disk on every query is way too slow. Inverted Search pays a small cost **once** to organize all words into an index, so every future search jumps directly to the answer in milliseconds.

#### Q2: *"Why is it called 'Inverted'? What is upside down?"*
**Answer:**  
Normally, a file points to the words inside it (`file1.txt → "Antony", "C11"`). An inverted index flips that relationship upside down so each **word** points to the files containing it (`"Antony" → file1.txt, file2.txt`). That flipped lookup table is why it's called an *inverted* index.

#### Q3: *"What happens if I close the program? Do I lose all my indexed data?"*
**Answer:**  
In-memory data is freed when the program exits, so I implemented **Save Database** and **Update (Restore) Database**. Saving exports the entire hash table into a lightweight `.txt` backup file, and next time you can restore it directly into memory without re-parsing all the original documents.

#### Q4: *"What if a text file has punctuation like `easy!!!` or numbers like `2026`?"*
**Answer:**  
My **tokenizer** *(word splitter)* (`read_next_word`) reads files character-by-character and strips surrounding punctuation so `easy!!!` is cleanly stored as `easy`, and **delimiters** *(separator characters like `;` and `#`)* never corrupt the backup format. For numbers like `2026`, the hash function routes any non-alphabetic word to **bucket `26`** so both indexing and searching work safely without crashing.

#### Q5: *"What if a user types garbage like `abc` in the menu or passes a missing/empty file?"*
**Answer:**  
The **CLI** *(command-line)* validator checks every file for `.txt` extension, readability, non-zero size, and duplicates—skipping invalid ones with clear messages instead of crashing. For menu input, I used `fgets()` *(safe line reader)* + `strtol()` *(safe string-to-integer converter)* instead of raw `scanf("%d")`, so typing `abc` simply prints an error and re-shows the menu cleanly.

---

### Round 2: C & Data Structures Interview Questions

#### Q6: *"Why did you choose a Hash Table of Linked Lists instead of a single Linked List or a plain Array?"*
**Answer:**  
- A **plain array** has a fixed size and expensive shifting when inserting words in sorted order.
- A **single linked list** requires linear $O(W)$ traversal *(checking words one by one from start to end)* across *all* words for every lookup.
- A **27-bucket Hash Table with Separate Chaining** *(storing colliding words as a linked list inside each bucket)* partitions the word space immediately in $O(1)$ *(constant instant time)* using the first character, cutting search length dramatically while still growing dynamically with `malloc` *(runtime memory allocation)* as new words arrive.

#### Q7: *"Why do you have TWO linked list structures—`MainNode` and `SubNode`?"*
**Answer:**  
It models a **one-to-many relationship** cleanly without wasting memory:
- One unique word (`MainNode`) can appear in 1 file or in 500 files.
- Instead of storing a fixed array of 500 filenames inside every word (which wastes huge memory for rare words), each `MainNode` points to a dynamic `SubNode` linked list that allocates memory **only** for the files where that word actually appears.

#### Q8: *"How do you handle hash collisions (when two different words map to the same bucket)?"*
**Answer:**  
Using **Separate Chaining** *(each bucket points to a linked list of words that landed there)*. Since all words starting with `'a'`/`'A'` hash to bucket `0` (e.g., `"accurately"`, `"and"`, `"Antony"`), they are chained together via `MainNode->next`. Better yet, I insert them in **sorted alphabetical order** so display output is **deterministic** *(always in the same predictable order)* and `search_database()` can stop early as soon as `compare_words_ci(curr->word, query) > 0`.

#### Q9: *"How does your search handle uppercase vs. lowercase letters?"*
**Answer:**  
During indexing, I preserve the original word casing (e.g., `"Antony"`, `"Search"`, `"search"`), while hashing by `tolower(word[0]) - 'a'` so both `"Search"` and `"search"` live in the same bucket (`18`). During search, `compare_words_ci()` performs a **case-insensitive** *(ignores capital vs. small letters)* comparison across that bucket, so searching `"antony"` finds `"Antony"` and searching `"search"` returns both `"Search"` and `"search"`.

#### Q10: *"Walk me through what happens if someone restores a backup file and THEN selects 'Create Database'."*
**Answer:**  
This is a classic **edge case** *(tricky real-world scenario)* where naive implementations double-count files. In my design, `InvertedIndex` maintains an `indexed_files` list. When `update_database()` restores `backup.txt`, it records every restored filename in `indexed_files`. Later, when `create_database()` runs on the CLI file queue, `index_single_file()` checks `file_list_contains(index->indexed_files, filename)`—automatically skipping already-indexed files and indexing only genuinely new ones.

#### Q11: *"What if the backup file is corrupted halfway through?"*
**Answer:**  
`update_database()` uses **atomic staged loading** *(all-or-nothing loading via a temporary copy)*. It parses the backup file into a temporary `InvertedIndex staged` structure first, validating `#` markers, bucket bounds (`0..26`), hash consistency (`compute_hash_index(word) == bucket`), positive counts, and exact token counts. If any line fails validation, `destroy_index(&staged)` frees everything and the live database remains completely untouched.

#### Q12: *"Why did you use fixed char buffers inside structs instead of `strdup()` (a helper function that allocates and copies a string)?"*
**Answer:**  
`strdup()` is a **POSIX** *(Unix/Linux-specific standard)* extension, not part of strict **ISO C11** *(universal standard C)*, so it fails under `-std=c11 -pedantic` *(strict standard-compliance compiler flags)*. Using bounded `char word[MAX_WORD_LEN]` and `char filename[MAX_FILENAME_LEN]` with careful length checks keeps the code 100% portable ISO C11, reduces the number of `malloc`/`free` calls, and eliminates extra leak paths.

#### Q13: *"How do you guarantee there are no memory leaks, buffer overflows (writing past the end of a memory buffer), or undefined behavior (bugs where C produces unpredictable crashes)?"*
**Answer:**  
Four layers of defense:
1. Every `malloc` is checked for `NULL` *(out-of-memory check)* and every pointer (`next`, `sub_list`) is explicitly initialized to `NULL`.
2. `destroy_index()` frees every `SubNode`, `MainNode`, and `FileNode` before exit.
3. All compilation uses `-std=c11 -Wall -Wextra -Werror -pedantic` *(strict compiler flags that turn every warning into an error)*.
4. I wrote a 75-assertion test suite in [test_inverted_search.c](../tests/test_inverted_search.c) and run it under **AddressSanitizer (ASan)** *(runtime memory bug & leak detector)* and **UndefinedBehaviorSanitizer (UBSan)** *(runtime invalid-operation detector)* (`make sanitize`), plus automated **GitHub Actions CI** *(Continuous Integration — cloud robots that automatically compile & test code on every GitHub push)* on both **GCC** *(GNU C Compiler)* and **Clang** *(LLVM C Compiler)*.

---

### Round 3: Deep-Dive & System Design Follow-Up Questions

#### Q14: *"A 27-bucket hash table works great for a few thousand words. What breaks if you index 10 million unique words?"*
**Answer:**  
With only 27 buckets, each bucket chain would average ~370,000 nodes, slowing lookup down toward a slow linear scan. To scale to millions of words, I would:
1. Replace the 1st-letter hash with a full-string hash function like **FNV-1a** or **djb2** *(fast mathematical formulas that mix every letter of a word into a well-spread bucket number)* over a **dynamically resizing hash table** *(automatically doubles bucket count whenever the **load factor** — average items per bucket — passes `0.75`)*, or use a **Trie** *(prefix tree ideal for autocomplete)* / **B-Tree** *(disk-friendly balanced tree used in databases)*.
2. Assign each file a small integer `doc_id` instead of repeating full filename strings in every `SubNode`, saving huge RAM.
3. Persist **postings lists** *(the list of matching documents for each word)* to disk (like Apache Lucene segments) when the index outgrows RAM.

#### Q15: *"How would you upgrade this engine to rank results like Google or support phrase search like `'inverted search'`?"*
**Answer:**  
- **Relevance Ranking:** I already store per-file word frequency (`word_count`, called **TF** — *Term Frequency*) and how many files contain the word (`file_count`, called **DF** — *Document Frequency*). Adding total document count $N$ immediately allows computing **TF-IDF** *(Term Frequency–Inverse Document Frequency — scores words higher if they appear often in one doc but rarely overall)* or **BM25** *(modern search-engine ranking formula)* and sorting matched files by highest score.
- **Phrase Search:** Store a list of **word positions** *(e.g., word #4, word #19 in the file)* inside each `SubNode`. A phrase `"inverted search"` matches a document when `"search"` appears right after `"inverted"` (`position(inverted) + 1`).

#### Q16: *"What common bugs in C Inverted Search implementations did you specifically avoid?"*
**Answer:**  
1. **Uninitialized `sublink` pointers** after `malloc` causing random **segfaults** *(segmentation faults — crashes from accessing invalid memory)*.
2. **Negative array indexing in `search_database`** (`tolower(word[0]) - 'a'`) crashing when searching digits or symbols.
3. **Weak `.txt` validation** using `strstr(name, "txt")` *(substring search that mistakenly accepts `txtfile.csv`)*.
4. **Opening files before validating filenames** in `save_database`, leaking `FILE *` handles and creating unwanted empty files.
5. **Unbounded `scanf("%s")`** buffer overflows and infinite loops on non-numeric menu input.
6. **Double-counting files** when running Create after Restore.

#### Q17: *"How did you verify that your project works properly?"*
**Answer:**  
I verified it at three levels:
1. **Unit & Integration Tests (`make test`)**: 75 assertions testing individual helper functions *(unit tests)* and full multi-step workflows *(integration tests)* like save → restore → incremental create.
2. **Runtime Sanitizers (`make sanitize`)**: Confirmed zero heap leaks, zero out-of-bounds accesses, and zero undefined behavior using ASan + UBSan.
3. **End-to-End CLI Testing & GitHub Actions CI**: Verified live interactive sessions and configured [ci.yml](../.github/workflows/ci.yml) to compile and test automatically on both GCC and Clang.

---

### Round 4: Tricky C Internals, Pointers & Edge-Case Grilling

#### Q18: *"Why do `file_list_append(FileNode **head, ...)` and `free_file_list(FileNode **head)` take a double pointer (`**head` — a pointer to a pointer) instead of a single pointer (`*head`)?"*
**Answer:**  
In C, all function arguments are **passed by value** *(the function receives a copy of the variable)*. If I only passed `FileNode *head`, changing `head` inside the function—such as inserting the very first node when `*head == NULL`, or setting `*head = NULL` after freeing to avoid a **dangling pointer** *(a pointer still pointing to freed memory)*—would only change the local copy, not the caller's pointer. Passing `FileNode **head` lets the function safely update the caller's actual head pointer.

#### Q19: *"Why do you cast characters to `(unsigned char)` before calling `isalpha()`, `isalnum()`, or `tolower()`?"*
**Answer:**  
In C, a plain `char` can be signed *(able to hold negative values like `-128` to `127`)* on many platforms. Passing a negative value (other than `EOF`) into `<ctype.h>` functions is officially **undefined behavior** *(can crash or misbehave unpredictably)* if a file ever contains accented or non-ASCII bytes. Casting to `(unsigned char)` guarantees a safe `0..255` range every time.

#### Q20: *"Why did you mark parameters as `const` *(read-only promise)* in `display_database(const InvertedIndex *index)` and `search_database(const InvertedIndex *index, ...)`?"*
**Answer:**  
This is called **const-correctness** *(telling both the compiler and other developers that a function will only read data, never modify it)*. Display and search should never mutate the hash table; marking them `const` lets the compiler catch accidental writes at compile time instead of turning them into runtime bugs.

#### Q21: *"Why are helper functions like `read_next_word()`, `upsert_sub_node()`, and `parse_backup_line()` declared `static`?"*
**Answer:**  
In C, `static` on a function gives it **internal linkage** *(makes it private to that `.c` file)*. That way, other modules can only call the clean public API declared in [inverted_search.h](../include/inverted_search.h), preventing **symbol collisions** *(two files accidentally having helper functions with the same name)* and enforcing clean **encapsulation** *(hiding internal implementation details)*.

#### Q22: *"What happens if a file contains a giant 200-character word when `MAX_WORD_LEN` is 64?"*
**Answer:**  
In `read_next_word()`, I store up to `MAX_WORD_LEN - 1` (`63`) characters plus the `'\0'` **null terminator** *(end-of-string marker)*, and keep reading and discarding the rest of that token until the next delimiter. That prevents both a **buffer overflow** *(writing past the 64-byte array)* and **token splitting** *(accidentally cutting one giant word into fake smaller words)*.

#### Q23: *"What happens if a backup file created on Windows (`\r\n` line endings) is restored on Linux (`\n` line endings)?"*
**Answer:**  
`trim_trailing_newline()` in [persistence.c](../src/persistence.c) strips **both** `'\n'` *(Line Feed)* and `'\r'` *(Carriage Return)* from the end of every line before validating the trailing `'#'`. So backup files work seamlessly across Windows and Linux without failing format validation.

#### Q24: *"Why do you have `#ifndef INVERTED_SEARCH_H` / `#define INVERTED_SEARCH_H` / `#endif` in your header file?"*
**Answer:**  
Those are **include guards** *(preprocessor protection)*. If a `.c` file indirectly includes `inverted_search.h` more than once, the compiler would normally throw "redefinition of `struct MainNode`" errors. Include guards ensure the compiler processes the header contents only once per **translation unit** *(single `.c` file being compiled)*.

#### Q25: *"Why did you use `strtol()` with `errno` instead of the simpler `atoi()` function?"*
**Answer:**  
`atoi()` *(ASCII-to-Integer)* cannot tell the difference between valid `"0"` and invalid garbage like `"abc"` (both return `0`), and it causes **undefined behavior** on integer overflow. `strtol()` *(String-to-Long)* provides an `endptr` *(points to where parsing stopped, catching `"12abc"`)* and sets `errno` on overflow, allowing strict input validation in both the menu and the backup parser.

---

### Round 5: Behavioral & Project-Ownership Questions

#### Q26: *"What was the trickiest problem or edge case you had to solve in this project?"*
**Answer:**  
Handling the **Restore → Create** workflow cleanly without corrupting or double-counting data. Two things had to work together:
1. Making `update_database()` **atomic** via a temporary `staged` index so a half-corrupted backup file never leaves half-loaded garbage in memory.
2. Tracking all restored filenames inside `index->indexed_files` so when the user later runs `create_database()` with a mix of old and new `.txt` files, previously restored files are skipped automatically instead of doubling their word counts.

#### Q27: *"Why did you split the project into 5 `.c` files and a `Makefile` instead of one single `main.c`?"*
**Answer:**  
**Modularity** *(separation of concerns)*. Separating CLI input (`main.c`), file validation (`file_list.c`), core hash table (`database.c`), search (`search.c`), and backup persistence (`persistence.c`) makes each file short, readable, and easy to test independently—in fact, [test_inverted_search.c](../tests/test_inverted_search.c) links directly against the 4 core modules without needing `main.c` at all. And the `Makefile` lets the compiler recompile only modified `.o` **object files** *(intermediate compiled files)*.

#### Q28: *"What is a current limitation of your project? For example, what if a `.txt` file is edited on disk AFTER it was indexed?"*
**Answer:**  
Right now, `indexed_files` tracks filenames, so if a user modifies `file1.txt` on disk later, the current session won't automatically detect the change—they would start a fresh index or save a new backup. In a v2 upgrade, I would store each file's **modification timestamp (`mtime`)** or **content hash** alongside the filename, plus add a `remove_file_from_index()` function to re-index only modified files. *(Interviewers love honest awareness of limitations paired with a clear upgrade path!)*

#### Q29: *"Why build this in C instead of Python (where a dictionary takes 10 lines)?"*
**Answer:**  
Python's `dict` hides how hashing, collision resolution, and memory management actually work under the hood. Building an Inverted Index from scratch in **C11** gives full control over memory layout (`MainNode` / `SubNode`), zero runtime overhead, and proves strong low-level systems fundamentals—pointers, manual `malloc`/`free` lifecycle, and strict sanitizer verification.

#### Q30: *"If you had one more week to extend this project, what would you add next?"*
**Answer:**  
Three high-impact upgrades:
1. **Multi-word ranked search** *(accepting a whole query like `"fast hash tables"` and ranking matching files by **TF-IDF** / total matched terms)*.
2. **Stop-word filtering** *(optionally skipping very common words like `"the"`, `"is"`, `"and"` to save RAM)*.
3. **Dynamic rehashing** *(expanding past 27 buckets automatically using a full-string hash like FNV-1a when indexing huge document collections)*.

---

## 9. Quick Plain-English Glossary of Terms

| Term | Plain-English Meaning |
| :--- | :--- |
| **C11** | The 2011 official ISO international standard version of the C language (successor to C89/C99). |
| **ISO C / `-pedantic`** | Pure, standard C that works on any compliant compiler without OS-only shortcuts. |
| **CLI** | Command-Line Interface — running a program by typing commands in a terminal. |
| **Hash Table** | An array where a formula (hash function) converts a key (word) directly into a slot index. |
| **Hash Collision** | When two different words map to the same slot (e.g., `"Antony"` and `"and"` both go to slot `0`). |
| **Separate Chaining** | Handling collisions by storing a linked list inside each hash table slot. |
| **Linked List** | A chain of heap-allocated nodes where each node holds data and a pointer to the next node. |
| **Pointer** | A variable that stores the memory address of another variable or node. |
| **`malloc` / `free`** | C functions to request RAM dynamically at runtime (`malloc`) and return it (`free`). |
| **Memory Leak** | Calling `malloc` without ever calling `free` — wastes RAM over time. |
| **Segfault** | Segmentation Fault — OS crashes your program because it touched invalid/unowned memory. |
| **Buffer Overflow** | Writing more characters into a fixed array than it can hold, corrupting nearby memory. |
| **Tokenizer** | Code that breaks raw sentences into clean individual words (tokens) without punctuation. |
| **Serialization / Deserialization** | Converting memory structures into a text file (`save`) and rebuilding them back (`update`). |
| **Atomic Staged Load** | Loading into a temporary copy first so a corrupt file never damages your live data. |
| **ASan / UBSan** | Compiler runtime checkers that catch memory leaks, out-of-bounds bugs, and undefined behavior. |
| **GCC / Clang** | The two most popular C compilers (`GNU C Compiler` and `LLVM Clang`). |
| **CI (GitHub Actions)** | Automated cloud checks that build and test your repo every time you push code to GitHub. |
| **POSIX** | Unix/Linux operating-system API standard (functions like `strdup` come from POSIX, not ISO C11). |
| **TF-IDF / BM25** | Scoring formulas search engines use to rank which matching document is most relevant. |

---

> [!TIP]
> **Quick Demo Tip for Interviews:** If an interviewer asks to see it run live, execute `make sanitize` first (to immediately show 75/75 passing tests with memory sanitizers), then run `./build/inverted_search sample_data/file1.txt sample_data/file2.txt` to walk through Create → Display → Search → Save → Restore + Incremental Update in under 2 minutes.
