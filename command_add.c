/* command_add.c - Add task command for tORG
 *
 * This command allows users to add new tasks with optional date, time,
 * and expiration. It follows the Google Calendar model where tasks can
 * be scheduled for specific dates/times and can have expiration.
 *
 * Usage: torg add "Task title" [--date YYYY-MM-DD] [--time HH:MM] [--expiring YYYY-MM-DDTHH:MM]
 *
 * Examples:
 *   torg add "Meeting with team"
 *   torg add "Submit report" --date 2026-05-10
 *   torg add "Call client" --date 2026-05-10 --time 14:30
 *   torg add "Urgent task" --expiring 2026-05-10T18:00 */

#include "command.h"
#include "commands.h"
#include "db.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

/* Command definition */
#define ADD_CMD_USAGE "add <title> [--date YYYY-MM-DD] [--time HH:MM] [--expiring ISO8601]"
#define ADD_CMD_DESC  "Add a new task with optional scheduling"
#define ADD_CMD_LKEY  "add"
#define ADD_CMD_SKEY  "a"

/* prototypes */
int addCommandCallback(int argc, char **argv);

/* Helper: Check if argument is a flag (starts with --) */
static int is_flag(const char *arg) {
    return arg && strlen(arg) >= 2 && arg[0] == '-' && arg[1] == '-';
}

/* Helper: Get value for a flag, returns NULL if not found */
static const char *get_flag_value(int argc, char **argv, int start_idx, const char *flag) {
    for (int i = start_idx; i < argc - 1; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return argv[i + 1];
        }
    }
    return NULL;
}

/* Helper: Check if flag exists (boolean flag) */
static int has_flag(int argc, char **argv, int start_idx, const char *flag) {
    for (int i = start_idx; i < argc; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return 1;
        }
    }
    return 0;
}

struct torgCommand addCommand(void) {
    return (struct torgCommand) {
        ADD_CMD_USAGE,
        ADD_CMD_DESC,
        ADD_CMD_LKEY,
        ADD_CMD_SKEY,
        1,  /* min: title is required */
        10, /* max: title + several flags with values */
        addCommandCallback
    };
}

int addCommandCallback(int argc, char **argv) {
    /* Find the title (first non-flag argument after the command) */
    const char *title = NULL;
    int title_idx = -1;

    for (int i = 1; i < argc; i++) {
        if (!is_flag(argv[i])) {
            /* Skip the command key itself */
            if (strcmp(argv[i], ADD_CMD_LKEY) == 0 || strcmp(argv[i], ADD_CMD_SKEY) == 0) {
                continue;
            }
            title = argv[i];
            title_idx = i;
            break;
        }
    }

    if (!title) {
        fprintf(stderr, "Error: Task title is required\n");
        fprintf(stderr, "Usage: torg %s\n", ADD_CMD_USAGE);
        return EXIT_FAILURE;
    }

    /* Parse optional flags */
    const char *date = get_flag_value(argc, argv, 1, "--date");
    const char *time = get_flag_value(argc, argv, 1, "--time");
    const char *expiring = get_flag_value(argc, argv, 1, "--expiring");

    /* Prepare the INSERT statement.
     * We use parameter binding to prevent SQL injection. */
    sqlite3 *db = dbGetConnection();
    if (!db) {
        fprintf(stderr, "Error: Database not initialized\n");
        return EXIT_FAILURE;
    }

    const char *sql = "INSERT INTO tasks (title, date, time, expiring) VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return EXIT_FAILURE;
    }

    /* Bind parameters. sqlite3_bind_* uses 1-based indexing. */
    sqlite3_bind_text(stmt, 1, title, -1, SQLITE_TRANSIENT);

    if (date) {
        sqlite3_bind_text(stmt, 2, date, -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 2);
    }

    if (time) {
        sqlite3_bind_text(stmt, 3, time, -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 3);
    }

    if (expiring) {
        sqlite3_bind_text(stmt, 4, expiring, -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 4);
    }

    /* Execute the statement */
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Failed to insert task: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return EXIT_FAILURE;
    }

    /* Get the generated task ID for confirmation */
    int task_id = (int)sqlite3_last_insert_rowid(db);

    printf("Task added successfully (ID: %d)\n", task_id);
    if (date) printf("  Date: %s\n", date);
    if (time) printf("  Time: %s\n", time);
    if (expiring) printf("  Expires: %s\n", expiring);

    sqlite3_finalize(stmt);
    return EXIT_SUCCESS;
}
