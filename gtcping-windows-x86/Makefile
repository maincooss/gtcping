# Windows x86_64 GCC 构建配置
CC := gcc
CFLAGS := -Wall -Wextra -O2 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_WINDOWS -DWIN32_LEAN_AND_MEAN
LDFLAGS := -lws2_32 -lkernel32 -luser32

SRCS := $(wildcard ../src/**/*.c) $(wildcard ../src/*.c)
OBJS := $(patsubst ../%.c,%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := gtcping-windows-x86.exe

.PHONY: all clean debug

all: $(TARGET)

debug: CFLAGS := -Wall -Wextra -g -O0 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_WINDOWS -DDEBUG
debug: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking $@..."
	@$(CC) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"

%.o: ../%.c
	@mkdir -p $$(dirname $@)
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	@echo "Cleaning up..."
	@rm -rf *.o *.d $(TARGET)
	@echo "Clean complete"
