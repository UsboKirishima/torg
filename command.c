#include "command.h"
#include "xmalloc.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Static command table with fixed capacity (Redis-like).
 * Using static allocation avoids heap fragmentation and is cache-friendly.
 * Commands are registered at startup and never removed until shutdown. */
#define COMMAND_TABLE_MAX 32

static struct torgCommand commandTable[COMMAND_TABLE_MAX];
static size_t commandCount = 0;

/* Register a command into the global command table.
 *
 * This function performs validation and copies the command struct into
 * the static table. Commands should be registered once at startup.
 *
 * Returns: 0 on success, -1 on failure (table full or invalid args).
 * Security: Validates all pointer arguments are non-NULL. */
int cmdRegister(const char *name, const char *lkey, const char *skey,
                const char *usage, const char *desc,
                int min_argc, int max_argc,
                int (*fn)(int argc, char **argv)) {
    /* Validate inputs to prevent NULL dereferences */
    if (!name || !lkey || !skey || !fn) {
        return -1;
    }

    /* Check if table is full */
    if (commandCount >= COMMAND_TABLE_MAX) {
        return -1;
    }

    /* Check for duplicate long key to prevent ambiguous commands */
    for (size_t i = 0; i < commandCount; i++) {
        if (strcmp(commandTable[i].lkey, lkey) == 0) {
            return -1;  /* Duplicate command */
        }
    }

    /* Populate the command entry in the static table */
    struct torgCommand *cmd = &commandTable[commandCount];
    cmd->name    = name;
    cmd->lkey    = lkey;
    cmd->skey    = skey;
    cmd->usage   = usage  ? usage  : "";
    cmd->desc    = desc   ? desc   : "";
    cmd->min_argc = min_argc;
    cmd->max_argc = max_argc;
    cmd->flags   = CMD_FLAG_NONE;
    cmd->fn      = fn;

    commandCount++;
    return 0;
}

/* Parse argv and execute the matching command.
 *
 * Iterates through the command table to find a match by comparing
 * each argv element against both long and short keys.
 *
 * Security measures:
 *   - Validates argc > 1 (need at least a command name)
 *   - Checks argc against min/max before invoking callback
 *   - Uses strcmp for safe string comparison (no pointer comparison)
 *
 * Returns: command return code on success, -1 if no command matched
 *          or argument validation failed. */
int cmdParse(int argc, char **argv) {
    /* Need at least: program_name + command_name */
    if (argc < 2 || !argv) {
        return -1;
    }

    /* Search for matching command by key */
    for (size_t i = 0; i < commandCount; i++) {
        struct torgCommand *cmd = &commandTable[i];

        /* Check all argv elements starting from index 1 (skip program name) */
        for (int j = 1; j < argc; j++) {
            if (!argv[j]) continue;

            /* Match against both long and short keys */
            if (strcmp(argv[j], cmd->lkey) == 0 ||
                strcmp(argv[j], cmd->skey) == 0) {

                /* Validate argument count before calling callback.
                 * This prevents buffer overflows in callbacks that
                 * assume valid argc. */
                int args_after_cmd = argc - j - 1;
                if (args_after_cmd < cmd->min_argc) {
                    fprintf(stderr, "Error: '%s' requires at least %d argument(s)\n",
                            cmd->name, cmd->min_argc);
                    fprintf(stderr, "Usage: torg %s\n", cmd->usage);
                    return EXIT_FAILURE;
                }
                if (cmd->max_argc > 0 && args_after_cmd > cmd->max_argc) {
                    fprintf(stderr, "Error: '%s' accepts at most %d argument(s)\n",
                            cmd->name, cmd->max_argc);
                    fprintf(stderr, "Usage: torg %s\n", cmd->usage);
                    return EXIT_FAILURE;
                }

                /* Invoke the command callback */
                return cmd->fn(argc, argv);
            }
        }
    }

    return -1;  /* No matching command found */
}

/* Release all resources held by the command table.
 *
 * Since we use static allocation, this just resets the count.
 * Safe to call multiple times (idempotent). */
void cmdReleaseAll(void) {
    commandCount = 0;
    /* No heap memory to free since we use static allocation */
}

/* Get command by index for introspection/help display.
 *
 * Returns: pointer to command struct, or NULL if index out of bounds.
 * The returned pointer is valid until cmdReleaseAll() is called. */
const struct torgCommand *cmdGetByIndex(size_t index) {
    if (index >= commandCount) {
        return NULL;
    }
    return &commandTable[index];
}

/* Get the number of registered commands. */
size_t cmdCount(void) {
    return commandCount;
}
