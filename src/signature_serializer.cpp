#include "signature_serializer.h"

#include <sstream>
#include <iomanip>
#include <utility>

// ─── Constructor ────────────────────────────────────────────────────────────

SignatureSerializer::SignatureSerializer(const OutputFormats& formats,
                                          size_t target_pointer_bytes)
    : m_formats(formats),
      m_pointer_bytes(target_pointer_bytes == 0 ? sizeof(uintptr_t)
                                                 : target_pointer_bytes) {
}

// ─── Serialize ──────────────────────────────────────────────────────────────

SerializedSignature SignatureSerializer::Serialize(const PatternResult& result,
                                                    const ModuleInfo& module) const {
    SerializedSignature out;

    uintptr_t rva = result.target_address - module.base;

    if (m_formats.rva_hex) {
        out.rva_hex = FormatRVAHex(rva);
    }
    if (m_formats.module_offset) {
        out.module_offset = FormatModuleOffset(module.name, rva);
    }
    if (m_formats.pattern_single_qmark) {
        out.pattern_single_qmark = FormatPatternSingleQMark(result.bytes);
    }
    if (m_formats.pattern_double_qmark) {
        out.pattern_double_qmark = FormatPatternDoubleQMark(result.bytes);
    }
    if (m_formats.pattern_backslash_x) {
        out.pattern_backslash_x = FormatBackslashX(result.bytes);
    }
    if (m_formats.mask) {
        out.mask = FormatMask(result.bytes);
    }
    if (m_formats.cpp_array) {
        // Build identifier-safe variable name: <module>_0x<padded_rva>
        std::ostringstream rva_hex;
        rva_hex << std::hex << std::uppercase
                << std::setw(m_pointer_bytes * 2) << std::setfill('0') << rva;
        std::string var_name = SanitizeIdentifier(module.name) + "_0x" + rva_hex.str();
        out.cpp_array = FormatCppArray(result.bytes, var_name);
    }

    // Build combined output. Each entry is followed by a blank line for
    // readability (\r\n\r\n). The final entry's trailing blank line is
    // intentional and matches reference plugins.
    std::wostringstream combined;

    // ─── Prepend status note block ──────────────────────────────────────────
    // Appears ABOVE RVA so the user immediately sees match status.
    if (result.used_fallback) {
        // Fallback: pattern belongs to anchor, not target directly.
        uintptr_t anchor_rva = rva - static_cast<uintptr_t>(result.fallback_offset);
        std::wostringstream anchor_hex;
        anchor_hex << L"0x" << std::hex << std::uppercase
                   << std::setw(m_pointer_bytes * 2) << std::setfill(L'0') << anchor_rva;
        std::wostringstream offset_hex;
        offset_hex << L"0x" << std::hex << std::uppercase << result.fallback_offset;

        combined << L"// cep-siggen: FALLBACK ANCHOR\r\n";
        combined << L"// pattern @ anchor RVA " << anchor_hex.str()
                 << L"; target = anchor + " << offset_hex.str()
                 << L" (RVA " << out.rva_hex << L")\r\n";
        combined << L"\r\n";
    } else if (!result.is_unique && result.total_matches > 0) {
        // Non-unique best-effort: show match index.
        combined << L"// cep-siggen: NOT UNIQUE \u2014 target = match #"
                 << result.target_match_index
                 << L" of " << result.total_matches << L"\r\n";
        combined << L"// pattern matches multiple locations; use with caution\r\n";
        combined << L"\r\n";
    }
    // Unique: no note block (clean output).

    // ─── Colon-aligned single-line entries ──────────────────────────────────
    // Pad each label so the ':' separator lines up in a single column. Width is
    // derived from the longest ENABLED single-line label (C++ Array is excluded
    // because it is multi-line). Each entry is "<label><pad> : <value>".
    std::vector<std::pair<std::wstring, std::wstring>> entries;
    if (!out.rva_hex.empty())
        entries.emplace_back(L"RVA", out.rva_hex);
    if (!out.module_offset.empty())
        entries.emplace_back(L"Module+Offset", out.module_offset);
    if (!out.pattern_single_qmark.empty())
        entries.emplace_back(L"Pattern 1", out.pattern_single_qmark);
    if (!out.pattern_double_qmark.empty())
        entries.emplace_back(L"Pattern 2", out.pattern_double_qmark);
    if (!out.pattern_backslash_x.empty())
        entries.emplace_back(L"Pattern 3", out.pattern_backslash_x);
    if (!out.mask.empty())
        entries.emplace_back(L"Mask", out.mask);

    size_t label_width = 0;
    for (const auto& e : entries) {
        label_width = (e.first.size() > label_width) ? e.first.size() : label_width;
    }

    for (const auto& e : entries) {
        combined << e.first
                 << std::wstring(label_width - e.first.size(), L' ')
                 << L" : " << e.second << L"\r\n\r\n";
    }

    // C++ Array is intentionally NOT colon-aligned (multi-line value).
    if (!out.cpp_array.empty())
        combined << L"C++ Array:\r\n" << out.cpp_array << L"\r\n\r\n";

    out.combined = combined.str();
    return out;
}

