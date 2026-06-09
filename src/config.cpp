#include "config.h"
#include "logger.h"

#include <Windows.h>

// ─── Static Members ─────────────────────────────────────────────────────────

PluginConfig Config::s_config = {};
bool Config::s_loaded = false;

// ─── Get INI Path ───────────────────────────────────────────────────────────

std::string Config::GetIniPath() {
    char dll_path[MAX_PATH] = {};
    HMODULE hModule = nullptr;

    // Get handle to our own DLL
    GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&GetIniPath),
        &hModule
    );

    if (hModule) {
        GetModuleFileNameA(hModule, dll_path, MAX_PATH);
    }

    // Replace .dll extension with .ini
    std::string path(dll_path);
    auto dot_pos = path.rfind('.');
    if (dot_pos != std::string::npos) {
        path = path.substr(0, dot_pos) + ".ini";
    } else {
        path += ".ini";
    }

    return path;
}

// ─── Load ───────────────────────────────────────────────────────────────────

bool Config::Load() {
    std::string ini_path = GetIniPath();

    // Check if file exists
    DWORD attrs = GetFileAttributesA(ini_path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        Logger::Info("Config: INI file not found, using defaults: %s", ini_path.c_str());
        s_loaded = true;
        return true;  // Use defaults
    }

    return ParseIniFile(ini_path);
}

// ─── Parse INI File ─────────────────────────────────────────────────────────

bool Config::ParseIniFile(const std::string& path) {
    // [General]
    s_config.max_pattern_length = static_cast<size_t>(
        ReadInt(path, "General", "max_pattern_length", 128));
    s_config.min_pattern_length = static_cast<size_t>(
        ReadInt(path, "General", "min_pattern_length", 5));
    s_config.fallback_search_distance = static_cast<size_t>(
        ReadInt(path, "General", "fallback_search_distance", 512));

    // [Output]
    s_config.output_formats.rva_hex =
        ReadBool(path, "Output", "rva_hex", true);
    s_config.output_formats.module_offset =
        ReadBool(path, "Output", "module_offset", true);
    s_config.output_formats.pattern_single_qmark =
        ReadBool(path, "Output", "pattern_single_qmark", true);
    s_config.output_formats.pattern_double_qmark =
        ReadBool(path, "Output", "pattern_double_qmark", true);
    s_config.output_formats.pattern_backslash_x =
        ReadBool(path, "Output", "pattern_backslash_x", true);
    s_config.output_formats.mask =
        ReadBool(path, "Output", "mask", true);
    s_config.output_formats.cpp_array =
        ReadBool(path, "Output", "cpp_array", true);

    // [Notification]
    s_config.notification_duration_ms =
        ReadInt(path, "Notification", "duration_ms", 3000);

    s_loaded = true;
    Logger::Info("Config: loaded from %s", path.c_str());
    return true;
}

// ─── Get ────────────────────────────────────────────────────────────────────

const PluginConfig& Config::Get() {
    if (!s_loaded) {
        Load();
    }
    return s_config;
}

// ─── Read Int ───────────────────────────────────────────────────────────────

int Config::ReadInt(const std::string& path, const char* section,
                    const char* key, int default_value) {
    return static_cast<int>(GetPrivateProfileIntA(section, key, default_value, path.c_str()));
}

// ─── Read Bool ──────────────────────────────────────────────────────────────

bool Config::ReadBool(const std::string& path, const char* section,
                      const char* key, bool default_value) {
    return ReadInt(path, section, key, default_value ? 1 : 0) != 0;
}
