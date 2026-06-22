#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdbool.h>

// ANSI escape codes
#define COLOR_RESET   "\x1b[0m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_RED     "\x1b[31m"
#define COLOR_MAGENTA "\x1b[35m"

// Enum cho cấp độ Log
typedef enum {
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR,
    LOG_DEBUG,
    LOG_SYSTEM
} LogLevel;

// Khởi tạo và đóng file log
bool initLogger(const char* filepath);
void closeLogger();

// Hàm ghi log chính
void sysLog(LogLevel level, const char* format, ...);

// Hàm giao diện
void printHeader();
void printMenu();
void clearScreen();
void pauseScreen();

// Hàm nhập liệu an toàn (chống trôi lệnh, nhập sai kiểu)
int getSafeIntInput(const char* prompt, int min_val, int max_val);
float getSafeFloatInput(const char* prompt, float min_val, float max_val);

void printWarning(const char* msg);
#endif