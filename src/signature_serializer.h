#pragma once
// ─── Signature Serializer ───────────────────────────────────────────────────
// Converts raw pattern bytes into various output format strings.
// Supports 6 formats: RVA hex, module+offset, IDA ?? style, IDA ? style,
// x64dbg mask, C++ constexpr array.

#include "memory_reader.h"
#include "pattern_generator.h"
#include <cstdint>
#include <string>
#include <vector>

// ─── Output Format Flags ────────────────────────────────────────────────────

struct OutputFormats {
    bool rva_hex = true;            // "game.exe+0x1A2B3"
    bool module_offset = true;      // "game.exe+0x1A2B3"
    bool ida_double_qmark = true;   // "E8 ?? ?? ?? ?? 8B 45"
    bool ida_single_qmark = true;   // "E8 ? ? ? ? 8B 45"
    bool x64dbg_mask = true;        // "E8 ?? ?? ?? ?? 8B 45" with mask "x????x"
    bool cpp_array = true;          // constexpr uint8_t pattern[] = { 0xE8, ... };
};

// ─── Serialized Output ──────────────────────────────────────────────────────

struct SerializedSignature {
    std::wstring rva_hex;           // RVA as hex string
    std::wstring module_offset;     // Module+offset format
    std::wstring ida_double_qmark;  // IDA pattern with ??
    std::wstring ida_single_qmark;  // IDA pattern with ?
    std::wstring x64dbg_pattern;    // x64dbg pattern string
    std::wstring x64dbg_mask;       // x64dbg mask string (x/?)
    std::wstring cpp_array;         // C++ constexpr array

    // Combined clipboard text (all enabled formats)
    std::wstring combined;
};

// ─── Signature Serializer ───────────────────────────────────────────────────

class SignatureSerializer {
public:
    explicit SignatureSerializer(const OutputFormats& formats = {},
                                  size_t target_pointer_bytes = sizeof(uintptr_t));

    // Serialize a pattern result into all enabled format strings
    SerializedSignature Serialize(const PatternResult& result,
                                  const ModuleInfo& module) const;

    // Individual format serializers
    std::wstring FormatRVAHex(uintptr_t rva) const;
    std::wstring FormatModuleOffset(const std::string& module_name, uintptr_t rva) const;
    std::wstring FormatIDADoubleQMark(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatIDASingleQMark(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatX64DbgPattern(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatX64DbgMask(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatCppArray(const std::vector<uint8_t>& pattern,
                                 const std::string& var_name = "pattern") const;

    // Sanitize an arbitrary string into a valid C++ identifier.
    // Replaces non [A-Za-z0-9_] with '_'. Prefixes leading digit with '_'.
    static std::string SanitizeIdentifier(const std::string& s);

    void SetFormats(const OutputFormats& formats) { m_formats = formats; }
    void SetTargetPointerBytes(size_t bytes) { m_pointer_bytes = bytes; }
    size_t GetTargetPointerBytes() const { return m_pointer_bytes; }

private:
    OutputFormats m_formats;

    // Target process pointer width in bytes (4 for x86, 8 for x64). Drives
    // zero-padding width for RVA / Module+Offset / C++ array variable name.
    size_t m_pointer_bytes;

    // Wildcard byte constant
    static constexpr uint8_t WILD = 0xAE;
};
