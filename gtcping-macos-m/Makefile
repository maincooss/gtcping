# macOS ARM64 构建配置
CC := clang
CFLAGS := -Wall -Wextra -O2 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_MACOS -arch arm64
LDFLAGS := -lm -lpthread -arch arm64

SRCS := $(wildcard ../src/**/*.c) $(wildcard ../src/*.c)
OBJS := $(patsubst ../%.c,%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := gtcping-macos-m

.PHONY: all clean debug universal

all: $(TARGET)

debug: CFLAGS := -Wall -Wextra -g -O0 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_MACOS -arch arm64 -DDEBUG
debug: $(TARGET)

# 编译通用二进制（x86_64 + arm64）
universal:
	@echo "Building universal binary..."
	@$(MAKE) clean
	@CFLAGS="-Wall -Wextra -O2 -std=c11 -D_DEFAULT_SOURCE -DPLATFORM_MACOS -arch arm64 -arch x86_64" \
	LDFLAGS="-lm -lpthread -arch arm64 -arch x86_64" \
	$(MAKE) all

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
