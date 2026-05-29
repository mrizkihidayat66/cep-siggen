#pragma once
// ─── Logger ─────────────────────────────────────────────────────────────────
// Debug/Release logging. Verbose in Debug, minimal in Release.
// Outputs to OutputDebugString (viewable in DebugView/VS Output).

#include <cstdarg>

// ─── Log Levels ─────────────────────────────────────────────────────────────

enum class LogLevel {
    Debug,      // Verbose debug info (Debug builds only)
    Info,       // General information
    Warning,    // Non-critical issues
    Error       // Critical failures
};

// ─── Logger ─────────────────────────────────────────────────────────────────

class Logger {
public:
    // Log at specific level
    static void Log(LogLevel level, const char* format, ...);

    // Convenience methods
    static void Debug(const char* format, ...);
    static void Info(const char* format, ...);
    static void Warning(const char* format, ...);
    static void Error(const char* format, ...);

    // Set minimum log level (default: Debug in debug builds, Error in release)
    static void SetMinLevel(LogLevel level);

private:
    static void LogVA(LogLevel level, const char* format, va_list args);
    static const char* LevelToString(LogLevel level);

    static LogLevel s_min_level;
};
