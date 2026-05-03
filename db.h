#ifndef DB_H
#define DB_H

#include <sqlite3.h>

/* Database configuration */
#define DB_DEFAULT_PATH "torg.db"

/* ======================= Database API ========================= */

/* Initializes the SQLite database and creates the task table if it 
 * doesn't exist. Returns SQLITE_OK on success. */
int dbInit(const char *db_path);

/* Closes the database connection and releases associated resources. */
void dbClose(void);

/* Returns the current database connection handle. 
 * Useful for direct SQLite operations when needed. */
sqlite3 *dbGetConnection(void);

/* ======================= Task Schema ========================= */
/* 
 * Tasks table schema:
 *   id          - INTEGER PRIMARY KEY AUTOINCREMENT
 *   title       - TEXT NOT NULL (task description)
 *   date        - TEXT (YYYY-MM-DD format, NULL for no date)
 *   time        - TEXT (HH:MM format, NULL for no specific time)
 *   expiring    - TEXT (ISO 8601 datetime, NULL for no expiration)
 *   status      - TEXT DEFAULT 'pending' ('pending', 'completed', 'expired')
 *   created_at  - TEXT DEFAULT CURRENT_TIMESTAMP
 */

#endif /* DB_H */
