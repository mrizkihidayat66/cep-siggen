#pragma once
// ─── Cheat Engine Plugin SDK Definitions ────────────────────────────────────
// Based on the official CE Plugin SDK (cepluginsdk.h) from:
// https://github.com/cheat-engine/cheat-engine/blob/master/Cheat%20Engine/plugin/cepluginsdk.h
// CE Plugin SDK version: 6 (CE 7.4+)

#include <Windows.h>
#include <cstdint>

// ─── Constants ──────────────────────────────────────────────────────────────

constexpr int CE_PLUGIN_VERSION_ID = 6;
constexpr const char* CE_PLUGIN_NAME = "CEP-SigGen 1.0 - (6.0+)";

// ─── Plugin Types ───────────────────────────────────────────────────────────

enum PluginType {
    ptAddressList = 0,
    ptMemoryView = 1,
    ptOnDebugEvent = 2,
    ptProcesswatcherEvent = 3,
    ptFunctionPointerchange = 4,
    ptMainMenu = 5,
    ptDisassemblerContext = 6,
    ptDisassemblerRenderLine = 7,
    ptAutoAssembler = 8
};

// ─── Plugin Version Structure ───────────────────────────────────────────────

struct PluginVersion {
    unsigned int version;
    char* pluginname;
};

// ─── Plugin Type 6 Callback Signatures ──────────────────────────────────────

// Type 6 callback: receives pointer to selected address (can modify it)
typedef BOOL(__stdcall* CEP_PLUGINTYPE6)(UINT_PTR* selectedAddress);

// Type 6 OnPopup callback: controls menu item visibility
typedef BOOL(__stdcall* CEP_PLUGINTYPE6ONPOPUP)(UINT_PTR selectedAddress, char** addressofname, BOOL* show);

// ─── Plugin Type 6 Init Structure ──────────────────────────────────────────

struct PLUGINTYPE6_INIT {
    char* name;                              // Menu item text (0-terminated)
    CEP_PLUGINTYPE6 callbackroutine;         // Called when menu item is clicked
    CEP_PLUGINTYPE6ONPOPUP callbackroutineOnPopup;  // Called when popup appears (can be NULL)
    char* shortcut;                          // Keyboard shortcut text (0-terminated)
};

// ─── CE Function Pointer Typedefs ───────────────────────────────────────────

typedef void(__stdcall* CEP_SHOWMESSAGE)(char* message);
typedef int(__stdcall* CEP_REGISTERFUNCTION)(int pluginid, PluginType functiontype, PVOID init);
typedef BOOL(__stdcall* CEP_UNREGISTERFUNCTION)(int pluginid, int functionid);
typedef HANDLE(__stdcall* CEP_GETMAINWINDOWHANDLE)(void);
typedef BOOL(__stdcall* CEP_AUTOASSEMBLE)(char* script);
typedef BOOL(__stdcall* CEP_ASSEMBLER)(UINT_PTR address, char* instruction, BYTE* output, int maxlength, int* returnedsize);
typedef BOOL(__stdcall* CEP_DISASSEMBLER)(UINT_PTR address, char* output, int maxsize);
typedef BOOL(__stdcall* CEP_CHANGEREGATADDRESS)(UINT_PTR address, PVOID changereg);
typedef BOOL(__stdcall* CEP_INJECTDLL)(char* dllname, char* functiontocall);
typedef int(__stdcall* CEP_FREEZEMEM)(UINT_PTR address, int size);
typedef BOOL(__stdcall* CEP_UNFREEZEMEM)(int freezeID);
typedef BOOL(__stdcall* CEP_FIXMEM)(void);
typedef BOOL(__stdcall* CEP_PROCESSLIST)(char* listbuffer, int listsize);
typedef BOOL(__stdcall* CEP_RELOADSETTINGS)(void);
typedef UINT_PTR(__stdcall* CEP_GETADDRESSFROMPOINTER)(UINT_PTR baseaddress, int offsetcount, int* offsets);

// ReadProcessMemory — POINTER TO a function pointer.
// The struct field holds &(RPM function pointer), dereference once to call.
typedef BOOL(__stdcall** CEP_READPROCESSMEMORY)(HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesRead);

// WriteProcessMemory — same pattern (pointer-to-pointer)
typedef BOOL(__stdcall** CEP_WRITEPROCESSMEMORY)(HANDLE hProcess, LPVOID lpBaseAddress, LPCVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesWritten);

// VirtualProtectEx — pointer-to-pointer
typedef BOOL(__stdcall** CEP_VIRTUALPROTECTEX)(HANDLE hProcess, LPVOID lpAddress, SIZE_T dwSize, DWORD flNewProtect, PDWORD lpflOldProtect);

// VirtualQueryEx — pointer-to-pointer
typedef SIZE_T(__stdcall** CEP_VIRTUALQUERYEX)(HANDLE hProcess, LPCVOID lpAddress, PMEMORY_BASIC_INFORMATION lpBuffer, SIZE_T dwLength);

// Plugin version 2+ types
typedef BOOL(__stdcall* CEP_NAMETOADDRESS)(char* name, UINT_PTR* address);
typedef BOOL(__stdcall* CEP_ADDRESSTONAME)(UINT_PTR address, char* name, int maxnamesize);
typedef BOOL(__stdcall* CEP_GENERATEAPIHOOKSCRIPT)(char* address, char* addresstojumpto, char* addresstogetnewcalladdress, char* script, int maxscriptsize);

// ─── Single-pointer function types (for accessor return values) ─────────────
// These are what you actually CALL after dereferencing the double-pointer fields.

