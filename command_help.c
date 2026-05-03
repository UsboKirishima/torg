/* command_help.c - Help command for tORG
 *
 * This command displays all available commands with their usage and
 * descriptions. It's similar to Redis's HELP command, providing
 * a quick reference for users.
 *
 * Usage: torg help
 *
 * Examples:
 *   torg help
 *   torg --help */

#include "command.h"
#include "commands.h"

#include <stdio.h>
#include <stdlib.h>

/* Command definition */
#define HELP_CMD_USAGE "help"
#define HELP_CMD_DESC  "Show this help message"
#define HELP_CMD_LKEY  "help"
#define HELP_CMD_SKEY  "h"

/* prototypes */
int helpCommandCallback(int argc, char **argv);

struct torgCommand helpCommand(void) {
    return (struct torgCommand) {
        HELP_CMD_USAGE,
        HELP_CMD_DESC,
        HELP_CMD_LKEY,
        HELP_CMD_SKEY,
        0,  /* min: no args required */
        0,  /* max: no args */
        helpCommandCallback
    };
}

int helpCommandCallback(int argc, char **argv) {
    (void)argc; (void)argv;

    printf("tORG - Task Organizer (v0.0.0)\n");
    printf("================================\n\n");
    printf("Usage: torg <command> [options]\n\n");
    printf("Available commands:\n");
    printf("  %-20s %s\n", "help, h", "Show this help message");
    printf("  %-20s %s\n", "add, a", "Add a new task");
    printf("  %-20s %s\n", "list, l", "List all tasks");
    printf("  %-20s %s\n", "done, d", "Mark a task as completed");
    printf("  %-20s %s\n", "delete, D", "Delete a task permanently");
    printf("  %-20s %s\n", "version, -v", "Show version information");
    printf("\n");
    printf("Add command options:\n");
    printf("  %-20s %s\n", "--date YYYY-MM-DD", "Set task date");
    printf("  %-20s %s\n", "--time HH:MM", "Set task time");
    printf("  %-20s %s\n", "--expiring ISO8601", "Set expiration datetime");
    printf("\n");
    printf("List command options:\n");
    printf("  %-20s %s\n", "--status <status>", "Filter by status (pending/completed/expired)");
    printf("  %-20s %s\n", "--date YYYY-MM-DD", "Filter by date");
    printf("\n");
    printf("Examples:\n");
    printf("  torg add \"Meeting with team\" --date 2026-05-10 --time 14:30\n");
    printf("  torg list --status pending\n");
    printf("  torg done 1\n");
    printf("  torg delete 2\n");

    return EXIT_SUCCESS;
}
