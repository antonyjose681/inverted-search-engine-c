/**
 * @file test_inverted_search.c
 * @author Antony
 * @date 2026-12-20
 * @brief Automated unit and integration test suite for the Inverted Search Engine.
 */

#include "inverted_search.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(cond, msg)                                                   \
    do {                                                                         \
        tests_run++;                                                             \
        if (!(cond)) {                                                           \
            fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, (msg));   \
            tests_failed++;                                                      \
        }                                                                        \
    } while (0)

#define ASSERT_INT_EQ(expected, actual, msg)                                     \
    do {                                                                         \
        int _e = (expected);                                                     \
        int _a = (actual);                                                       \
        tests_run++;                                                             \
        if (_e != _a) {                                                          \
            fprintf(stderr, "[FAIL] %s:%d: %s (expected %d, got %d)\n",          \
                    __FILE__, __LINE__, (msg), _e, _a);                          \
            tests_failed++;                                                      \
        }                                                                        \
    } while (0)

#define ASSERT_STR_EQ(expected, actual, msg)                                     \
    do {                                                                         \
        const char *_e = (expected);                                             \
        const char *_a = (actual);                                               \
        tests_run++;                                                             \
        if (_e == NULL || _a == NULL || strcmp(_e, _a) != 0) {                   \
            fprintf(stderr, "[FAIL] %s:%d: %s (expected \"%s\", got \"%s\")\n",  \
                    __FILE__, __LINE__, (msg), _e ? _e : "(null)",               \
                    _a ? _a : "(null)");                                         \
            tests_failed++;                                                      \
        }                                                                        \
    } while (0)

