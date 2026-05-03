#include "xmalloc.h"
#include "command.h"

#include <string.h>

#define COMMAND_TABLE_MAX_COMMAND_NUMBER 16

/* Each command is saved into a global table by the 
 * `cmdNew(...)` function. */
static struct torgCommand *commandsTable[COMMAND_TABLE_MAX_COMMAND_NUMBER];

/* Adds heap-allocated command to the table. 
 * Returns the index where the command was inserted, or -1 if table is full. */
int cmdAppendCommand(struct torgCommand *cmd) {
    for (int i = 0; i < COMMAND_TABLE_MAX_COMMAND_NUMBER; i++) {
        if (commandsTable[i] == NULL) {
            commandsTable[i] = cmd;
            return i;
        }
    }
    return -1;
}

/* Function to create a new command and insert it to the 
 * commands table. The command struct is copied to the heap. */
int cmdNew(struct torgCommand cmd) {
    /* Allocates the command to the heap and adds it to the
     * commands table. */
    struct torgCommand *acmd = xmalloc(sizeof(struct torgCommand));
    memcpy(acmd, &cmd, sizeof(cmd));
    return cmdAppendCommand(acmd);
}

/* This function gets the argv and parse it running the
 * specific commands or returns -1 for errors.
 * This function also logs if there are errors such as invalid
 * arguments or commands. */
int cmdParse(int argc, char **argv) {
    for (int i = 0; i < COMMAND_TABLE_MAX_COMMAND_NUMBER; i++) {
        /* Skip empty slots in the command table */
        if (commandsTable[i] == NULL) continue;
        
        for (int j = 1; j < argc; j++) {
            /* Compare against both long and short keys using strcmp.
             * Using == would compare pointers, not string content. */
            if (strcmp(argv[j], commandsTable[i]->lkey) == 0 ||
                strcmp(argv[j], commandsTable[i]->skey) == 0) {
                return commandsTable[i]->fn(argc, argv);
            }
        }
    }
    return -1;
}

void cmdReleaseAll() {
    for (int i = 0; i < COMMAND_TABLE_MAX_COMMAND_NUMBER; i++) {
        xfree(commandsTable[i]);
    }
    memset(commandsTable, 0, sizeof(commandsTable));
}
