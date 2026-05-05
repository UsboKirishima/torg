#ifndef _COMMAND_H
#define _COMMAND_H

#include <stddef.h>

/* Command flags (Redis-like) for capability introspection and security */
typedef enum {
    CMD_FLAG_NONE      = 0,
    CMD_FLAG_READONLY  = 1 << 0,  /* Command does not modify state */
    CMD_FLAG_WRITE     = 1 << 1,  /* Command modifies state (needs write perms) */
    CMD_FLAG_NO_DB     = 1 << 2,  /* Command works without database */
    CMD_FLAG_NEEDS_DB  = 1 << 3,  /* Command requires database connection */
    CMD_FLAG_ADMIN     = 1 << 4,  /* Administrative command (future use) */
    CMD_FLAG_STABLE    = 1 << 5,  /* Stable API (not experimental) */
} cmd_flags_t;

/* Main command representation for torg (Redis-like command table entry).
 *
 * Each command is registered once at startup and stored in a static table.
 * The callback receives argc/argv directly from the command line parser.
 *
 * Returns: 0 on SUCCESS, non-zero on FAILURE (matching EXIT_SUCCESS/FAILURE) */
struct torgCommand {
    const char *name;     /* Canonical command name (e.g., "add") */
    const char *lkey;     /* Long key for matching (e.g., "add") */
    const char *skey;     /* Short key for matching (e.g., "a") */
    const char *usage;    /* Usage string for help output */
    const char *desc;     /* Short description for help/introspection */
    int min_argc;         /* Minimum arguments required (excluding command name) */
    int max_argc;         /* Maximum arguments allowed (0 = unlimited) */
    cmd_flags_t flags;    /* Command flags (bitfield for capabilities) */
    int (*fn)(int argc, char **argv);  /* Callback function pointer */
};

/* Command table API */

/* Register a command into the global command table.
 * Returns: 0 on success, -1 if table is full or invalid args.
 * Thread safety: NOT thread-safe. Call only during init before forking. */
int cmdRegister(const char *name, const char *lkey, const char *skey,
                const char *usage, const char *desc,
                int min_argc, int max_argc,
                int (*fn)(int argc, char **argv));

/* Parse argv and execute the matching command.
 * Returns: command return code, or -1 if no command matched.
 * Security: Validates argc against min/max before calling callback. */
int cmdParse(int argc, char **argv);

/* Release all resources held by the command table.
 * Safe to call multiple times. */
void cmdReleaseAll(void);

/* Get command by index (for introspection/help).
 * Returns NULL if index is out of bounds. */
const struct torgCommand *cmdGetByIndex(size_t index);

/* Get the number of registered commands. */
size_t cmdCount(void);

#endif /* _COMMAND_H */
