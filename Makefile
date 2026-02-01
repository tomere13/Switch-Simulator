# Compiler and Base Flags
CC = gcc
# -MMD -MP: Auto-generate dependency files (.d) to track header changes
CFLAGS = -Wall -Wextra -std=c99 -pedantic -MMD -MP

# Default Mode: Debug
# To run in release mode: make MODE=release
MODE ?= debug

# Output Binary Name
TARGET = switch_simulator

# Source and Object Files
SOURCES = switch.c main.c pcap_loader.c
OBJECTS = $(SOURCES:.c=.o)
DEPS = $(SOURCES:.c=.d)

# Configuration based on MODE
ifeq ($(MODE), release)
    # Release: Max optimization, strip debug symbols, disable assertions
    CFLAGS += -O3 -march=native -DNDEBUG
else
    # Debug: No optimization, debug symbols, AddressSanitizer enabled
    # -fsanitize=address helps catch buffer overflows and memory leaks!
    CFLAGS += -O0 -g -fsanitize=address
endif

# Main Target
all: $(TARGET)
	@echo "Build complete in $(MODE) mode!"

# Link Step
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)

# Compile Step
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Include dependency files (so changing .h files triggers recompile)
-include $(DEPS)

# Clean Build Artifacts
clean:
	rm -f $(OBJECTS) $(TARGET) $(DEPS)
	@echo "Cleaned up."

.PHONY: all clean