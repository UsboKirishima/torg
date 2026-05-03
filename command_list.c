/* command_list.c - List tasks command for tORG
 *
 * This command displays all tasks in the database, with optional
 * filtering by status or date. The output is formatted for easy
 * reading in a terminal, similar to how Redis displays keys.
 *
 * Usage: torg list [--status pending|completed|expired] [--date YYYY-MM-DD]
 *
 * Examples:
 *   torg list
 *   torg list --status pending
 *   torg list --date 2026-05-10 */

#include "command.h"
#include "commands.h"
#include "db.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

/* Command definition */
#define LIST_CMD_USAGE "list [--status <status>] [--date YYYY-MM-DD]"
#define LIST_CMD_DESC  "List tasks with optional filters"
#define LIST_CMD_LKEY  "list"
#define LIST_CMD_SKEY  "l"

/* prototypes */
int listCommandCallback(int argc, char **argv);

/* Helper: Check if argument is a flag (starts with --) */
static int is_flag(const char *arg) {
    return arg && strlen(arg) >= 2 && arg[0] == '-' && arg[1] == '-';
}

/* Helper: Get value for a flag */
static const char *get_flag_value(int argc, char **argv, int start_idx, const char *flag) {
    for (int i = start_idx; i < argc - 1; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return argv[i + 1];
        }
    }
    return NULL;
}

struct torgCommand listCommand(void) {
    return (struct torgCommand) {
        LIST_CMD_USAGE,
        LIST_CMD_DESC,
        LIST_CMD_LKEY,
        LIST_CMD_SKEY,
        0,  /* min: no required args */
        6,  /* max: command + flags with values */
        listCommandCallback
    };
}

int listCommandCallback(int argc, char **argv) {
    sqlite3 *db = dbGetConnection();
    if (!db) {
        fprintf(stderr, "Error: Database not initialized\n");
        return EXIT_FAILURE;
    }

    /* Parse filters */
    const char *status_filter = get_flag_value(argc, argv, 1, "--status");
    const char *date_filter = get_flag_value(argc, argv, 1, "--date");

    /* Build dynamic SQL query based on filters.
     * We use a simple approach: always include WHERE but conditionally add clauses. */
    char sql[512];
    strcpy(sql, "SELECT id, title, date, time, expiring, status, created_at FROM tasks");

    int has_where = 0;
    if (status_filter || date_filter) {
        strcat(sql, " WHERE");
        has_where = 1;
    }

    if (status_filter) {
        strcat(sql, " status = ?");
        if (date_filter) strcat(sql, " AND");
    }

    if (date_filter) {
        strcat(sql, " date = ?");
    }

    strcat(sql, " ORDER BY date ASC, time ASC;");

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return EXIT_FAILURE;
    }

    /* Bind filter parameters */
    int param_idx = 1;
    if (status_filter) {
        sqlite3_bind_text(stmt, param_idx++, status_filter, -1, SQLITE_TRANSIENT);
    }
    if (date_filter) {
        sqlite3_bind_text(stmt, param_idx++, date_filter, -1, SQLITE_TRANSIENT);
    }

    /* Execute and display results */
    int count = 0;
    printf("Tasks:\n");
    printf("------\n");

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        count++;

        int id = sqlite3_column_int(stmt, 0);
        const char *title = (const char *)sqlite3_column_text(stmt, 1);
        const char *date = (const char *)sqlite3_column_text(stmt, 2);
        const char *time = (const char *)sqlite3_column_text(stmt, 3);
        const char *expiring = (const char *)sqlite3_column_text(stmt, 4);
        const char *status = (const char *)sqlite3_column_text(stmt, 5);

        /* Display task with formatting similar to Redis's output style */
        printf("[%d] ", id);

        /* Status indicator */
        if (strcmp(status, "completed") == 0) {
            printf("[✓] ");
        } else if (strcmp(status, "expired") == 0) {
            printf("[!] ");
        } else {
            printf("[ ] ");
        }

        printf("%s", title ? title : "(no title)");

        /* Show scheduling info if present */
        if (date || time) {
            printf(" (");
            if (date) printf("%s", date);
            if (date && time) printf(" ");
            if (time) printf("%s", time);
            printf(")");
        }

        if (expiring) {
            printf(" [expires: %s]", expiring);
        }

        printf(" [%s]\n", status);
    }

    if (count == 0) {
        printf("No tasks found.\n");
    } else {
        printf("------\n");
        printf("Total: %d task(s)\n", count);
    }

    sqlite3_finalize(stmt);
    return EXIT_SUCCESS;
}
