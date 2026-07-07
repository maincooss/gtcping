#include "terminal.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#ifdef PLATFORM_WINDOWS
    #include <windows.h>
    #include <conio.h>
    static HANDLE hStdout;
    static CONSOLE_SCREEN_BUFFER_INFO csbi;
#else
    #include <unistd.h>
    #include <sys/ioctl.h>
    #include <termios.h>
#endif

int terminal_init(void) {
#ifdef PLATFORM_WINDOWS
    hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hStdout == INVALID_HANDLE_VALUE) return -1;
    GetConsoleScreenBufferInfo(hStdout, &csbi);
    return 0;
#else
    /* Unix/Linux初始化 */
    return 0;
#endif
}

int terminal_cleanup(void) {
    return 0;
}

int terminal_clear(void) {
#ifdef PLATFORM_WINDOWS
    COORD coordScreen = {0, 0};
    DWORD cCharsWritten;
    DWORD dwConSize = csbi.dwSize.X * csbi.dwSize.Y;
    FillConsoleOutputCharacter(hStdout, ' ', dwConSize, coordScreen, &cCharsWritten);
    return 0;
#else
    printf("\033[2J");  /* ANSI清屏 */
    return 0;
#endif
}

int terminal_move_cursor(int x, int y) {
#ifdef PLATFORM_WINDOWS
    COORD pos = {(SHORT)x, (SHORT)y};
    SetConsoleCursorPosition(hStdout, pos);
    return 0;
#else
    printf("\033[%d;%dH", y, x);  /* ANSI移动光标 */
    return 0;
#endif
}

int terminal_hide_cursor(void) {
#ifdef PLATFORM_WINDOWS
    CONSOLE_CURSOR_INFO info;
    GetConsoleCursorInfo(hStdout, &info);
    info.bVisible = FALSE;
    SetConsoleCursorInfo(hStdout, &info);
    return 0;
#else
    printf("\033[?25l");  /* ANSI隐藏光标 */
    return 0;
#endif
}

int terminal_show_cursor(void) {
#ifdef PLATFORM_WINDOWS
    CONSOLE_CURSOR_INFO info;
    GetConsoleCursorInfo(hStdout, &info);
    info.bVisible = TRUE;
    SetConsoleCursorInfo(hStdout, &info);
    return 0;
#else
    printf("\033[?25h");  /* ANSI显示光标 */
    return 0;
#endif
}

int terminal_set_color(terminal_color_t fg, terminal_color_t bg) {
#ifdef PLATFORM_WINDOWS
    WORD wAttrs = 0;
    if (fg != COLOR_DEFAULT) wAttrs |= (WORD)fg;
    if (bg != COLOR_DEFAULT) wAttrs |= ((WORD)bg << 4);
    SetConsoleTextAttribute(hStdout, wAttrs);
    return 0;
#else
    if (fg <= COLOR_WHITE) {
        printf("\033[3%dm", (int)fg);
    }
    if (bg <= COLOR_WHITE) {
        printf("\033[4%dm", (int)bg);
    }
    return 0;
#endif
}

int terminal_reset_color(void) {
#ifdef PLATFORM_WINDOWS
    SetConsoleTextAttribute(hStdout, csbi.wAttributes);
    return 0;
#else
    printf("\033[0m");  /* ANSI重置 */
    return 0;
#endif
}

int terminal_write(const char *text) {
    if (!text) return -1;
    return printf("%s", text);
}

int terminal_printf(const char *fmt, ...) {
    if (!fmt) return -1;
    va_list args;
    va_start(args, fmt);
    int ret = vprintf(fmt, args);
    va_end(args);
    return ret;
}

int terminal_flush(void) {
    return fflush(stdout);
}

int terminal_get_width(void) {
#ifdef PLATFORM_WINDOWS
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hStdout, &csbi);
    return csbi.srWindow.Right - csbi.srWindow.Left + 1;
#else
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    return w.ws_col;
#endif
}

int terminal_get_height(void) {
#ifdef PLATFORM_WINDOWS
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hStdout, &csbi);
    return csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
#else
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    return w.ws_row;
#endif
}

int terminal_supports_256color(void) {
    const char *term = getenv("TERM");
    if (!term) return 0;
    return (strstr(term, "256color") != NULL || strstr(term, "xterm") != NULL);
}