static const MainNode *find_exact_node(const InvertedIndex *index, const char *word)
{
    int bucket = compute_hash_index(word);
    const MainNode *curr = index->buckets[bucket];

    while (curr != NULL) {
        if (strcmp(curr->word, word) == 0) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

static int find_word_count_in_file(const MainNode *node, const char *filename)
{
    if (node == NULL) {
        return 0;
    }

    const SubNode *sub = node->sub_list;
    while (sub != NULL) {
        if (strcmp(sub->filename, filename) == 0) {
            return sub->word_count;
        }
        sub = sub->next;
    }
    return 0;
}

static void write_temp_file(const char *path, const char *content)
{
    FILE *fp = fopen(path, "w");
    ASSERT_TRUE(fp != NULL, "Should create temporary test file");
    if (fp != NULL) {
        fputs(content, fp);
        fclose(fp);
    }
}

static void test_extension_and_hashing(void)
{
    ASSERT_INT_EQ(1, has_txt_extension("notes.txt"), "Valid .txt filename");
    ASSERT_INT_EQ(1, has_txt_extension("sample_data/file1.txt"), "Path with .txt extension");
    ASSERT_INT_EQ(0, has_txt_extension(".txt"), "Bare .txt without name should be invalid");
    ASSERT_INT_EQ(0, has_txt_extension("txtfile.csv"), "Substring txt without .txt suffix rejected");
    ASSERT_INT_EQ(0, has_txt_extension("readme.md"), "Non-txt extension rejected");
    ASSERT_INT_EQ(0, has_txt_extension(NULL), "NULL filename rejected");

    ASSERT_INT_EQ(0, compute_hash_index("Antony"), "'Antony' hashes to bucket 0");
    ASSERT_INT_EQ(0, compute_hash_index("apple"), "'apple' hashes to bucket 0");
    ASSERT_INT_EQ(2, compute_hash_index("C11"), "'C11' hashes to bucket 2");
    ASSERT_INT_EQ(25, compute_hash_index("Zebra"), "'Zebra' hashes to bucket 25");
    ASSERT_INT_EQ(26, compute_hash_index("2026"), "Numeric token hashes to bucket 26");
    ASSERT_INT_EQ(26, compute_hash_index("_temp"), "Non-alphabetic token hashes to bucket 26");
}

static void test_cli_validation(void)
{
    const char *empty_path = "build/test_empty.txt";
    FileNode *queue = NULL;

    write_temp_file(empty_path, "");

    char *argv[] = {
        "inverted_search",
        "sample_data/file1.txt",
        "sample_data/file1.txt",   /* duplicate */
        "sample_data/missing.txt", /* nonexistent */
        "README.md",               /* wrong extension */
        "build/test_empty.txt",    /* empty file */
        "sample_data/file2.txt"
    };

    Status res = validate_cli_arguments(&queue, 7, argv);
    ASSERT_INT_EQ(STATUS_SUCCESS, res, "CLI validation succeeds with valid files present");
    ASSERT_INT_EQ(2, file_list_count(queue), "Exactly 2 unique non-empty .txt files queued");
    ASSERT_INT_EQ(1, file_list_contains(queue, "sample_data/file1.txt"), "file1.txt queued");
    ASSERT_INT_EQ(1, file_list_contains(queue, "sample_data/file2.txt"), "file2.txt queued");

    free_file_list(&queue);
    remove(empty_path);
}

static void test_create_sorted_and_search(void)
{
    InvertedIndex index;
    FileNode *queue = NULL;

    init_index(&index);

    ASSERT_INT_EQ(STATUS_SUCCESS, validate_and_add_file(&queue, "sample_data/file1.txt"),
                  "Queue sample file1");
    ASSERT_INT_EQ(STATUS_SUCCESS, validate_and_add_file(&queue, "sample_data/file2.txt"),
                  "Queue sample file2");
    ASSERT_INT_EQ(STATUS_SUCCESS, create_database(&index, queue),
                  "Create database from sample files");

    /* Re-running create_database on the same queue must not duplicate counts */
    ASSERT_INT_EQ(STATUS_DUPLICATE, create_database(&index, queue),
                  "Re-running create_database skips already indexed files");

    const MainNode *antony = find_exact_node(&index, "Antony");
    ASSERT_TRUE(antony != NULL, "'Antony' should be present in database");
    if (antony != NULL) {
        ASSERT_INT_EQ(2, antony->file_count, "'Antony' appears in 2 files");
        ASSERT_INT_EQ(1, find_word_count_in_file(antony, "sample_data/file1.txt"),
                      "'Antony' count in file1.txt");
        ASSERT_INT_EQ(1, find_word_count_in_file(antony, "sample_data/file2.txt"),
                      "'Antony' count in file2.txt");
    }

    const MainNode *year = find_exact_node(&index, "2026");
    ASSERT_TRUE(year != NULL, "Numeric token '2026' should be stored in bucket 26");

    /* Verify every hash bucket is strictly sorted */
    for (int b = 0; b < HASH_TABLE_SIZE; b++) {
        const MainNode *curr = index.buckets[b];
        while (curr != NULL && curr->next != NULL) {
            ASSERT_TRUE(compare_words_order(curr->word, curr->next->word) < 0,
                        "Bucket words must remain strictly sorted");
            curr = curr->next;
        }
    }

    /* Search tests: exact, case-insensitive, bucket 26, and missing word */
    ASSERT_INT_EQ(STATUS_SUCCESS, search_database(&index, "Antony"),
                  "Exact case search succeeds");
    ASSERT_INT_EQ(STATUS_SUCCESS, search_database(&index, "antony"),
                  "Case-insensitive search succeeds");
    ASSERT_INT_EQ(STATUS_SUCCESS, search_database(&index, "2026"),
                  "Search in bucket 26 succeeds safely");
    ASSERT_INT_EQ(STATUS_NOT_FOUND, search_database(&index, "nonexistentword"),
                  "Missing word returns STATUS_NOT_FOUND");
    ASSERT_INT_EQ(STATUS_SUCCESS, display_database(&index),
                  "Display database succeeds on populated index");

    free_file_list(&queue);
    destroy_index(&index);
}

static void test_save_restore_and_incremental_update(void)
{
    const char *backup_path = "build/test_backup.txt";
    const char *corrupt_path = "build/test_corrupt.txt";

    InvertedIndex original;
    InvertedIndex restored;
    FileNode *initial_files = NULL;
    FileNode *all_files = NULL;

    init_index(&original);
    init_index(&restored);

    /* Reject saving an empty database */
    ASSERT_INT_EQ(STATUS_EMPTY_FILE, save_database(&original, backup_path),
                  "Cannot save empty database");

    validate_and_add_file(&initial_files, "sample_data/file1.txt");
    validate_and_add_file(&initial_files, "sample_data/file2.txt");
    ASSERT_INT_EQ(STATUS_SUCCESS, create_database(&original, initial_files),
                  "Build initial database");

    /* Reject invalid backup extension without creating file */
    ASSERT_INT_EQ(STATUS_INVALID_FORMAT, save_database(&original, "build/invalid.csv"),
                  "Reject non-.txt backup filename");

    /* Save valid backup */
    ASSERT_INT_EQ(STATUS_SUCCESS, save_database(&original, backup_path),
                  "Save database to valid .txt backup");

    /* Reject corrupt backup without mutating index */
    write_temp_file(corrupt_path, "#99;broken;1;file1.txt;1;#\n");
    ASSERT_INT_EQ(STATUS_INVALID_FORMAT, update_database(&restored, corrupt_path),
                  "Corrupt backup must be rejected");
    ASSERT_INT_EQ(0, restored.total_words, "Index must stay clean after failed restore");

    /* Restore valid backup */
    ASSERT_INT_EQ(STATUS_SUCCESS, update_database(&restored, backup_path),
                  "Restore database from backup");
    ASSERT_INT_EQ(original.total_words, restored.total_words,
                  "Restored word count must match original");

    /* Calling update_database again on populated index must fail */
    ASSERT_INT_EQ(STATUS_FAILURE, update_database(&restored, backup_path),
                  "Cannot restore over an already populated database");

    /* Now queue file1, file2 (already in backup) AND file3 (new) */
    validate_and_add_file(&all_files, "sample_data/file1.txt");
    validate_and_add_file(&all_files, "sample_data/file2.txt");
    validate_and_add_file(&all_files, "sample_data/file3.txt");

    ASSERT_INT_EQ(STATUS_SUCCESS, create_database(&restored, all_files),
                  "Incremental create_database indexes only new file3.txt");

    const MainNode *antony = find_exact_node(&restored, "Antony");
    ASSERT_TRUE(antony != NULL, "'Antony' present after restore + incremental create");
    if (antony != NULL) {
        ASSERT_INT_EQ(3, antony->file_count, "'Antony' appears across all 3 sample files");
        ASSERT_INT_EQ(1, find_word_count_in_file(antony, "sample_data/file1.txt"),
                      "file1.txt was NOT double-counted");
        ASSERT_INT_EQ(1, find_word_count_in_file(antony, "sample_data/file2.txt"),
                      "file2.txt was NOT double-counted");
        ASSERT_INT_EQ(1, find_word_count_in_file(antony, "sample_data/file3.txt"),
                      "file3.txt was indexed cleanly");
    }

    const MainNode *backup_word = find_exact_node(&restored, "Backup");
    ASSERT_TRUE(backup_word != NULL, "Word 'Backup' from file3.txt must now exist");
    if (backup_word != NULL) {
        ASSERT_STR_EQ("sample_data/file3.txt", backup_word->sub_list->filename,
                      "'Backup' belongs to sample_data/file3.txt");
    }

    free_file_list(&initial_files);
    free_file_list(&all_files);
    destroy_index(&original);
    destroy_index(&restored);

    remove(backup_path);
    remove(corrupt_path);
}

int main(void)
{
    printf("Running Inverted Search automated test suite...\n");

    test_extension_and_hashing();
    test_cli_validation();
    test_create_sorted_and_search();
    test_save_restore_and_incremental_update();

    printf("\n============================================================\n");
    printf("Test Results: %d assertions run, %d failed.\n", tests_run, tests_failed);
    printf("============================================================\n");

    return tests_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
