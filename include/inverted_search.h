#ifndef INVERTED_SEARCH_H
#define INVERTED_SEARCH_H

/**
 * @file inverted_search.h
 * @author Antony
 * @date 2026-12-20
 * @brief Public definitions, data structures, and function prototypes for
 *        the Inverted Search Engine.
 *
 * The inverted index maps unique words extracted from text files to the
 * files in which they appear and their per-file occurrence frequencies.
 * Words are partitioned across a 27-bucket hash table:
 *   - Buckets 0..25 : Alphabetic words ('a'..'z', case-insensitive bucket key)
 *   - Bucket 26     : Numeric or non-alphabetic tokens
 */

#include <stddef.h>
#include <stdio.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/
#define HASH_TABLE_SIZE   27
#define MAX_WORD_LEN      64
#define MAX_FILENAME_LEN  128
#define MAX_LINE_LEN      4096

/*---------------------------------------------------------------------------
 * Status Codes
 *---------------------------------------------------------------------------*/
typedef enum {
    STATUS_FAILURE = 0,
    STATUS_SUCCESS = 1,
    STATUS_DUPLICATE = 2,
    STATUS_EMPTY_FILE = 3,
    STATUS_INVALID_FORMAT = 4,
    STATUS_NOT_FOUND = 5
} Status;

/*---------------------------------------------------------------------------
 * Data Structures
 *---------------------------------------------------------------------------*/

/**
 * Singly linked list node for storing validated input filenames.
 */
typedef struct FileNode {
    char filename[MAX_FILENAME_LEN];
    struct FileNode *next;
} FileNode;

/**
 * Secondary linked list node storing per-file word frequency.
 */
typedef struct SubNode {
    char filename[MAX_FILENAME_LEN];
    int word_count;
    struct SubNode *next;
} SubNode;

/**
 * Primary linked list node inside a hash table bucket representing a word.
 */
typedef struct MainNode {
    char word[MAX_WORD_LEN];
    int file_count;
    SubNode *sub_list;
    struct MainNode *next;
} MainNode;

/**
 * Top-level inverted index state container.
 */
typedef struct InvertedIndex {
    MainNode *buckets[HASH_TABLE_SIZE];
    FileNode *indexed_files;
    int total_words;
    int is_created;
    int is_updated;
} InvertedIndex;

/*---------------------------------------------------------------------------
 * File Validation & File List API (src/file_list.c)
 *---------------------------------------------------------------------------*/
int has_txt_extension(const char *filename);
int file_list_contains(const FileNode *head, const char *filename);
int file_list_count(const FileNode *head);
Status file_list_append(FileNode **head, const char *filename);
Status validate_and_add_file(FileNode **head, const char *filename);
Status validate_cli_arguments(FileNode **head, int argc, char *argv[]);
void free_file_list(FileNode **head);

/*---------------------------------------------------------------------------
 * Hash Table & Database API (src/database.c)
 *---------------------------------------------------------------------------*/
void init_index(InvertedIndex *index);
void destroy_index(InvertedIndex *index);
int compute_hash_index(const char *word);
int compare_words_ci(const char *lhs, const char *rhs);
int compare_words_order(const char *lhs, const char *rhs);
Status insert_word_occurrence(InvertedIndex *index, const char *word,
                              const char *filename, int count);
Status index_single_file(InvertedIndex *index, const char *filename);
Status create_database(InvertedIndex *index, const FileNode *pending_files);
Status display_database(const InvertedIndex *index);

/*---------------------------------------------------------------------------
 * Search API (src/search.c)
 *---------------------------------------------------------------------------*/
Status search_database(const InvertedIndex *index, const char *query);

/*---------------------------------------------------------------------------
 * Persistence API (src/persistence.c)
 *---------------------------------------------------------------------------*/
Status save_database(const InvertedIndex *index, const char *backup_filename);
Status update_database(InvertedIndex *index, const char *backup_filename);

#endif /* INVERTED_SEARCH_H */
