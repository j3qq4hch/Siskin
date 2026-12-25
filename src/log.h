#ifndef SISKIN_LOG_H
#define SISKIN_LOG_H

#include <stdint.h>

// Define LOG_IMPLEMENTATION before including this header in exactly one C file.
#if defined(__GNUC__)
__attribute__((format(printf, 3, 4)))
#endif
void log_info(const char *file, uint32_t line, const char *format, ...);

#define LOG_INFO(...) log_info(__FILE__, __LINE__, __VA_ARGS__)

#ifdef LOG_IMPLEMENTATION

#include <stdarg.h>
#include <stdio.h>

#define SOKOL_LOG_IMPL
#include "sokol_log.h"

void log_info(const char *file, uint32_t line, const char *format, ...) {
    char message[512];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(message, sizeof message, format, args);
    va_end(args);

    slog_func("siskin", 3 /* info */, 0,
              length < 0 ? "Log formatting failed" : message, line, file, NULL);
}

#endif // LOG_IMPLEMENTATION
#endif // SISKIN_LOG_H
