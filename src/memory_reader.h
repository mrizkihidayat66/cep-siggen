#pragma once
// ─── Memory Reader ──────────────────────────────────────────────────────────
// Abstracts process memory access using CE-provided API functions.

#include <Windows.h>
#include <Psapi.h>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// ─── Module Information ─────────────────────────────────────────────────────

struct ModuleInfo {
    std::string name;       // Module filename (e.g., "game.exe")
    std::string path;       // Full file path
    uintptr_t base;         // Module base address in process memory
    size_t size;            // Module size in bytes
};

// ─── Memory Reader ──────────────────────────────────────────────────────────

class MemoryReader {
public:
    MemoryReader() = default;

    // Read bytes from process memory at given address
    // Returns empty vector on failure
    std::vector<uint8_t> ReadBytes(uintptr_t address, size_t length) const;

    // Get module information for the module containing the given address
    std::optional<ModuleInfo> GetModuleForAddress(uintptr_t address) const;

    // Calculate RVA from absolute address
    uintptr_t CalculateRVA(uintptr_t address, const ModuleInfo& module) const;

    // Query memory page information
    bool QueryMemoryInfo(uintptr_t address, MEMORY_BASIC_INFORMATION& mbi) const;

    // Check if address is in committed memory
    bool IsAddressCommitted(uintptr_t address) const;

    // Determine the target process's native pointer size in bytes (4 or 8).
    // Detects WOW64 (32-bit process under 64-bit Windows) so a 64-bit plugin
    // attached to a 32-bit target reports 4. Falls back to sizeof(uintptr_t)
    // if the target cannot be queried.
    static size_t GetTargetPointerSize(HANDLE hProcess);
};
