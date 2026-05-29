#pragma once
// ─── Plugin Interface ───────────────────────────────────────────────────────
// Manages CE plugin lifecycle: initialization, menu registration, shutdown.

#include "ce_sdk.h"
#include <cstdint>

class PluginInterface {
public:
    // Initialize plugin with CE ExportedFunctions struct
    static int Initialize(ExportedFunctions* ef, int plugin_id);

    // Disable and cleanup plugin
    static int Disable();

    // Access CE-provided API functions
    static CE_ReadProcessMemory GetReadProcessMemory();
    static CE_VirtualProtectEx GetVirtualProtectEx();
    static CE_VirtualQueryEx GetVirtualQueryEx();
    static CEP_SHOWMESSAGE GetShowMessage();

    // Access process info
    static HANDLE GetProcessHandle();
    static DWORD GetProcessId();

private:
    // Menu callback — entry point for signature generation
    static BOOL __stdcall OnGenerateSignature(UINT_PTR* selectedAddress);

    // Stored state
    static ExportedFunctions* s_ef;
    static int s_plugin_id;
    static int s_function_id;
};