// ─── Format: RVA Hex ────────────────────────────────────────────────────────
// Zero-padded to the TARGET process's pointer width: x86 → 8 hex digits,
// x64 → 16 hex digits. Padding follows m_pointer_bytes (set per-call by
// the orchestrator after probing the attached process via IsWow64Process).
// Example (x86 target): rva=0x29CC9D → "0x0029CC9D"

std::wstring SignatureSerializer::FormatRVAHex(uintptr_t rva) const {
    std::wostringstream ss;
    ss << L"0x" << std::hex << std::uppercase
       << std::setw(m_pointer_bytes * 2) << std::setfill(L'0') << rva;
    return ss.str();
}

// ─── Format: Module+Offset ──────────────────────────────────────────────────
// Offset uses same target-aware zero-padding as RVA.
// Example (x86 target): "Game.exe+0x0029CC9D"

std::wstring SignatureSerializer::FormatModuleOffset(const std::string& module_name,
                                                      uintptr_t rva) const {
    std::wostringstream ss;
    ss << std::wstring(module_name.begin(), module_name.end())
       << L"+0x" << std::hex << std::uppercase
       << std::setw(m_pointer_bytes * 2) << std::setfill(L'0') << rva;
    return ss.str();
}

// ─── Format: Pattern 2 (Double Question Mark) ───────────────────────────────

std::wstring SignatureSerializer::FormatPatternDoubleQMark(const std::vector<uint8_t>& pattern) const {
    std::wostringstream ss;
    for (size_t i = 0; i < pattern.size(); ++i) {
        if (i > 0) ss << L' ';
        if (pattern[i] == WILD) {
            ss << L"??";
        } else {
            ss << std::hex << std::uppercase << std::setw(2) << std::setfill(L'0')
               << static_cast<unsigned>(pattern[i]);
        }
    }
    return ss.str();
}

// ─── Format: Pattern 1 (Single Question Mark) ───────────────────────────────

std::wstring SignatureSerializer::FormatPatternSingleQMark(const std::vector<uint8_t>& pattern) const {
    std::wostringstream ss;
    for (size_t i = 0; i < pattern.size(); ++i) {
        if (i > 0) ss << L' ';
        if (pattern[i] == WILD) {
            ss << L'?';
        } else {
            ss << std::hex << std::uppercase << std::setw(2) << std::setfill(L'0')
               << static_cast<unsigned>(pattern[i]);
        }
    }
    return ss.str();
}

// ─── Format: Pattern 3 (Backslash-x) ────────────────────────────────────────
// Wildcard (0xAE) stays as \xAE, just like the C++ array format.
// Example: "\xA1\xAE\xAE\xAE\xAE\x56\x3B\x07"

std::wstring SignatureSerializer::FormatBackslashX(const std::vector<uint8_t>& pattern) const {
    std::wostringstream ss;
    for (size_t i = 0; i < pattern.size(); ++i) {
        ss << L"\\x" << std::hex << std::uppercase << std::setw(2) << std::setfill(L'0')
           << static_cast<unsigned>(pattern[i]);
    }
    return ss.str();
}

// ─── Format: Mask ───────────────────────────────────────────────────────────

std::wstring SignatureSerializer::FormatMask(const std::vector<uint8_t>& pattern) const {
    std::wstring mask;
    mask.reserve(pattern.size());
    for (auto byte : pattern) {
        mask += (byte == WILD) ? L'?' : L'x';
    }
    return mask;
}

// ─── Format: C++ Constexpr Array ────────────────────────────────────────────
// var_name should be a valid C++ identifier (caller responsible — use
// SanitizeIdentifier for arbitrary input). Default is "pattern".

std::wstring SignatureSerializer::FormatCppArray(const std::vector<uint8_t>& pattern,
                                                  const std::string& var_name) const {
    std::wostringstream ss;
    std::wstring var_w(var_name.begin(), var_name.end());
    ss << L"constexpr uint8_t " << var_w << L"[] = { ";
    for (size_t i = 0; i < pattern.size(); ++i) {
        if (i > 0) ss << L", ";
        if (pattern[i] == WILD) {
            ss << L"0xAE";  // Wildcard marker
        } else {
            ss << L"0x" << std::hex << std::uppercase << std::setw(2) << std::setfill(L'0')
               << static_cast<unsigned>(pattern[i]);
        }
    }
    ss << L" };";
    return ss.str();
}

// ─── Sanitize Identifier ────────────────────────────────────────────────────
// Convert an arbitrary string (e.g., module filename) to a valid C++ identifier.
// Rules: any char outside [A-Za-z0-9_] becomes '_'. If the result starts with
// a digit, prefix it with '_'.
// Examples: "Game.exe" → "Game_exe"; "7zip.dll" → "_7zip_dll".

std::string SignatureSerializer::SanitizeIdentifier(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        bool ok = (c >= 'A' && c <= 'Z') ||
                  (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') ||
                  (c == '_');
        out.push_back(ok ? c : '_');
    }
    if (!out.empty() && out[0] >= '0' && out[0] <= '9') {
        out.insert(out.begin(), '_');
    }
    if (out.empty()) {
        out = "sig";
    }
    return out;
}
