#pragma once
// ─── Clipboard Manager ──────────────────────────────────────────────────────
// Copies formatted signature text to Windows clipboard using CF_UNICODETEXT.

#include <string>
#include <Windows.h>

class ClipboardManager {
public:
    // Copy wide string to clipboard as CF_UNICODETEXT.
    // Returns true on success.
    static bool CopyToClipboard(const std::wstring& text);

    // Get current clipboard text (for testing/verification)
    static std::wstring GetClipboardText();
};
