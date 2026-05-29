#pragma once
// ─── Configuration ──────────────────────────────────────────────────────────
// Reads settings from cep-siggen.ini (INI format) next to the DLL.

#include "signature_serializer.h"
#include "pattern_generator.h"
#include "fallback_finder.h"
#include <string>

// ─── Full Configuration ─────────────────────────────────────────────────────

struct PluginConfig {
    // [General]
    size_t max_pattern_length = 128;
    size_t min_pattern_length = 5;
    size_t fallback_search_distance = 512;

    // [Output] — which formats to include in clipboard
    OutputFormats output_formats;

    // [Notification]
    int notification_duration_ms = 3000;
};

// ─── Config Manager ─────────────────────────────────────────────────────────

class Config {
public:
    // Load configuration from INI file next to the DLL.
    // If file doesn't exist, uses defaults.
    static bool Load();

    // Get current configuration (read-only)
    static const PluginConfig& Get();

    // Get path to the INI file
    static std::string GetIniPath();

private:
    // Parse INI file contents
    static bool ParseIniFile(const std::string& path);

    // Helper: read integer value from INI
    static int ReadInt(const std::string& path, const char* section,
                       const char* key, int default_value);

    // Helper: read boolean value from INI (0/1)
    static bool ReadBool(const std::string& path, const char* section,
                         const char* key, bool default_value);

    static PluginConfig s_config;
    static bool s_loaded;
};
