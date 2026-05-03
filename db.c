/* db.c - SQLite database layer for tORG task management
 *
 * This module provides a thin abstraction over SQLite3 for persisting
 * tasks. It follows a similar pattern to Redis's disk store, but
 * simplified for a single-table use case.
 *
 * Key design decisions:
 * 1. All database operations are synchronous (no async for simplicity).
 * 2. The schema uses TEXT for dates/times for portability.
 * 3. A single global connection is maintained (sufficient for CLI). */

#include "db.h"
#include "xmalloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Global database connection handle.
 * We keep this static to enforce single-connection semantics. */
static sqlite3 *db = NULL;

/* SQL statement to create the tasks table.
 * This is idempotent due to the IF NOT EXISTS clause. */
static const char *create_table_sql =
    "CREATE TABLE IF NOT EXISTS tasks ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  title TEXT NOT NULL,"
    "  date TEXT,"
    "  time TEXT,"
    "  expiring TEXT,"
    "  status TEXT DEFAULT 'pending',"
    "  created_at TEXT DEFAULT CURRENT_TIMESTAMP"
    ");";

/* ===================== Initialization ===================== */

int dbInit(const char *db_path) {
    int rc;

    /* Open or create the database file.
     * SQLITE_OPEN_CREATE ensures the file is created if it doesn't exist. */
    rc = sqlite3_open_v2(db_path, &db,
                         SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(db));
        return rc;
    }

    /* Execute the table creation statement.
     * sqlite3_exec is sufficient for DDL that doesn't return rows. */
    char *err_msg = NULL;
    rc = sqlite3_exec(db, create_table_sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        sqlite3_close(db);
        db = NULL;
        return rc;
    }

    return SQLITE_OK;
}

/* ===================== Cleanup ===================== */

void dbClose(void) {
    if (db) {
        sqlite3_close(db);
        db = NULL;
    }
}

/* ===================== Accessor ===================== */

sqlite3 *dbGetConnection(void) {
    return db;
}
