CC      = gcc
CFLAGS  = -Wall -Wextra -pedantic -std=c99
LDFLAGS =
SRC     = bank.c
TARGET  = bank

# Default target
all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe

rebuild: clean all

.PHONY: all run clean rebuild
