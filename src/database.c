/**
 * @file database.c
 * @author Antony
 * @date 2026-12-20
 * @brief Core inverted index hash table implementation, word parsing,
 *        sorted insertion, database creation, and formatted display.
 */

#include "inverted_search.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

void init_index(InvertedIndex *index)
{
    if (index == NULL) {
        return;
    }

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        index->buckets[i] = NULL;
    }

    index->indexed_files = NULL;
    index->total_words = 0;
    index->is_created = 0;
    index->is_updated = 0;
}

void destroy_index(InvertedIndex *index)
{
    if (index == NULL) {
        return;
    }

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        MainNode *main_curr = index->buckets[i];
        while (main_curr != NULL) {
            MainNode *main_next = main_curr->next;
            SubNode *sub_curr = main_curr->sub_list;

            while (sub_curr != NULL) {
                SubNode *sub_next = sub_curr->next;
                free(sub_curr);
                sub_curr = sub_next;
            }

            free(main_curr);
            main_curr = main_next;
        }
        index->buckets[i] = NULL;
    }

    free_file_list(&index->indexed_files);
    index->total_words = 0;
    index->is_created = 0;
    index->is_updated = 0;
}

int compute_hash_index(const char *word)
{
    unsigned char first;

    if (word == NULL || word[0] == '\0') {
        return HASH_TABLE_SIZE - 1;
    }

    first = (unsigned char)word[0];
    if (isalpha(first)) {
        return tolower(first) - 'a';
    }

    return HASH_TABLE_SIZE - 1;
}

int compare_words_ci(const char *lhs, const char *rhs)
{
    while (*lhs != '\0' && *rhs != '\0') {
        int c1 = tolower((unsigned char)*lhs);
        int c2 = tolower((unsigned char)*rhs);
        if (c1 != c2) {
            return c1 - c2;
        }
        lhs++;
        rhs++;
    }

    return tolower((unsigned char)*lhs) - tolower((unsigned char)*rhs);
}

int compare_words_order(const char *lhs, const char *rhs)
{
    int ci_cmp = compare_words_ci(lhs, rhs);
    if (ci_cmp != 0) {
        return ci_cmp;
    }
    return strcmp(lhs, rhs);
}

static SubNode *create_sub_node(const char *filename, int count)
{
    SubNode *node = malloc(sizeof(SubNode));
    if (node == NULL) {
        return NULL;
    }

    strncpy(node->filename, filename, MAX_FILENAME_LEN - 1);
    node->filename[MAX_FILENAME_LEN - 1] = '\0';
    node->word_count = count;
    node->next = NULL;

    return node;
}

static MainNode *create_main_node(const char *word, const char *filename, int count)
{
    MainNode *main_node = malloc(sizeof(MainNode));
    if (main_node == NULL) {
        return NULL;
    }

    SubNode *sub_node = create_sub_node(filename, count);
    if (sub_node == NULL) {
        free(main_node);
        return NULL;
    }

    strncpy(main_node->word, word, MAX_WORD_LEN - 1);
    main_node->word[MAX_WORD_LEN - 1] = '\0';
    main_node->file_count = 1;
    main_node->sub_list = sub_node;
    main_node->next = NULL;

    return main_node;
}

