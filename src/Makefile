CC = gcc
CFLAGS = -std=gnu23 -Wall -Wextra -g -fsanitize=address,undefined

TARGET = main
SOURCES = main.c chunk.c memory.c debug.c value.c vm.c compiler.c scanner.c onheap.c table.c native.c

all : $(TARGET)

$(TARGET) : $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) -lm

clean:
	rm -rf $(TARGET)