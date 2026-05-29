#include "plugin_interface.h"
#include "logger.h"
#include "notification.h"
#include "config.h"
#include "memory_reader.h"
#include "instruction_decoder.h"
#include "pattern_generator.h"
#include "pattern_scanner.h"
#include "fallback_finder.h"
#include "signature_serializer.h"
#include "clipboard_manager.h"

#include <chrono>
#include <cstring>

// ─── Static Members ─────────────────────────────────────────────────────────

ExportedFunctions* PluginInterface::s_ef = nullptr;
int PluginInterface::s_plugin_id = -1;
int PluginInterface::s_function_id = -1;

// ─── Static Struct Copy ─────────────────────────────────────────────────────
// CE may move/free its ExportedFunctions struct after Initialize returns.
// We must copy the struct into our own static DLL storage and reference
// only that copy for the plugin's lifetime. This matches the working
// reference plugin's pattern (verified via IDA: CEPSigMaker copies the
// full 1272-byte struct to its own .data section before using it).
static ExportedFunctions s_ef_storage = {};

// ─── Plugin Type 6 Init (static storage) ────────────────────────────────────
static char s_menu_name[] = "Generate Signature";
static char s_menu_shortcut[] = "Ctrl+Alt+S";

// ─── Public Interface ───────────────────────────────────────────────────────

int PluginInterface::Initialize(ExportedFunctions* ef, int plugin_id) {
    if (!ef) {
        Logger::Error("ExportedFunctions pointer is null");
        return 0;
    }

    // Validate the struct is at least as large as the fields we use.
    // CE may pass a larger struct (newer SDK), but we only copy what we know.
    if (ef->sizeofExportedFunctions < static_cast<int>(sizeof(ExportedFunctions))) {
        Logger::Error("ExportedFunctions too small: %d (need >= %zu)",
                      ef->sizeofExportedFunctions, sizeof(ExportedFunctions));
        return 0;
    }

    // Copy CE's struct into our own static storage — CE's pointer may become
    // invalid after this call (e.g., on settings save / plugin reload).
    std::memcpy(&s_ef_storage, ef, sizeof(ExportedFunctions));
    s_ef = &s_ef_storage;
    s_plugin_id = plugin_id;

    // Register as disassembler context menu plugin (type 6)
    static PLUGINTYPE6_INIT init = {};
    init.name = s_menu_name;
    init.callbackroutine = &OnGenerateSignature;
    init.callbackroutineOnPopup = nullptr;  // Always show
    init.shortcut = s_menu_shortcut;

    s_function_id = s_ef->RegisterFunction(plugin_id, ptDisassemblerContext, &init);
    if (s_function_id == -1) {
        Logger::Error("Failed to register plugin function");
        s_ef = nullptr;
        return 0;
    }

    Logger::Info("Plugin initialized successfully (function_id=%d)", s_function_id);
    return 1;
}

int PluginInterface::Disable() {
    if (s_ef && s_plugin_id != -1 && s_function_id != -1) {
        s_ef->UnregisterFunction(s_plugin_id, s_function_id);
    }

    s_ef = nullptr;
    s_plugin_id = -1;
    s_function_id = -1;

    Logger::Info("Plugin disabled");
    return 1;
}

// ─── API Accessors ──────────────────────────────────────────────────────────

CE_ReadProcessMemory PluginInterface::GetReadProcessMemory() {
    if (!s_ef || !s_ef->ReadProcessMemory) return nullptr;
    // ReadProcessMemory is a pointer-to-pointer; dereference once to get callable
    return *s_ef->ReadProcessMemory;
}

CE_VirtualProtectEx PluginInterface::GetVirtualProtectEx() {
    if (!s_ef || !s_ef->VirtualProtectEx) return nullptr;
    return *s_ef->VirtualProtectEx;
}

CE_VirtualQueryEx PluginInterface::GetVirtualQueryEx() {
    if (!s_ef || !s_ef->VirtualQueryEx) return nullptr;
    return *s_ef->VirtualQueryEx;
}

CEP_SHOWMESSAGE PluginInterface::GetShowMessage() {
    if (!s_ef) return nullptr;
    return s_ef->ShowMessage;
}

HANDLE PluginInterface::GetProcessHandle() {
    if (!s_ef || !s_ef->OpenedProcessHandle) return nullptr;
    return *s_ef->OpenedProcessHandle;
}

DWORD PluginInterface::GetProcessId() {
    if (!s_ef || !s_ef->OpenedProcessID) return 0;
    return *s_ef->OpenedProcessID;
}

// ─── Menu Callback ──────────────────────────────────────────────────────────

