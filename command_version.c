#include "command.h"
#include "commands.h"

#include <stdio.h>
#include <stdlib.h>

/* Command definition */
#define VERSION_CMD_USAGE "--version"
#define VERSION_CMD_DESC  "Show the current tORG version"
#define VERSION_CMD_LKEY  "--version"
#define VERSION_CMD_SKEY  "-v"

/* prototypes */
int versionCommandCallback(int argc, char **argv);

struct torgCommand versionCommand(void) {
    return (struct torgCommand) {
        VERSION_CMD_USAGE,
        VERSION_CMD_DESC,
        VERSION_CMD_LKEY,
        VERSION_CMD_SKEY,
        0,
        0,
        versionCommandCallback
    };
}

int versionCommandCallback(int argc, char **argv) {
    (void) argc; (void) argv;
    printf("0.0.0\n");
    return EXIT_SUCCESS;
}
