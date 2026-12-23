/**
 * @file file_list.c
 * @author Antony
 * @date 2026-12-20
 * @brief Command-line file validation and singly linked list management.
 */

#include "inverted_search.h"

#include <stdlib.h>
#include <string.h>

int has_txt_extension(const char *filename)
{
    size_t len;

    if (filename == NULL) {
        return 0;
    }

    len = strlen(filename);
    if (len <= 4 || len >= MAX_FILENAME_LEN) {
        return 0;
    }

    return strcmp(filename + len - 4, ".txt") == 0;
}

int file_list_contains(const FileNode *head, const char *filename)
{
    const FileNode *curr = head;

    if (filename == NULL) {
        return 0;
    }

    while (curr != NULL) {
        if (strcmp(curr->filename, filename) == 0) {
            return 1;
        }
        curr = curr->next;
    }

    return 0;
}

int file_list_count(const FileNode *head)
{
    int count = 0;
    const FileNode *curr = head;

    while (curr != NULL) {
        count++;
        curr = curr->next;
    }

    return count;
}

Status file_list_append(FileNode **head, const char *filename)
{
    FileNode *node;
    FileNode *curr;

    if (head == NULL || filename == NULL || filename[0] == '\0') {
        return STATUS_FAILURE;
    }

    if (strlen(filename) >= MAX_FILENAME_LEN) {
        return STATUS_INVALID_FORMAT;
    }

    if (file_list_contains(*head, filename)) {
        return STATUS_DUPLICATE;
    }

    node = malloc(sizeof(FileNode));
    if (node == NULL) {
        return STATUS_FAILURE;
    }

    strncpy(node->filename, filename, MAX_FILENAME_LEN - 1);
    node->filename[MAX_FILENAME_LEN - 1] = '\0';
    node->next = NULL;

    if (*head == NULL) {
        *head = node;
        return STATUS_SUCCESS;
    }

    curr = *head;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = node;

    return STATUS_SUCCESS;
}

Status validate_and_add_file(FileNode **head, const char *filename)
{
    FILE *fp;
    long file_size;
    Status append_status;

    if (head == NULL || filename == NULL) {
        return STATUS_FAILURE;
    }

    if (!has_txt_extension(filename)) {
        printf("[ERROR] '%s' is not a valid .txt file. Skipping.\n", filename);
        return STATUS_INVALID_FORMAT;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("[ERROR] Unable to open '%s' (file not found or unreadable). Skipping.\n",
               filename);
        return STATUS_FAILURE;
    }

    if (fseek(fp, 0L, SEEK_END) != 0) {
        fclose(fp);
        printf("[ERROR] Unable to inspect file size for '%s'. Skipping.\n", filename);
        return STATUS_FAILURE;
    }

    file_size = ftell(fp);
    fclose(fp);

    if (file_size <= 0) {
        printf("[INFO]  File '%s' is empty. Skipping.\n", filename);
        return STATUS_EMPTY_FILE;
    }

    append_status = file_list_append(head, filename);
    if (append_status == STATUS_SUCCESS) {
        printf("[OK]    Added '%s' to the indexing queue.\n", filename);
    } else if (append_status == STATUS_DUPLICATE) {
        printf("[INFO]  Duplicate file '%s' ignored.\n", filename);
    } else {
        printf("[ERROR] Failed to queue '%s'.\n", filename);
    }

    return append_status;
}

Status validate_cli_arguments(FileNode **head, int argc, char *argv[])
{
    int valid_files = 0;

    if (head == NULL || argv == NULL || argc <= 1) {
        return STATUS_FAILURE;
    }

    for (int i = 1; i < argc; i++) {
        Status res = validate_and_add_file(head, argv[i]);
        if (res == STATUS_SUCCESS) {
            valid_files++;
        }
    }

    return valid_files > 0 ? STATUS_SUCCESS : STATUS_FAILURE;
}

void free_file_list(FileNode **head)
{
    FileNode *curr;

    if (head == NULL) {
        return;
    }

    curr = *head;
    while (curr != NULL) {
        FileNode *next = curr->next;
        free(curr);
        curr = next;
    }

    *head = NULL;
}
