#include "clipboard_manager.h"
#include "logger.h"

// ─── Copy To Clipboard ──────────────────────────────────────────────────────

bool ClipboardManager::CopyToClipboard(const std::wstring& text) {
    if (text.empty()) {
        Logger::Error("Clipboard: empty text");
        return false;
    }

    if (!OpenClipboard(nullptr)) {
        Logger::Error("Clipboard: failed to open");
        return false;
    }

    // Clear existing clipboard content
    EmptyClipboard();

    // Allocate global memory for the text
    size_t byte_size = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, byte_size);
    if (!hMem) {
        CloseClipboard();
        Logger::Error("Clipboard: GlobalAlloc failed");
        return false;
    }

    // Copy text into global memory
    void* pMem = GlobalLock(hMem);
    if (!pMem) {
        GlobalFree(hMem);
        CloseClipboard();
        Logger::Error("Clipboard: GlobalLock failed");
        return false;
    }

    memcpy(pMem, text.c_str(), byte_size);
    GlobalUnlock(hMem);

    // Set clipboard data (clipboard takes ownership of hMem)
    if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
        GlobalFree(hMem);
        CloseClipboard();
        Logger::Error("Clipboard: SetClipboardData failed");
        return false;
    }

    CloseClipboard();
    Logger::Info("Clipboard: copied %zu characters", text.size());
    return true;
}

// ─── Get Clipboard Text ─────────────────────────────────────────────────────

std::wstring ClipboardManager::GetClipboardText() {
    if (!OpenClipboard(nullptr)) return {};
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        CloseClipboard();
        return {};
    }

    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (!hData) {
        CloseClipboard();
        return {};
    }

    const wchar_t* pText = static_cast<const wchar_t*>(GlobalLock(hData));
    if (!pText) {
        CloseClipboard();
        return {};
    }

    std::wstring result(pText);
    GlobalUnlock(hData);
    CloseClipboard();
    return result;
}
