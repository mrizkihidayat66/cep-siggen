#include "ce_sdk.h"
#include "plugin_interface.h"
#include "logger.h"

// ─── DLL Entry Point ────────────────────────────────────────────────────────

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*reserved*/) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            DisableThreadLibraryCalls(hModule);
            break;
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}

// ─── CE Plugin Exports ──────────────────────────────────────────────────────

extern "C" {

int __stdcall CEPlugin_GetVersion(PluginVersion* pv, int sizeofpluginversion) {
    if (!pv) {
        Logger::Error("PluginVersion is nullptr");
        return 0;
    }

    // Strict size validation — matches the reference plugin's behavior.
    // sizeof(PluginVersion) = 8 on x86, 16 on x64.
    if (sizeofpluginversion != static_cast<int>(sizeof(PluginVersion))) {
        Logger::Error("PluginVersion size mismatch: got %d, expected %zu",
                      sizeofpluginversion, sizeof(PluginVersion));
        return 0;
    }

    pv->version = CE_PLUGIN_VERSION_ID;
    pv->pluginname = const_cast<char*>(CE_PLUGIN_NAME);
    return 1;
}

int __stdcall CEPlugin_InitializePlugin(ExportedFunctions* ef, int pluginid) {
    if (!ef) {
        Logger::Error("ExportedFunctions is nullptr");
        return 0;
    }

    return PluginInterface::Initialize(ef, pluginid);
}

int __stdcall CEPlugin_DisablePlugin() {
    return PluginInterface::Disable();
}

} // extern "C"
