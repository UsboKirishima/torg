#include "command.h"
#include "commands_generated.h"

#include <stdio.h>
#include <stdlib.h>

int versionCommandCallback(int argc, char **argv) {
    (void) argc; (void) argv;
    printf("0.0.0\n");
    return EXIT_SUCCESS;
}
