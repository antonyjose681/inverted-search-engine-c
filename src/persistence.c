/**
 * @file persistence.c
 * @author Antony
 * @date 2026-12-20
 * @brief Backup serialization (save) and deserialization (update/restore)
 *        for the Inverted Search database.
 *
 * Backup record format (one word per line):
 *   #<bucket_index>;<word>;<file_count>;<file1>;<count1>;<file2>;<count2>;#
 */

#include "inverted_search.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int parse_non_negative_int(const char *str, int *out_value)
{
    char *endptr = NULL;
    long val;

    if (str == NULL || str[0] == '\0' || out_value == NULL) {
        return 0;
    }

    errno = 0;
    val = strtol(str, &endptr, 10);
    if (errno != 0 || endptr == str || *endptr != '\0' || val < 0 || val > INT_MAX) {
        return 0;
    }

    *out_value = (int)val;
    return 1;
}

static void trim_trailing_newline(char *line)
{
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

Status save_database(const InvertedIndex *index, const char *backup_filename)
{
    FILE *fp;

    if (index == NULL || backup_filename == NULL) {
        return STATUS_FAILURE;
    }

    if (index->total_words == 0) {
        printf("[ERROR] Cannot save an empty database.\n");
        return STATUS_EMPTY_FILE;
    }

    if (!has_txt_extension(backup_filename)) {
        printf("[ERROR] Backup filename '%s' must end with '.txt'.\n", backup_filename);
        return STATUS_INVALID_FORMAT;
    }

    fp = fopen(backup_filename, "w");
    if (fp == NULL) {
        printf("[ERROR] Unable to open '%s' for writing.\n", backup_filename);
        return STATUS_FAILURE;
    }

    for (int bucket = 0; bucket < HASH_TABLE_SIZE; bucket++) {
        const MainNode *main_curr = index->buckets[bucket];

        while (main_curr != NULL) {
            const SubNode *sub_curr = main_curr->sub_list;

            fprintf(fp, "#%d;%s;%d;", bucket, main_curr->word, main_curr->file_count);

            while (sub_curr != NULL) {
                fprintf(fp, "%s;%d;", sub_curr->filename, sub_curr->word_count);
                sub_curr = sub_curr->next;
            }

            fputs("#\n", fp);
            main_curr = main_curr->next;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        printf("[ERROR] I/O failure occurred while writing '%s'.\n", backup_filename);
        return STATUS_FAILURE;
    }

    fclose(fp);
    printf("[OK]    Database saved successfully to '%s'.\n", backup_filename);
    return STATUS_SUCCESS;
}

static Status parse_backup_line(InvertedIndex *target, char *line)
{
    size_t len;
    char *tok;
    int bucket_index = 0;
    int file_count = 0;
    char word[MAX_WORD_LEN];

    trim_trailing_newline(line);
    len = strlen(line);

    /* Skip completely blank lines */
    if (len == 0) {
        return STATUS_SUCCESS;
    }

    /* Validate framing markers '#' ... '#' */
    if (len < 6 || line[0] != '#' || line[len - 1] != '#') {
        return STATUS_INVALID_FORMAT;
    }

    /* Strip trailing '#' before tokenizing */
    line[len - 1] = '\0';

    /* Token 1: bucket index */
    tok = strtok(line + 1, ";");
    if (!parse_non_negative_int(tok, &bucket_index) || bucket_index >= HASH_TABLE_SIZE) {
        return STATUS_INVALID_FORMAT;
    }

    /* Token 2: word */
    tok = strtok(NULL, ";");
    if (tok == NULL || tok[0] == '\0' || strlen(tok) >= MAX_WORD_LEN) {
        return STATUS_INVALID_FORMAT;
    }
    if (compute_hash_index(tok) != bucket_index) {
        return STATUS_INVALID_FORMAT;
    }
    strncpy(word, tok, MAX_WORD_LEN - 1);
    word[MAX_WORD_LEN - 1] = '\0';

    /* Token 3: file_count */
    tok = strtok(NULL, ";");
    if (!parse_non_negative_int(tok, &file_count) || file_count <= 0) {
        return STATUS_INVALID_FORMAT;
    }

    /* Remaining tokens: file_count pairs of (filename, word_count) */
    for (int i = 0; i < file_count; i++) {
        char *fname_tok = strtok(NULL, ";");
        char *count_tok = strtok(NULL, ";");
        int word_count = 0;

        if (fname_tok == NULL || fname_tok[0] == '\0' ||
            strlen(fname_tok) >= MAX_FILENAME_LEN ||
            !parse_non_negative_int(count_tok, &word_count) || word_count <= 0) {
            return STATUS_INVALID_FORMAT;
        }

        if (insert_word_occurrence(target, word, fname_tok, word_count) != STATUS_SUCCESS) {
            return STATUS_FAILURE;
        }

        if (file_list_append(&target->indexed_files, fname_tok) == STATUS_FAILURE) {
            return STATUS_FAILURE;
        }
    }

    /* Ensure no unexpected extra tokens remain */
    if (strtok(NULL, ";") != NULL) {
        return STATUS_INVALID_FORMAT;
    }

    return STATUS_SUCCESS;
}

Status update_database(InvertedIndex *index, const char *backup_filename)
{
    FILE *fp;
    char line[MAX_LINE_LEN];
    InvertedIndex staged;
    int line_number = 0;

    if (index == NULL || backup_filename == NULL) {
        return STATUS_FAILURE;
    }

    if (index->is_created || index->total_words > 0) {
        printf("[ERROR] Cannot restore from backup after a database has already been populated.\n");
        return STATUS_FAILURE;
    }

    if (!has_txt_extension(backup_filename)) {
        printf("[ERROR] Backup filename '%s' must end with '.txt'.\n", backup_filename);
        return STATUS_INVALID_FORMAT;
    }

    fp = fopen(backup_filename, "r");
    if (fp == NULL) {
        printf("[ERROR] Unable to open backup file '%s'.\n", backup_filename);
        return STATUS_FAILURE;
    }

    /* Stage load in a temporary index so corrupt backups never leave partial state */
    init_index(&staged);

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_number++;

        /* Reject truncated lines that exceeded MAX_LINE_LEN */
        if (strchr(line, '\n') == NULL && !feof(fp)) {
            fclose(fp);
            destroy_index(&staged);
            printf("[ERROR] Backup line %d exceeds maximum supported length.\n", line_number);
            return STATUS_INVALID_FORMAT;
        }

        Status res = parse_backup_line(&staged, line);
        if (res != STATUS_SUCCESS) {
            fclose(fp);
            destroy_index(&staged);
            printf("[ERROR] Invalid backup format in '%s' at line %d.\n",
                   backup_filename, line_number);
            return res;
        }
    }

    fclose(fp);

    if (staged.total_words == 0) {
        destroy_index(&staged);
        printf("[ERROR] Backup file '%s' contains no valid records.\n", backup_filename);
        return STATUS_EMPTY_FILE;
    }

    staged.is_updated = 1;
    *index = staged;

    printf("[OK]    Database restored from '%s' (%d unique word(s), %d file(s)).\n",
           backup_filename, index->total_words, file_list_count(index->indexed_files));
    return STATUS_SUCCESS;
}