BOOL __stdcall PluginInterface::OnGenerateSignature(UINT_PTR* selectedAddress) {
    auto start_time = std::chrono::steady_clock::now();

    // Dereference the pointer to get the actual address
    uintptr_t selected_address = *selectedAddress;

    // Validate address
    if (!selected_address) {
        Notification::Error("Invalid selected address");
        return 0;
    }

    // Validate process handle
    HANDLE hProcess = GetProcessHandle();
    if (!hProcess) {
        Notification::Error("Invalid process handle");
        return 0;
    }

    // Check process is still alive
    DWORD exit_code = 0;
    if (!GetExitCodeProcess(hProcess, &exit_code) || exit_code != STILL_ACTIVE) {
        Notification::Error("The process was closed");
        return 0;
    }

    // Load configuration
    const auto& cfg = Config::Get();

    // Initialize components
    MemoryReader reader;
    PatternScanner scanner;

    PatternConfig gen_config;
    gen_config.max_pattern_length = cfg.max_pattern_length;
    gen_config.min_pattern_length = cfg.min_pattern_length;
    gen_config.read_buffer_size = cfg.max_pattern_length;
    PatternGenerator generator(gen_config);

    // Get module info for the selected address
    auto module_opt = reader.GetModuleForAddress(selected_address);
    if (!module_opt.has_value()) {
        Notification::Error("Failed to identify module for address");
        return 0;
    }
    const ModuleInfo& module = module_opt.value();

    Logger::Info("Generating signature at 0x%p in %s (base: 0x%p, size: 0x%zX)",
                 reinterpret_cast<void*>(selected_address),
                 module.name.c_str(),
                 reinterpret_cast<void*>(module.base),
                 module.size);

    // ─── Cache the entire module bytes once ─────────────────────────────────
    // Incremental expansion calls the scanner many times against the same
    // module; reading via cross-process syscalls each pass would be expensive.
    auto module_bytes = reader.ReadBytes(module.base, module.size);
    if (module_bytes.empty()) {
        Notification::Error("Failed to read module memory");
        return 0;
    }

    // ─── Step 2.5: Incremental Expansion with Uniqueness Check ──────────────

    PatternResult result;
    result.target_address = selected_address;
    result.used_fallback = false;
    result.fallback_offset = 0;

    // Generate pattern incrementally — stop as soon as the current trimmed
    // candidate is unique within the module.
    auto pattern = generator.GenerateIncremental(
        selected_address, reader,
        [&](const std::vector<uint8_t>& candidate) {
            auto sr = scanner.ScanBuffer(candidate,
                                         module_bytes.data(),
                                         module_bytes.size(),
                                         module.base,
                                         /*full_scan=*/false);
            return sr.is_unique;
        });

    if (pattern.empty()) {
        Notification::Error("Failed to generate pattern at address");
        return 0;
    }

    // Re-scan the final pattern to determine match_count / uniqueness.
    // (GenerateIncremental returned either the first unique candidate, or
    // the full max-length pattern if none was unique.)
    auto scan_result = scanner.ScanBuffer(pattern,
                                          module_bytes.data(),
                                          module_bytes.size(),
                                          module.base,
                                          /*full_scan=*/false);

    if (scan_result.is_unique) {
        // Pattern is unique — success
        result.bytes = std::move(pattern);
        result.match_count = 1;
        result.is_unique = true;
    } else {
        // Pattern is NOT unique — try fallback
        Logger::Info("Pattern not unique (%zu matches), attempting fallback...",
                     scan_result.match_count);

        FallbackConfig fb_config;
        fb_config.search_distance = cfg.fallback_search_distance;
        FallbackFinder fallback(fb_config);

        auto fb_result = fallback.FindAnchor(selected_address, module,
                                              reader, generator, scanner);

        if (fb_result.success) {
            result.bytes = std::move(fb_result.pattern);
            result.match_count = 1;
            result.is_unique = true;
            result.used_fallback = true;
            result.fallback_offset = fb_result.offset_to_target;

            Logger::Info("Fallback succeeded: anchor at 0x%p, offset +%d",
                         reinterpret_cast<void*>(fb_result.anchor_address),
                         fb_result.offset_to_target);
        } else {
            // Last resort: use the non-unique pattern with a warning
            result.bytes = std::move(pattern);
            result.is_unique = false;

            // Full-scan to get accurate match count and target index
            auto full_result = scanner.ScanBuffer(result.bytes,
                                                   module_bytes.data(),
                                                   module_bytes.size(),
                                                   module.base,
                                                   /*full_scan=*/true);
            result.match_count = full_result.match_count;
            result.total_matches = full_result.match_count;

            // Find 1-based index of target address among matches
            result.target_match_index = 0;
            for (size_t i = 0; i < full_result.match_addresses.size(); ++i) {
                if (full_result.match_addresses[i] == selected_address) {
                    result.target_match_index = i + 1;
                    break;
                }
            }

            Logger::Warning("No unique pattern found, using best-effort (%zu matches, target=#%zu)",
                            result.total_matches, result.target_match_index);
        }
    }

    // ─── Serialize and Copy to Clipboard ────────────────────────────────────

    auto elapsed = std::chrono::steady_clock::now() - start_time;
    result.generation_time_ms = static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());

    size_t target_ptr_bytes = MemoryReader::GetTargetPointerSize(hProcess);
    SignatureSerializer serializer(cfg.output_formats, target_ptr_bytes);
    auto output = serializer.Serialize(result, module);

    if (output.combined.empty()) {
        Notification::Error("Serialization produced empty output");
        return 0;
    }

    // Copy to clipboard
    if (!ClipboardManager::CopyToClipboard(output.combined)) {
        Notification::Error("Failed to copy to clipboard");
        return 0;
    }

    // Show success notification
    if (result.is_unique) {
        if (result.used_fallback) {
            Notification::InfoFmt("Signature copied (fallback +%d, %ums)",
                                   result.fallback_offset, result.generation_time_ms);
        } else {
            Notification::InfoFmt("Signature copied (%zu bytes, %ums)",
                                   result.bytes.size(), result.generation_time_ms);
        }
    } else {
        Notification::InfoFmt("Signature copied (NOT UNIQUE: %zu matches, %ums)",
                               result.match_count, result.generation_time_ms);
    }

    return 1;
}
