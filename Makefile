CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = torg
SRC     = $(wildcard *.c)
OBJ     = $(SRC:.c=.o)
LIBS    = -lsqlite3

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) torg.db

.PHONY: clean
