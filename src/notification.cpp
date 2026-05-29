#include "notification.h"
#include "plugin_interface.h"
#include "logger.h"

#include <cstdarg>
#include <cstdio>

// ─── Info ───────────────────────────────────────────────────────────────────

void Notification::Info(const char* message) {
    auto show_msg = PluginInterface::GetShowMessage();
    if (show_msg) {
        show_msg(const_cast<char*>(message));
    }
    Logger::Info("Notification: %s", message);
}

// ─── Error ──────────────────────────────────────────────────────────────────

void Notification::Error(const char* message) {
    auto show_msg = PluginInterface::GetShowMessage();
    if (show_msg) {
        // Prefix with [Error] for visibility
        char buf[512];
        std::snprintf(buf, sizeof(buf), "[Error] %s", message);
        show_msg(buf);
    }
    Logger::Error("Notification: %s", message);
}

// ─── Info Formatted ─────────────────────────────────────────────────────────

void Notification::InfoFmt(const char* format, ...) {
    char buf[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    Info(buf);
}

// ─── Error Formatted ────────────────────────────────────────────────────────

void Notification::ErrorFmt(const char* format, ...) {
    char buf[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    Error(buf);
}
