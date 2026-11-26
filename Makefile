# Compiler and flags
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -Imodel -Iview -Icontroller
LDLIBS  = -lncurses

# All source files of the application
SRC = main.c $(wildcard model/*.c) $(wildcard view/*.c) $(wildcard controller/*.c)
OBJ = $(SRC:.c=.o)

TARGET = planner

# Default target: build the program
all: $(TARGET)

# Link object files into the final program
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Compile each .c file into a .o file
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Build and run the program
run: $(TARGET)
	./$(TARGET)

# Build and run model tests (no ncurses needed)
test: tests/test_model.c $(wildcard model/*.c)
	$(CC) $(CFLAGS) -o test_model $^
	./test_model

# Remove compiled files
clean:
	rm -f $(OBJ) $(TARGET) test_model

.PHONY: all run clean test