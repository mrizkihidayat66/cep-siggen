#include "memory_reader.h"
#include "plugin_interface.h"
#include "logger.h"

#include <algorithm>

// ─── Read Bytes ─────────────────────────────────────────────────────────────

std::vector<uint8_t> MemoryReader::ReadBytes(uintptr_t address, size_t length) const {
    auto read_fn = PluginInterface::GetReadProcessMemory();
    HANDLE hProcess = PluginInterface::GetProcessHandle();

    if (!read_fn || !hProcess) {
        Logger::Error("ReadProcessMemory API not available");
        return {};
    }

    std::vector<uint8_t> buffer(length, 0);
    SIZE_T bytes_read = 0;

    if (!read_fn(hProcess, reinterpret_cast<LPCVOID>(address),
                 buffer.data(), length, &bytes_read)) {
        Logger::Error("Failed to read memory at 0x%p", reinterpret_cast<void*>(address));
        return {};
    }

    buffer.resize(bytes_read);
    return buffer;
}

// ─── Get Module For Address ─────────────────────────────────────────────────

std::optional<ModuleInfo> MemoryReader::GetModuleForAddress(uintptr_t address) const {
    HANDLE hProcess = PluginInterface::GetProcessHandle();
    if (!hProcess) return std::nullopt;

    // Query memory info to find allocation base (module base)
    MEMORY_BASIC_INFORMATION mbi = {};
    if (!QueryMemoryInfo(address, mbi)) {
        Logger::Error("Failed to query memory info for address");
        return std::nullopt;
    }

    // Allocation base is the module base
    HMODULE hModule = reinterpret_cast<HMODULE>(mbi.AllocationBase);
    if (!hModule) return std::nullopt;

    // Get module information (base + size)
    MODULEINFO mod_info = {};
    if (!K32GetModuleInformation(hProcess, hModule, &mod_info, sizeof(mod_info))) {
        Logger::Error("Failed to get module information");
        return std::nullopt;
    }

    // Get module file name
    char filename[MAX_PATH] = {};
    if (!K32GetModuleFileNameExA(hProcess, hModule, filename, MAX_PATH)) {
        Logger::Error("Failed to get module file name");
        return std::nullopt;
    }

    // Extract just the filename from full path
    std::string full_path(filename);
    std::string name = full_path;
    auto last_slash = full_path.find_last_of("\\/");
    if (last_slash != std::string::npos) {
        name = full_path.substr(last_slash + 1);
    }

    ModuleInfo info;
    info.name = std::move(name);
    info.path = std::move(full_path);
    info.base = reinterpret_cast<uintptr_t>(mod_info.lpBaseOfDll);
    info.size = mod_info.SizeOfImage;

    return info;
}

// ─── Calculate RVA ──────────────────────────────────────────────────────────

uintptr_t MemoryReader::CalculateRVA(uintptr_t address, const ModuleInfo& module) const {
    return address - module.base;
}

// ─── Query Memory Info ──────────────────────────────────────────────────────

bool MemoryReader::QueryMemoryInfo(uintptr_t address, MEMORY_BASIC_INFORMATION& mbi) const {
    auto query_fn = PluginInterface::GetVirtualQueryEx();
    HANDLE hProcess = PluginInterface::GetProcessHandle();

    if (!query_fn || !hProcess) {
        Logger::Error("VirtualQueryEx API not available");
        return false;
    }

    return query_fn(hProcess, reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) != 0;
}

// ─── Is Address Committed ───────────────────────────────────────────────────

bool MemoryReader::IsAddressCommitted(uintptr_t address) const {
    MEMORY_BASIC_INFORMATION mbi = {};
    if (!QueryMemoryInfo(address, mbi)) return false;
    return mbi.State == MEM_COMMIT;
}

// ─── Get Target Pointer Size ────────────────────────────────────────────────

size_t MemoryReader::GetTargetPointerSize(HANDLE hProcess) {
    if (!hProcess) return sizeof(uintptr_t);
#if defined(_WIN64)
    BOOL is_wow64 = FALSE;
    if (IsWow64Process(hProcess, &is_wow64)) {
        return is_wow64 ? 4u : 8u;
    }
    return sizeof(uintptr_t);
#else
    (void)hProcess;
    return 4u;
#endif
}
