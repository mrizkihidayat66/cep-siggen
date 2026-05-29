#include "logger.h"

#include <Windows.h>
#include <cstdio>

// ─── Static Members ─────────────────────────────────────────────────────────

#ifdef _DEBUG
LogLevel Logger::s_min_level = LogLevel::Debug;
#else
LogLevel Logger::s_min_level = LogLevel::Error;
#endif

// ─── Set Min Level ──────────────────────────────────────────────────────────

void Logger::SetMinLevel(LogLevel level) {
    s_min_level = level;
}

// ─── Log ────────────────────────────────────────────────────────────────────

void Logger::Log(LogLevel level, const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogVA(level, format, args);
    va_end(args);
}

// ─── Convenience Methods ────────────────────────────────────────────────────

void Logger::Debug(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogVA(LogLevel::Debug, format, args);
    va_end(args);
}

void Logger::Info(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogVA(LogLevel::Info, format, args);
    va_end(args);
}

void Logger::Warning(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogVA(LogLevel::Warning, format, args);
    va_end(args);
}

void Logger::Error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogVA(LogLevel::Error, format, args);
    va_end(args);
}

// ─── Internal Log Implementation ────────────────────────────────────────────

void Logger::LogVA(LogLevel level, const char* format, va_list args) {
    if (level < s_min_level) return;

    char message[1024];
    std::vsnprintf(message, sizeof(message), format, args);

    char output[1100];
    std::snprintf(output, sizeof(output), "[cep-siggen][%s] %s\n",
                  LevelToString(level), message);

    OutputDebugStringA(output);
}

// ─── Level To String ────────────────────────────────────────────────────────

const char* Logger::LevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::Debug:   return "DBG";
        case LogLevel::Info:    return "INF";
        case LogLevel::Warning: return "WRN";
        case LogLevel::Error:   return "ERR";
        default:                return "???";
    }
}