static Status upsert_sub_node(MainNode *main_node, const char *filename, int count)
{
    SubNode *prev = NULL;
    SubNode *curr = main_node->sub_list;

    while (curr != NULL) {
        int cmp = strcmp(curr->filename, filename);
        if (cmp == 0) {
            curr->word_count += count;
            return STATUS_SUCCESS;
        }
        if (cmp > 0) {
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    SubNode *new_sub = create_sub_node(filename, count);
    if (new_sub == NULL) {
        return STATUS_FAILURE;
    }

    new_sub->next = curr;
    if (prev == NULL) {
        main_node->sub_list = new_sub;
    } else {
        prev->next = new_sub;
    }

    main_node->file_count++;
    return STATUS_SUCCESS;
}

Status insert_word_occurrence(InvertedIndex *index, const char *word,
                              const char *filename, int count)
{
    int bucket;
    MainNode *prev = NULL;
    MainNode *curr;

    if (index == NULL || word == NULL || word[0] == '\0' ||
        filename == NULL || filename[0] == '\0' || count <= 0) {
        return STATUS_FAILURE;
    }

    bucket = compute_hash_index(word);
    curr = index->buckets[bucket];

    /* Walk the bucket in sorted order */
    while (curr != NULL) {
        int cmp = compare_words_order(curr->word, word);
        if (cmp == 0) {
            return upsert_sub_node(curr, filename, count);
        }
        if (cmp > 0) {
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    MainNode *new_main = create_main_node(word, filename, count);
    if (new_main == NULL) {
        return STATUS_FAILURE;
    }

    new_main->next = curr;
    if (prev == NULL) {
        index->buckets[bucket] = new_main;
    } else {
        prev->next = new_main;
    }

    index->total_words++;
    return STATUS_SUCCESS;
}

/**
 * Extracts the next word token from a stream, ignoring punctuation delimiters
 * while preserving alphanumeric characters and internal apostrophes/underscores.
 */
static int read_next_word(FILE *fp, char *buffer, size_t max_len)
{
    int ch;
    size_t len = 0;

    if (fp == NULL || buffer == NULL || max_len < 2) {
        return 0;
    }

    while ((ch = fgetc(fp)) != EOF) {
        if (isalnum((unsigned char)ch)) {
            break;
        }
    }

    if (ch == EOF) {
        return 0;
    }

    while (ch != EOF && (isalnum((unsigned char)ch) || ch == '\'' || ch == '_')) {
        if (len < max_len - 1) {
            buffer[len++] = (char)ch;
        }
        ch = fgetc(fp);
    }

    while (len > 0 && (buffer[len - 1] == '\'' || buffer[len - 1] == '_')) {
        len--;
    }

    buffer[len] = '\0';
    return len > 0 ? 1 : 0;
}

Status index_single_file(InvertedIndex *index, const char *filename)
{
    FILE *fp;
    char word[MAX_WORD_LEN];

    if (index == NULL || filename == NULL) {
        return STATUS_FAILURE;
    }

    if (file_list_contains(index->indexed_files, filename)) {
        printf("[INFO]  Skipping '%s' (already indexed in database).\n", filename);
        return STATUS_DUPLICATE;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("[ERROR] Unable to open '%s' for indexing.\n", filename);
        return STATUS_FAILURE;
    }

    while (read_next_word(fp, word, sizeof(word))) {
        if (insert_word_occurrence(index, word, filename, 1) != STATUS_SUCCESS) {
            fclose(fp);
            printf("[ERROR] Memory allocation failed while indexing '%s'.\n", filename);
            return STATUS_FAILURE;
        }
    }

    fclose(fp);

    if (file_list_append(&index->indexed_files, filename) == STATUS_FAILURE) {
        return STATUS_FAILURE;
    }

    return STATUS_SUCCESS;
}

Status create_database(InvertedIndex *index, const FileNode *pending_files)
{
    const FileNode *curr;
    int newly_indexed = 0;

    if (index == NULL) {
        return STATUS_FAILURE;
    }

    if (pending_files == NULL) {
        printf("[ERROR] No input files queued for indexing.\n");
        return STATUS_FAILURE;
    }

    curr = pending_files;
    while (curr != NULL) {
        Status res = index_single_file(index, curr->filename);
        if (res == STATUS_SUCCESS) {
            printf("[OK]    Indexed '%s'.\n", curr->filename);
            newly_indexed++;
        } else if (res == STATUS_FAILURE) {
            return STATUS_FAILURE;
        }
        curr = curr->next;
    }

    if (newly_indexed == 0) {
        printf("[INFO]  All queued files are already present in the database.\n");
        return STATUS_DUPLICATE;
    }

    index->is_created = 1;
    return STATUS_SUCCESS;
}

Status display_database(const InvertedIndex *index)
{
    if (index == NULL) {
        return STATUS_FAILURE;
    }

    if (index->total_words == 0) {
        printf("\n[INFO]  Database is currently empty. Create or update the database first.\n");
        return STATUS_EMPTY_FILE;
    }

    printf("\n================================================================================\n");
    printf("%-8s %-22s %-11s %s\n", "Bucket", "Word", "File Count", "Occurrences (File : Count)");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        const MainNode *main_curr = index->buckets[i];

        while (main_curr != NULL) {
            const SubNode *sub_curr = main_curr->sub_list;

            printf("[%02d]     %-22s %-11d ", i, main_curr->word, main_curr->file_count);

            while (sub_curr != NULL) {
                printf("%s (%d)", sub_curr->filename, sub_curr->word_count);
                if (sub_curr->next != NULL) {
                    printf(", ");
                }
                sub_curr = sub_curr->next;
            }
            printf("\n");

            main_curr = main_curr->next;
        }
    }

    printf("================================================================================\n");
    printf("Summary: %d unique word(s) indexed across %d file(s).\n",
           index->total_words, file_list_count(index->indexed_files));

    return STATUS_SUCCESS;
}
