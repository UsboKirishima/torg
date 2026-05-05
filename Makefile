CC       = gcc
CFLAGS   = -Wall -Wextra -O2 -std=c99
TARGET   = torg
PYTHON   = python3

# Auto-generated sources (do not edit manually)
GEN_SRC  = commands_generated.c
GEN_HDR  = commands_generated.h command_metadata.h

# All sources including generated ones (use simple assignment to avoid wildcard issues)
SRCS     = command.c command_add.c command_delete.c command_done.c command_help.c \
           command_list.c command_version.c commands_generated.c db.c torg.c xmalloc.c
OBJS     = $(SRCS:.c=.o)
LIBS     = -lsqlite3

# Default target: build the executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Ensure generated files exist before compiling
$(GEN_SRC) $(GEN_HDR): cmd_defs/*.json gen_commands.py
	$(PYTHON) gen_commands.py --input-dir cmd_defs --output-dir .

# Object file compilation (depends on generated headers)
$(OBJS): $(GEN_HDR)

# Pattern rule for object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean all build artifacts including generated files
clean:
	rm -f $(OBJS) $(TARGET) torg.db $(GEN_SRC) $(GEN_HDR)

# Regenerate command files from JSON definitions
gen:
	$(PYTHON) gen_commands.py --input-dir cmd_defs --output-dir .

.PHONY: clean gen
