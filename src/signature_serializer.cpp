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
    if (m_formats.ida_double_qmark) {
        out.ida_double_qmark = FormatIDADoubleQMark(result.bytes);
    }
    if (m_formats.ida_single_qmark) {
        out.ida_single_qmark = FormatIDASingleQMark(result.bytes);
    }
    if (m_formats.x64dbg_mask) {
        out.x64dbg_pattern = FormatX64DbgPattern(result.bytes);
        out.x64dbg_mask = FormatX64DbgMask(result.bytes);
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
    if (!out.ida_double_qmark.empty())
        entries.emplace_back(L"IDA Pattern (??)", out.ida_double_qmark);
    if (!out.ida_single_qmark.empty())
        entries.emplace_back(L"IDA Pattern (?)", out.ida_single_qmark);
    if (!out.x64dbg_pattern.empty()) {
        entries.emplace_back(L"x64dbg Pattern", out.x64dbg_pattern);
        entries.emplace_back(L"x64dbg Mask", out.x64dbg_mask);
    }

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
// Example (x86 target): "Audition.exe+0x0029CC9D"

std::wstring SignatureSerializer::FormatModuleOffset(const std::string& module_name,
                                                      uintptr_t rva) const {
    std::wostringstream ss;
    ss << std::wstring(module_name.begin(), module_name.end())
       << L"+0x" << std::hex << std::uppercase
       << std::setw(m_pointer_bytes * 2) << std::setfill(L'0') << rva;
    return ss.str();
}

// ─── Format: IDA Double Question Mark ───────────────────────────────────────

std::wstring SignatureSerializer::FormatIDADoubleQMark(const std::vector<uint8_t>& pattern) const {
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

// ─── Format: IDA Single Question Mark ───────────────────────────────────────

std::wstring SignatureSerializer::FormatIDASingleQMark(const std::vector<uint8_t>& pattern) const {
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

// ─── Format: x64dbg Pattern ─────────────────────────────────────────────────

std::wstring SignatureSerializer::FormatX64DbgPattern(const std::vector<uint8_t>& pattern) const {
    // x64dbg uses same format as IDA ?? style
    return FormatIDADoubleQMark(pattern);
}

// ─── Format: x64dbg Mask ────────────────────────────────────────────────────

std::wstring SignatureSerializer::FormatX64DbgMask(const std::vector<uint8_t>& pattern) const {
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
// Examples: "Audition.exe" → "Audition_exe"; "7zip.dll" → "_7zip_dll".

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
