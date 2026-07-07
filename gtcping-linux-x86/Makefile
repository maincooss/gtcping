# Linux x86_64 构建配置
CC := gcc
CFLAGS := -Wall -Wextra -O2 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_LINUX
LDFLAGS := -lm -lpthread

SRCS := $(wildcard ../src/**/*.c) $(wildcard ../src/*.c)
OBJS := $(patsubst ../%.c,%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := gtcping-linux-x86

.PHONY: all clean debug

all: $(TARGET)

debug: CFLAGS := -Wall -Wextra -g -O0 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_LINUX -DDEBUG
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