using CE_ReadProcessMemory = BOOL(__stdcall*)(HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesRead);
using CE_VirtualProtectEx = BOOL(__stdcall*)(HANDLE hProcess, LPVOID lpAddress, SIZE_T dwSize, DWORD flNewProtect, PDWORD lpflOldProtect);
using CE_VirtualQueryEx = SIZE_T(__stdcall*)(HANDLE hProcess, LPCVOID lpAddress, PMEMORY_BASIC_INFORMATION lpBuffer, SIZE_T dwLength);

// ─── Exported Functions Struct ──────────────────────────────────────────────
// This is the struct CE passes to CEPlugin_InitializePlugin.
// Fields MUST be in exact order matching the official SDK.

struct ExportedFunctions {
    int sizeofExportedFunctions;
    CEP_SHOWMESSAGE ShowMessage;
    CEP_REGISTERFUNCTION RegisterFunction;
    CEP_UNREGISTERFUNCTION UnregisterFunction;
    PULONG OpenedProcessID;
    PHANDLE OpenedProcessHandle;
    CEP_GETMAINWINDOWHANDLE GetMainWindowHandle;
    CEP_AUTOASSEMBLE AutoAssemble;
    CEP_ASSEMBLER Assembler;
    CEP_DISASSEMBLER Disassembler;
    CEP_CHANGEREGATADDRESS ChangeRegistersAtAddress;
    CEP_INJECTDLL InjectDLL;
    CEP_FREEZEMEM FreezeMem;
    CEP_UNFREEZEMEM UnfreezeMem;
    CEP_FIXMEM FixMem;
    CEP_PROCESSLIST ProcessList;
    CEP_RELOADSETTINGS ReloadSettings;
    CEP_GETADDRESSFROMPOINTER GetAddressFromPointer;

    // Pointers to the pointers of the actual API functions.
    // Dereference once to get the callable function pointer.
    CEP_READPROCESSMEMORY ReadProcessMemory;
    CEP_WRITEPROCESSMEMORY WriteProcessMemory;
    PVOID GetThreadContext;
    PVOID SetThreadContext;
    PVOID SuspendThread;
    PVOID ResumeThread;
    PVOID OpenProcess;
    PVOID WaitForDebugEvent;
    PVOID ContinueDebugEvent;
    PVOID DebugActiveProcess;
    PVOID StopDebugging;
    PVOID StopRegisterChange;
    PVOID VirtualProtect;
    CEP_VIRTUALPROTECTEX VirtualProtectEx;
    CEP_VIRTUALQUERYEX VirtualQueryEx;
    PVOID VirtualAllocEx;
    PVOID CreateRemoteThread;
    PVOID OpenThread;
    PVOID GetPEProcess;
    PVOID GetPEThread;
    PVOID GetThreadsProcessOffset;
    PVOID GetThreadListEntryOffset;
    PVOID GetProcessnameOffset;
    PVOID GetDebugportOffset;
    PVOID GetPhysicalAddress;
    PVOID ProtectMe;
    PVOID GetCR4;
    PVOID GetCR3;
    PVOID SetCR3;
    PVOID GetSDT;
    PVOID GetSDTShadow;
    PVOID setAlternateDebugMethod;
    PVOID getAlternateDebugMethod;
    PVOID DebugProcess;
    PVOID ChangeRegOnBP;
    PVOID RetrieveDebugData;
    PVOID StartProcessWatch;
    PVOID WaitForProcessListData;
    PVOID GetProcessNameFromID;
    PVOID GetProcessNameFromPEProcess;
    PVOID KernelOpenProcess;
    PVOID KernelReadProcessMemory;
    PVOID KernelWriteProcessMemory;
    PVOID KernelVirtualAllocEx;
    PVOID IsValidHandle;
    PVOID GetIDTCurrentThread;
    PVOID GetIDTs;
    PVOID MakeWritable;
    PVOID GetLoadedState;
    PVOID DBKSuspendThread;
    PVOID DBKResumeThread;
    PVOID DBKSuspendProcess;
    PVOID DBKResumeProcess;
    PVOID KernelAlloc;
    PVOID GetKProcAddress;
    PVOID CreateToolhelp32Snapshot;
    PVOID Process32First;
    PVOID Process32Next;
    PVOID Thread32First;
    PVOID Thread32Next;
    PVOID Module32First;
    PVOID Module32Next;
    PVOID Heap32ListFirst;
    PVOID Heap32ListNext;

    // Delphi form pointers (advanced)
    PVOID mainform;
    PVOID memorybrowser;

    // Plugin Version 2+
    CEP_NAMETOADDRESS sym_nameToAddress;
    CEP_ADDRESSTONAME sym_addressToName;
    CEP_GENERATEAPIHOOKSCRIPT sym_generateAPIHookScript;

    // Plugin version 3+ (must exist for correct struct layout)
    PVOID loadDBK32;
    PVOID loaddbvmifneeded;
    PVOID previousOpcode;
    PVOID nextOpcode;
    PVOID disassembleEx;
    PVOID loadModule;
    PVOID aa_AddExtraCommand;
    PVOID aa_RemoveExtraCommand;

    // Version 4+ fields follow but we don't access them.
    // The struct is forward-compatible: CE checks sizeofExportedFunctions.
};

// ─── Plugin Export Declarations ─────────────────────────────────────────────
// NOTE: Exports are declared in src/cep-siggen.def to force undecorated names.
// Do NOT add __declspec(dllexport) here — it would re-introduce __stdcall
// name decoration on x86 (e.g., _CEPlugin_GetVersion@8) which CE cannot find.

extern "C" {
    int __stdcall CEPlugin_GetVersion(PluginVersion* pv, int sizeofpluginversion);
    int __stdcall CEPlugin_InitializePlugin(ExportedFunctions* ef, int pluginid);
    int __stdcall CEPlugin_DisablePlugin(void);
}
