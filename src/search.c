/**
 * @file search.c
 * @author Antony
 * @date 2026-12-20
 * @brief Word lookup implementation over the sorted hash table buckets.
 */

#include "inverted_search.h"

#include <ctype.h>
#include <string.h>

Status search_database(const InvertedIndex *index, const char *query)
{
    int bucket;
    const MainNode *curr;
    int matches = 0;

    if (index == NULL || query == NULL || query[0] == '\0') {
        return STATUS_INVALID_FORMAT;
    }

    if (index->total_words == 0) {
        printf("[INFO]  Database is empty. Create or update the database before searching.\n");
        return STATUS_NOT_FOUND;
    }

    bucket = compute_hash_index(query);
    curr = index->buckets[bucket];

    /* Bucket is sorted case-insensitively, enabling early exit */
    while (curr != NULL) {
        int cmp = compare_words_ci(curr->word, query);
        if (cmp == 0) {
            const SubNode *sub = curr->sub_list;

            printf("\nMatch found: \"%s\" (Bucket [%02d], appears in %d file(s))\n",
                   curr->word, bucket, curr->file_count);
            while (sub != NULL) {
                printf("  -> %-30s : %d time(s)\n", sub->filename, sub->word_count);
                sub = sub->next;
            }
            matches++;
        } else if (cmp > 0) {
            break;
        }

        curr = curr->next;
    }

    if (matches == 0) {
        printf("\n[INFO]  Word \"%s\" was not found in the database.\n", query);
        return STATUS_NOT_FOUND;
    }

    return STATUS_SUCCESS;
}
