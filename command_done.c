/* command_done.c - Mark task as done command for tORG
 *
 * This command marks a task as completed by its ID. It's similar to
 * checking off an item in a todo list. The task status is updated
 * in the database.
 *
 * Usage: torg done <id>
 *
 * Examples:
 *   torg done 1
 *   torg done 5 */

#include "command.h"
#include "commands.h"
#include "db.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

/* Command definition */
#define DONE_CMD_USAGE "done <id>"
#define DONE_CMD_DESC  "Mark a task as completed"
#define DONE_CMD_LKEY  "done"
#define DONE_CMD_SKEY  "d"

/* prototypes */
int doneCommandCallback(int argc, char **argv);

struct torgCommand doneCommand(void) {
    return (struct torgCommand) {
        DONE_CMD_USAGE,
        DONE_CMD_DESC,
        DONE_CMD_LKEY,
        DONE_CMD_SKEY,
        1,  /* min: id is required */
        1,  /* max: just the id */
        doneCommandCallback
    };
}

int doneCommandCallback(int argc, char **argv) {
    /* Find the task ID (first non-flag argument after the command) */
    const char *id_str = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], DONE_CMD_LKEY) == 0 || strcmp(argv[i], DONE_CMD_SKEY) == 0) {
            continue;
        }
        if (argv[i][0] != '-') {
            id_str = argv[i];
            break;
        }
    }

    if (!id_str) {
        fprintf(stderr, "Error: Task ID is required\n");
        fprintf(stderr, "Usage: torg %s\n", DONE_CMD_USAGE);
        return EXIT_FAILURE;
    }

    /* Parse the ID as an integer */
    char *endptr;
    long task_id = strtol(id_str, &endptr, 10);
    if (*endptr != '\0' || task_id <= 0) {
        fprintf(stderr, "Error: Invalid task ID: %s\n", id_str);
        return EXIT_FAILURE;
    }

    sqlite3 *db = dbGetConnection();
    if (!db) {
        fprintf(stderr, "Error: Database not initialized\n");
        return EXIT_FAILURE;
    }

    /* Update the task status to 'completed'.
     * We first check if the task exists and isn't already completed. */
    const char *check_sql = "SELECT status FROM tasks WHERE id = ?;";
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

    const char *current_status = (const char *)sqlite3_column_text(check_stmt, 0);
    if (strcmp(current_status, "completed") == 0) {
        printf("Task %ld is already marked as completed.\n", task_id);
        sqlite3_finalize(check_stmt);
        return EXIT_SUCCESS;
    }

    sqlite3_finalize(check_stmt);

    /* Perform the update */
    const char *update_sql = "UPDATE tasks SET status = 'completed' WHERE id = ?;";
    sqlite3_stmt *update_stmt = NULL;

    rc = sqlite3_prepare_v2(db, update_sql, -1, &update_stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return EXIT_FAILURE;
    }

    sqlite3_bind_int(update_stmt, 1, (int)task_id);

    rc = sqlite3_step(update_stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Failed to update task: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(update_stmt);
        return EXIT_FAILURE;
    }

    printf("Task %ld marked as completed.\n", task_id);

    sqlite3_finalize(update_stmt);
    return EXIT_SUCCESS;
}
