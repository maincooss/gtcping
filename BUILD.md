# 编译指南

## 系统要求

- **Linux**: gcc 4.9+, make
- **macOS**: Xcode Command Line Tools (clang)
- **Windows**: MinGW-w64 或 Visual Studio 2019+

## Linux 编译

### 方法1：使用通用Makefile
```bash
make
make debug      # 调试版本
make release    # 优化版本
make clean      # 清理编译文件
```

### 方法2：使用平台特定Makefile
```bash
cd gtcping-linux-x86
make
./gtcping-linux-x86 google.com:80
```

## macOS 编译

### ARM64 (M1/M2/M3)
```bash
cd gtcping-macos-m
make
./gtcping-macos-m google.com
```

### 编译通用二进制 (x86_64 + ARM64)
```bash
cd gtcping-macos-m
make universal
# 生成支持两种架构的二进制
```

## Windows 编译

### 使用 MinGW
```bash
cd gtcping-windows-x86
make
gtcping-windows-x86.exe google.com
```

### 使用 MSVC (Visual Studio)
```bash
cd gtcping-windows-x86
nmake /f Makefile.msvc
gtcping-windows-x86-msvc.exe google.com
```

## 编译故障排除

### Linux 编译失败

**问题**: `undefined reference to 'socket'`
- **解决**: socket 函数在 glibc 中。尝试：
```bash
CFLAGS="-Wall -Wextra -O2 -std=c11" make
```

**问题**: `error: 'for' loop initial declarations are only allowed in C99 mode`
- **解决**: 使用 `-std=c99` 或 `-std=c11`
```bash
CFLAGS="-Wall -Wextra -O2 -std=c99" make
```

### macOS 编译失败

**问题**: `ld: library not found for -lSystem`
- **解决**: 需要 Xcode 命令行工具
```bash
xcode-select --install
```

**问题**: `error: unsupported option '-fno-caret-diagnostics'`
- **解决**: 使用最新的 clang
```bash
brew install llvm
```

### Windows 编译失败

**问题**: `gcc: command not found`
- **解决**: 安装 MinGW-w64
  - 下载: https://www.mingw-w64.org/
  - 或使用 Chocolatey: `choco install mingw`
  - 或使用 MSYS2: `pacman -S mingw-w64-x86_64-gcc`

**问题**: `undefined reference to '_socket'`
- **解决**: 需要链接 ws2_32。Makefile 已包含，检查是否正确。

## 快速验证编译

编译后测试：
```bash
# Linux
./gtcping-linux-x86 -h
./gtcping-linux-x86 google.com:80

# macOS
./gtcping-macos-m -h
./gtcping-macos-m google.com:80

# Windows
gtcping-windows-x86.exe -h
gtcping-windows-x86.exe google.com:80
```

## 性能编译优化

编译优化版本以获得最佳性能：
```bash
# 使用 -O3 优化
CFLAGS="-Wall -Wextra -O3 -march=native -std=c11" make

# 启用 LTO (Link Time Optimization) - gcc 4.9+
CFLAGS="-Wall -Wextra -O3 -flto -march=native -std=c11" \
LDFLAGS="-flto" make
```

## 调试编译

调试版本包含符号和禁用优化：
```bash
make debug

# 或手动指定
CFLAGS="-Wall -Wextra -g -O0 -std=c11 -DDEBUG" make

# 使用 gdb 调试
gdb ./gtcping-linux-x86
(gdb) run google.com:80
```

## 静态编译

创建独立的可执行文件（不依赖系统库）：
```bash
# Linux
LDFLAGS="-static" make

# macOS (不推荐，Apple 不支持静态链接)
# 跳过此步

# Windows (MinGW)
LDFLAGS="-static" make
```

## 交叉编译

### 在 Linux 上编译 Windows 版本
```bash
# 安装交叉编译工具
sudo apt-get install mingw-w64

# 编译
CC=x86_64-w64-mingw32-gcc make
```

### 在 Linux/macOS 上编译 ARM 版本
```bash
# 安装 ARM 工具链
# Ubuntu/Debian
sudo apt-get install gcc-arm-linux-gnueabihf

# 编译
CC=arm-linux-gnueabihf-gcc make
```

## 清理和重建

```bash
# 清理所有编译文件
make clean

# 完全清理（包括依赖文件）
rm -rf *.o *.d src/**/*.o src/**/*.d

# 重建
make
```

## 并行编译

使用多个 CPU 核心加速编译：
```bash
make -j4  # 使用 4 个核心
make -j   # 使用所有可用核心
```
