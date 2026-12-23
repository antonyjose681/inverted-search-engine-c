/**
 * @file main.c
 * @author Antony
 * @date 2026-12-20
 * @brief Command-line interface and interactive menu for the Inverted Search Engine.
 *
 * Usage:
 *   ./inverted_search <file1.txt> [file2.txt ...]
 *   ./inverted_search               (starts in restore/interactive mode)
 */

#include "inverted_search.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static int read_line_trimmed(char *buffer, size_t size)
{
    size_t len;
    char *start;

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    /* Flush excess characters if input exceeded buffer size */
    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard */
        }
    }

    len = strlen(buffer);
    while (len > 0 && isspace((unsigned char)buffer[len - 1])) {
        buffer[--len] = '\0';
    }

    start = buffer;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    if (start != buffer) {
        memmove(buffer, start, strlen(start) + 1);
    }

    return 1;
}

static int read_menu_choice(int *choice)
{
    char line[64];
    char *endptr = NULL;
    long val;

    if (!read_line_trimmed(line, sizeof(line))) {
        return 0; /* EOF */
    }

    if (line[0] == '\0') {
        *choice = -1;
        return 1;
    }

    errno = 0;
    val = strtol(line, &endptr, 10);
    if (errno != 0 || endptr == line || *endptr != '\0') {
        *choice = -1;
        return 1;
    }

    *choice = (int)val;
    return 1;
}

static void print_banner(void)
{
    printf("============================================================\n");
    printf("                 INVERTED SEARCH ENGINE                     \n");
    printf("                    Author: Antony                          \n");
    printf("============================================================\n");
}

static void print_menu(void)
{
    printf("\n---------------------- MAIN MENU ---------------------------\n");
    printf("  1. Create Database\n");
    printf("  2. Display Database\n");
    printf("  3. Search Database\n");
    printf("  4. Update Database (Restore from Backup)\n");
    printf("  5. Save Database   (Export to Backup)\n");
    printf("  6. Exit\n");
    printf("------------------------------------------------------------\n");
    printf("Enter your choice (1-6): ");
}

int main(int argc, char *argv[])
{
    InvertedIndex index;
    FileNode *pending_files = NULL;
    int running = 1;

    init_index(&index);
    print_banner();

    if (argc > 1) {
        printf("\nValidating command-line input files...\n");
        if (validate_cli_arguments(&pending_files, argc, argv) == STATUS_SUCCESS) {
            printf("[OK]    %d valid file(s) ready for indexing.\n",
                   file_list_count(pending_files));
        } else {
            printf("[WARN]  No valid input files found in command-line arguments.\n");
            printf("        You can still restore from a backup file or add files via option 1.\n");
        }
    } else {
        printf("\n[INFO]  No input files provided on the command line.\n");
        printf("        Tip: Run '%s <file1.txt> <file2.txt> ...' to queue files directly,\n",
               argv[0]);
        printf("        or use Option 1 / Option 4 below to index or restore a backup.\n");
    }

    while (running) {
        int choice = -1;

        print_menu();
        if (!read_menu_choice(&choice)) {
            printf("\n[INFO]  End of input detected. Exiting.\n");
            break;
        }

        switch (choice) {
            case 1:
                if (pending_files == NULL) {
                    char filename[MAX_FILENAME_LEN];
                    printf("Enter a .txt filename to index: ");
                    if (!read_line_trimmed(filename, sizeof(filename)) || filename[0] == '\0') {
                        printf("[ERROR] No filename entered.\n");
                        break;
                    }
                    if (validate_and_add_file(&pending_files, filename) != STATUS_SUCCESS) {
                        break;
                    }
                    if (create_database(&index, pending_files) == STATUS_SUCCESS) {
                        printf("[OK]    Database creation completed.\n");
                    }
                    /* Clear one-off interactive queue so user can add more files later */
                    free_file_list(&pending_files);
                } else {
                    Status res = create_database(&index, pending_files);
                    if (res == STATUS_SUCCESS) {
                        printf("[OK]    Database creation completed.\n");
                    } else if (res != STATUS_DUPLICATE) {
                        printf("[ERROR] Database creation failed.\n");
                    }
                }
                break;

            case 2:
                display_database(&index);
                break;

            case 3: {
                char query[MAX_WORD_LEN];
                printf("Enter the word to search: ");
                if (!read_line_trimmed(query, sizeof(query)) || query[0] == '\0') {
                    printf("[ERROR] Search query cannot be empty.\n");
                    break;
                }
                search_database(&index, query);
                break;
            }

            case 4: {
                char backup_file[MAX_FILENAME_LEN];
                printf("Enter the backup filename (.txt) to restore: ");
                if (!read_line_trimmed(backup_file, sizeof(backup_file)) ||
                    backup_file[0] == '\0') {
                    printf("[ERROR] Backup filename cannot be empty.\n");
                    break;
                }
                update_database(&index, backup_file);
                break;
            }

            case 5: {
                char save_file[MAX_FILENAME_LEN];
                printf("Enter the filename (.txt) to save database: ");
                if (!read_line_trimmed(save_file, sizeof(save_file)) || save_file[0] == '\0') {
                    printf("[ERROR] Filename cannot be empty.\n");
                    break;
                }
                save_database(&index, save_file);
                break;
            }

            case 6:
                printf("\nExiting Inverted Search Engine. Goodbye!\n");
                running = 0;
                break;

            default:
                printf("[ERROR] Invalid choice. Please enter a number between 1 and 6.\n");
                break;
        }
    }

    free_file_list(&pending_files);
    destroy_index(&index);

    return EXIT_SUCCESS;
}
