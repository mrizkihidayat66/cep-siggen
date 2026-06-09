#pragma once
// ─── Signature Serializer ───────────────────────────────────────────────────
// Converts raw pattern bytes into various output format strings.
// Supports 7 formats: RVA hex, module+offset, Pattern 1 (single ?), Pattern 2 (??),
// Pattern 3 (\xHH), Mask, C++ constexpr array.

#include "memory_reader.h"
#include "pattern_generator.h"
#include <cstdint>
#include <string>
#include <vector>

// ─── Output Format Flags ────────────────────────────────────────────────────

struct OutputFormats {
    bool rva_hex = true;               // "0x0008F836"
    bool module_offset = true;         // "Audition.exe+0x0008F836"
    bool pattern_single_qmark = true;  // Pattern 1: "A1 ? ? ? ? 56 3B 07"
    bool pattern_double_qmark = true;  // Pattern 2: "A1 ?? ?? ?? ?? 56 3B 07"
    bool pattern_backslash_x = true;   // Pattern 3: "\xA1\xAE\xAE..."
    bool mask = true;                  // "x????xxx"
    bool cpp_array = true;             // constexpr uint8_t Foo[] = { ... };
};

// ─── Serialized Output ──────────────────────────────────────────────────────

struct SerializedSignature {
    std::wstring rva_hex;               // RVA as hex string
    std::wstring module_offset;         // Module+offset format
    std::wstring pattern_single_qmark;  // Pattern 1: IDA single ? style
    std::wstring pattern_double_qmark;  // Pattern 2: IDA ?? style
    std::wstring pattern_backslash_x;   // Pattern 3: \xHH escape style
    std::wstring mask;                  // Mask string (x/?)
    std::wstring cpp_array;             // C++ constexpr array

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
    std::wstring FormatPatternSingleQMark(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatPatternDoubleQMark(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatBackslashX(const std::vector<uint8_t>& pattern) const;
    std::wstring FormatMask(const std::vector<uint8_t>& pattern) const;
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
