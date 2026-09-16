TARGET  = my_shell
CC      = gcc
CFLAGS  = -Wall -g
# -g adds debugging information, helpful for gdb
# -Wall enables all common warnings

OBJ     = builtin.o command.o shell.o
INCLUDE = ./include/
SRC     = ./src/

# Default target
all: $(TARGET)

# Link the executable
$(TARGET): my_shell.c $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) my_shell.c $(OBJ)

# Compile object files
# Note: This rule says "look for .c in src/ and .h in include/"
%.o: $(SRC)%.c $(INCLUDE)%.h
	$(CC) $(CFLAGS) -c $<

.PHONY: clean

# Clean up build artifacts
clean:
	rm -f $(TARGET) *.o