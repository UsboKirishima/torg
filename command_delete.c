/* command_delete.c - Delete task command for tORG
 *
 * This command permanently removes a task from the database by its ID.
 * Similar to Redis's DEL command, this operation is irreversible.
 *
 * Usage: torg delete <id>
 *
 * Examples:
 *   torg delete 1
 *   torg delete 5 */

#include "command.h"
#include "commands_generated.h"
#include "db.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

int deleteCommandCallback(int argc, char **argv) {
    /* Find the task ID (first non-flag argument after the command) */
    const char *id_str = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "delete") == 0 || strcmp(argv[i], "D") == 0) {
            continue;
        }
        if (argv[i][0] != '-') {
            id_str = argv[i];
            break;
        }
    }

    if (!id_str) {
        fprintf(stderr, "Error: Task ID is required\n");
        fprintf(stderr, "Usage: torg delete <id>\n");
        return EXIT_FAILURE;
    }

    int is_all = strcmp(id_str, "all") == 0;

    /* Parse the ID as an integer */
    char *endptr;
    long task_id = strtol(id_str, &endptr, 10);
    if ((*endptr != '\0' || task_id <= 0) && !is_all) {
        fprintf(stderr, "Error: Invalid task ID: %s\n", id_str);
        return EXIT_FAILURE;
    }

    sqlite3 *db = dbGetConnection();
    if (!db) {
        fprintf(stderr, "Error: Database not initialized\n");
        return EXIT_FAILURE;
    }

    if (is_all) {
        const char *delete_all_sql = "DELETE FROM tasks";
        sqlite3_stmt *delete_all_stmt = NULL;

        if (sqlite3_prepare_v2(db, delete_all_sql, -1, &delete_all_stmt, NULL) != SQLITE_OK) {
            fprintf(stderr, "Failed to prepare delete statement: %s\n", sqlite3_errmsg(db));
            return EXIT_FAILURE;
        }

        int rc = sqlite3_step(delete_all_stmt);
        
        if (rc != SQLITE_DONE) {
            fprintf(stderr, "Failed to execute delete: %s\n", sqlite3_errmsg(db));
            sqlite3_finalize(delete_all_stmt);
            return EXIT_FAILURE;
        }

        sqlite3_finalize(delete_all_stmt);
        printf("Successfully deleted all the tasks.\n");
        return EXIT_SUCCESS;
    }

    /* First, check if the task exists and get its title for confirmation */
    const char *check_sql = "SELECT title FROM tasks WHERE id = ?;";
    sqlite3_stmt *check_stmt = NULL;

    int rc = sqlite3_prepare_v2(db, check_sql, -1, &check_stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return EXIT_FAILURE;
    }

    sqlite3_bind_int(check_stmt, 1, (int)task_id);

    rc = sqlite3_step(check_stmt);
    if (rc != SQLITE_ROW) {
        fprintf(stderr, "Error: Task with ID %ld not found\n", task_id);
        sqlite3_finalize(check_stmt);
        return EXIT_FAILURE;
    }

    const char *title = (const char *)sqlite3_column_text(check_stmt, 0);
    printf("Deleting task %ld: %s\n", task_id, title ? title : "(no title)");

    sqlite3_finalize(check_stmt);

    /* Perform the deletion */
    const char *delete_sql = "DELETE FROM tasks WHERE id = ?;";
    sqlite3_stmt *delete_stmt = NULL;

    rc = sqlite3_prepare_v2(db, delete_sql, -1, &delete_stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return EXIT_FAILURE;
    }

    sqlite3_bind_int(delete_stmt, 1, (int)task_id);

    rc = sqlite3_step(delete_stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Failed to delete task: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(delete_stmt);
        return EXIT_FAILURE;
    }

    printf("Task %ld deleted successfully.\n", task_id);

    sqlite3_finalize(delete_stmt);
    return EXIT_SUCCESS;
}
