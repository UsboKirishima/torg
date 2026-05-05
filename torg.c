#include "command.h"
#include "commands_generated.h"
#include "db.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    /* Initialize the database before processing any commands.
     * The database file will be created in the current directory. */
    if (dbInit(DB_DEFAULT_PATH) != SQLITE_OK) {
        fprintf(stderr, "Failed to initialize database. Exiting.\n");
        return EXIT_FAILURE;
    }

    /* Register all commands from the auto-generated table.
     * This replaces the old loadCommands() approach. */
    registerAllCommands();

    /* Parse and execute the command. */
    int result = cmdParse(argc, argv);

    /* If no command matched, show help */
    if (result == -1) {
        printf("Unknown command. Use 'torg help' for usage information.\n");
    }

    /* Cleanup: close database and release command table */
    dbClose();
    cmdReleaseAll();

    return result == -1 ? EXIT_FAILURE : result;
}
