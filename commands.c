/* commands.c - Command table initialization
 *
 * This file is responsible for loading all available commands into the
 * command table at startup. Each command is defined in its own file
 * and registered here via the cmdNew() API.
 *
 * The loadCommands() function should be called once at the beginning
 * of main() to populate the global command table. */

#include "command.h"
#include "commands.h"

/* Loads all available commands into the command table.
 * Each command builder function creates a stack-allocated torgCommand
 * struct, which is then copied to the heap by cmdNew(). */
void loadCommands(void) {
    /* Register the help command.
     * This command displays usage information for all commands. */
    cmdNew(helpCommand());

    /* Register the add command.
     * This command adds a new task with optional date, time, and expiration. */
    cmdNew(addCommand());

    /* Register the list command.
     * This command lists tasks with optional filtering. */
    cmdNew(listCommand());

    /* Register the done command.
     * This command marks a task as completed. */
    cmdNew(doneCommand());

    /* Register the delete command.
     * This command permanently removes a task from the database. */
    cmdNew(deleteCommand());

    /* Register the version command.
     * This command displays the current torg version. */
    cmdNew(versionCommand());
}
