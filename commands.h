#ifndef __COMMANDS_H
#define __COMMANDS_H

/* This file is where all the function builders for each command are
 * defined. Be sure to include this file in all the command files.
 *
 * loadCommands() is declared here and defined in commands.c.
 * Each command is responsible for building its own torgCommand struct
 * and registering it with cmdNew(). */

struct torgCommand versionCommand(void);
struct torgCommand addCommand(void);
struct torgCommand listCommand(void);
struct torgCommand doneCommand(void);
struct torgCommand deleteCommand(void);
struct torgCommand helpCommand(void);

/* Loads all available commands into the command table.
 * This function should be called once at program startup. */
void loadCommands(void);

#endif /* __COMMANDS_H */
