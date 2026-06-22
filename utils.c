#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include "utils.h"

static FILE* log_file = NULL;

bool initLogger(const char* filepath) {
    log_file = fopen(filepath, "a");
    if (!log_file) {
        printf(COLOR_RED "[FATAL ERROR] Cannot open log file: %s\n" COLOR_RESET, filepath);
        return false;
    }
    sysLog(LOG_SYSTEM, "=== SIMULATOR SESSION STARTED ===");
    return true;
}

void closeLogger() {
    if (log_file) {
        sysLog(LOG_SYSTEM, "=== SIMULATOR SESSION ENDED ===");
        fclose(log_file);
        log_file = NULL;
    }
}

void sysLog(LogLevel level, const char* format, ...) {
    if (!log_file) return;

    time_t now;
    time(&now);
    struct tm *local = localtime(&now);
    
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", local);

    const char* level_str;
    switch (level) {
        case LOG_INFO:   level_str = "INFO"; break;
        case LOG_WARN:   level_str = "WARN"; break;
        case LOG_ERROR:  level_str = "ERROR"; break;
        case LOG_DEBUG:  level_str = "DEBUG"; break;
        case LOG_SYSTEM: level_str = "SYSTEM"; break;
        default:         level_str = "UNKNOWN"; break;
    }

    fprintf(log_file, "[%s] [%s] ", time_str, level_str);

    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);

    fprintf(log_file, "\n");
    fflush(log_file); // Ép ghi file ngay lập tức
}

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void pauseScreen() {
    printf(COLOR_YELLOW "\nPress Enter to continue..." COLOR_RESET);
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    getchar();
}

void printHeader() {
    clearScreen();
    printf(COLOR_CYAN);
    printf("=================================================================\n");
    printf("||                                                             ||\n");
    printf("||             CLOUD SYSTEM MANAGEMENT SIMULATOR               ||\n");
    printf("||                    Advanced Edition                         ||\n");
    printf("||                                                             ||\n");
    printf("=================================================================\n");
    printf(COLOR_RESET);
}

void printMenu() {
    printf(COLOR_GREEN "\n[ SYSTEM CONTROL PANEL ]\n" COLOR_RESET);
    printf("  1. Initialize Server Cluster\n");
    printf("  2. Load & Generate Requests\n");
    printf("  3. Run Real-time Simulation\n");
    printf("  4. Show Comprehensive Statistics\n");
    printf("  5. Purge Data & Reset System\n");
    printf("  6. Exit Simulator\n");
}

int getSafeIntInput(const char* prompt, int min_val, int max_val) {
    int value;
    char buffer[100];
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            if (sscanf(buffer, "%d", &value) == 1) {
                if (value >= min_val && value <= max_val) {
                    return value;
                } else {
                    printf(COLOR_RED "Value must be between %d and %d.\n" COLOR_RESET, min_val, max_val);
                }
            } else {
                printf(COLOR_RED "Invalid input. Please enter an integer.\n" COLOR_RESET);
            }
        }
    }
}
void printWarning(const char* msg) {
    printf(COLOR_YELLOW "[WARNING] %s\n" COLOR_RESET, msg);
    sysLog(LOG_WARN, "%s", msg); // Ghi luôn vào file log cho xịn
}