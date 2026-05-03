#ifndef _COMMAND_H
#define _COMMAND_H

/* Main command rapresentation for torg */
struct torgCommand {
    /* Command documenation */
    const char *usage; /* The command usage for help command */
    const char *desc; /* Short description for help command */
    /* Command indentifiers */
    const char *lkey; /* Long key ineditifier i.e. `--version` */
    const char *skey; /* Short key inditifier i.e. `-v` */
    /* Command arguments */
    const int min_argc; /* The minimium arguments count */
    const int max_argc; /* The maximium arguments count */
    /* Command callback */
    int (*fn)(int argc, char **argv); /* The callback function returns
                                         0 for SUCCESS or 1 for FAILURE */
};

int cmdNew(struct torgCommand cmd);
void cmdReleaseAll();
int cmdParse(int argc, char **argv);
 
#endif /* _COMMAND_H */
