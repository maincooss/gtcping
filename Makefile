CC := gcc
CFLAGS := -Wall -Wextra -O2 -std=c11 -D_DEFAULT_SOURCE
LDFLAGS := -lm

# Platform detection
ifeq ($(OS),Windows_NT)
    PLATFORM := windows
    LDFLAGS += -lws2_32 -lkernel32
    EXE := gtcping.exe
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Linux)
        PLATFORM := linux
        LDFLAGS += -lm
        EXE := gtcping
    endif
    ifeq ($(UNAME_S),Darwin)
        PLATFORM := macos
        LDFLAGS += -lm
        EXE := gtcping
    endif
endif

SRCS := src/main.c \
        src/args.c \
        src/app.c \
        src/util/time.c \
        src/util/string.c \
        src/util/memory.c \
        src/network/network.c \
        src/network/dns.c \
        src/network/socket_pool.c \
        src/data/ringbuffer.c \
        src/data/stats.c \
        src/event/event.c \
        src/ui/terminal.c \
        src/ui/colors.c \
        src/ui/braille.c \
        src/ui/render.c

OBJS := $(SRCS:.c=.o)
DEPS := $(SRCS:.c=.d)

TARGET := $(EXE)

.PHONY: all clean debug release help

all: $(TARGET)

release: CFLAGS := -Wall -Wextra -O3 -std=c11 -D_DEFAULT_SOURCE -DNDEBUG
release: $(TARGET)

debug: CFLAGS := -Wall -Wextra -g -O0 -std=c11 -D_DEFAULT_SOURCE -DDEBUG
debug: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking $@..."
	@$(CC) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"

%.o: %.c
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	@echo "Cleaning up..."
	@rm -f $(OBJS) $(DEPS) $(TARGET)
	@echo "Clean complete"

help:
	@echo "Available targets:"
	@echo "  all       - Build release version (default)"
	@echo "  debug     - Build debug version with symbols"
	@echo "  release   - Build optimized release version"
	@echo "  clean     - Remove build artifacts"
	@echo "  help      - Show this message"

.SILENT: help
