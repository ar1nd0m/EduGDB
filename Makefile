CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g

SRCS    = emulator/cpu.c emulator/memory.c emulator/os.c emulator/main.c
TARGET  = edugdb

.PHONY: all clean run debug

all: $(TARGET)

$(TARGET): $(SRCS) emulator/cpu.h emulator/memory.h emulator/os.h
	$(CC) $(CFLAGS) -o $@ $(SRCS)

run: $(TARGET)
	./$(TARGET)

debug: $(TARGET)
	./$(TARGET) --debug

clean:
	rm -f $(TARGET)
