#pragma once
// ─── Notification ───────────────────────────────────────────────────────────
// Wrapper around CE's ShowMessage for user-facing notifications.

#include <string>

class Notification {
public:
    // Show info message via CE's ShowMessage
    static void Info(const char* message);

    // Show error message via CE's ShowMessage
    static void Error(const char* message);

    // Show formatted info message
    static void InfoFmt(const char* format, ...);

    // Show formatted error message
    static void ErrorFmt(const char* format, ...);
};
