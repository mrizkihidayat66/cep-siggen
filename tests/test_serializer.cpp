// ─── Test: Signature Serializer ──────────────────────────────────────────────
// Unit tests for output format serialization.

#include <gtest/gtest.h>
#include "../src/signature_serializer.h"

namespace {

// Pointer-width zero-padded hex of `value` with leading "0x" prefix.
// Mirrors what FormatRVAHex / FormatModuleOffset emit for the current arch.
std::wstring ExpectedPaddedHex(uintptr_t value) {
    static constexpr wchar_t kHex[] = L"0123456789ABCDEF";
    std::wstring out;
    constexpr size_t kDigits = sizeof(uintptr_t) * 2;
    out.reserve(2 + kDigits);
    out.append(L"0x");
    for (size_t i = kDigits; i > 0; --i) {
        out.push_back(kHex[(value >> ((i - 1) * 4)) & 0xF]);
    }
    return out;
}

}  // namespace

class SerializerTest : public ::testing::Test {
protected:
    SignatureSerializer serializer;
};

// Test: Pattern 2 — double question mark format
TEST_F(SerializerTest, PatternDoubleQMarkFormat) {
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B, 0x45 };
    auto result = serializer.FormatPatternDoubleQMark(pattern);
    EXPECT_EQ(result, L"E8 ?? ?? ?? ?? 8B 45");
}

// Test: Pattern 1 — single question mark format
TEST_F(SerializerTest, PatternSingleQMarkFormat) {
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B, 0x45 };
    auto result = serializer.FormatPatternSingleQMark(pattern);
    EXPECT_EQ(result, L"E8 ? ? ? ? 8B 45");
}

// Test: Pattern 3 — backslash-x escape format
TEST_F(SerializerTest, PatternBackslashXFormat) {
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B, 0x45 };
    auto result = serializer.FormatBackslashX(pattern);
    EXPECT_EQ(result, L"\\xE8\\xAE\\xAE\\xAE\\xAE\\x8B\\x45");
}

// Test: Mask format
TEST_F(SerializerTest, MaskFormat) {
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B, 0x45 };
    auto mask = serializer.FormatMask(pattern);
    EXPECT_EQ(mask, L"x????xx");
}

// Test: RVA hex format — zero-padded to pointer width
TEST_F(SerializerTest, RVAHexFormat) {
    auto result = serializer.FormatRVAHex(0x29CC9D);
    EXPECT_EQ(result, ExpectedPaddedHex(0x29CC9D));
    EXPECT_EQ(result.size(), 2u + sizeof(uintptr_t) * 2);
    EXPECT_EQ(result.substr(0, 2), L"0x");
}

// Test: Module+offset format — offset zero-padded to pointer width
TEST_F(SerializerTest, ModuleOffsetFormat) {
    auto result = serializer.FormatModuleOffset("game.exe", 0x29CC9D);
    std::wstring expected = L"game.exe+" + ExpectedPaddedHex(0x29CC9D);
    EXPECT_EQ(result, expected);
}

// Test: C++ array format — default var_name is "pattern"
TEST_F(SerializerTest, CppArrayFormat) {
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0x8B };
    auto result = serializer.FormatCppArray(pattern);
    EXPECT_NE(result.find(L"0xE8"), std::wstring::npos);
    EXPECT_NE(result.find(L"0xAE"), std::wstring::npos);
    EXPECT_NE(result.find(L"0x8B"), std::wstring::npos);
    EXPECT_NE(result.find(L"constexpr"), std::wstring::npos);
    EXPECT_NE(result.find(L"pattern[]"), std::wstring::npos);
}

// Test: C++ array format with custom variable name
TEST_F(SerializerTest, CppArrayCustomName) {
    std::vector<uint8_t> pattern = { 0xE8, 0x8B };
    auto result = serializer.FormatCppArray(pattern, "Game_exe_0x0029CC9D");
    EXPECT_NE(result.find(L"constexpr uint8_t Game_exe_0x0029CC9D[] = {"),
              std::wstring::npos);
    EXPECT_EQ(result.find(L"pattern[]"), std::wstring::npos);
}

// Test: SanitizeIdentifier replaces invalid chars with '_' and prefixes leading digits
TEST_F(SerializerTest, SanitizeIdentifier) {
    EXPECT_EQ(SignatureSerializer::SanitizeIdentifier("Game.exe"), "Game_exe");
    EXPECT_EQ(SignatureSerializer::SanitizeIdentifier("7zip.dll"), "_7zip_dll");
    EXPECT_EQ(SignatureSerializer::SanitizeIdentifier("clean_name"), "clean_name");
    EXPECT_EQ(SignatureSerializer::SanitizeIdentifier("a b c"), "a_b_c");
    EXPECT_EQ(SignatureSerializer::SanitizeIdentifier(""), "sig");
}

// Test: Combined output has blank line between every entry
TEST_F(SerializerTest, BlankLineSeparator) {
    PatternResult pr;
    pr.bytes = { 0xE8, 0x12, 0x34, 0x56, 0x78 };
    pr.target_address = 0x00410000;
    pr.is_unique = true;
    pr.match_count = 1;

    ModuleInfo mod;
    mod.name = "game.exe";
    mod.base = 0x00400000;
    mod.size = 0x10000;

    auto out = serializer.Serialize(pr, mod);
    // Every emitted entry ends with "\r\n\r\n" — count them and confirm at
    // least two blank-line separators (i.e., multiple entries are spaced).
    size_t double_newlines = 0;
    size_t pos = 0;
    while ((pos = out.combined.find(L"\r\n\r\n", pos)) != std::wstring::npos) {
        ++double_newlines;
        pos += 4;
    }
    EXPECT_GE(double_newlines, 2u);
}

// Test: Empty pattern produces empty strings
TEST_F(SerializerTest, EmptyPattern) {
    std::vector<uint8_t> empty;
    auto result = serializer.FormatPatternDoubleQMark(empty);
    EXPECT_TRUE(result.empty());
}

// Test: RVA hex format with explicit 4-byte target (x86 process → 8 hex digits)
TEST_F(SerializerTest, RVAHexFormat_TargetX86) {
    SignatureSerializer ser32({}, 4);
    auto result = ser32.FormatRVAHex(0x29CC9D);
    EXPECT_EQ(result, L"0x0029CC9D");
    EXPECT_EQ(result.size(), 10u);  // "0x" + 8 digits
}

// Test: Module+offset format with explicit 4-byte target
TEST_F(SerializerTest, ModuleOffsetFormat_TargetX86) {
    SignatureSerializer ser32({}, 4);
    auto result = ser32.FormatModuleOffset("Game.exe", 0x29CC9D);
    EXPECT_EQ(result, L"Game.exe+0x0029CC9D");
}

// Test: RVA hex format with explicit 8-byte target (x64 process → 16 hex digits)
TEST_F(SerializerTest, RVAHexFormat_TargetX64) {
    SignatureSerializer ser64({}, 8);
    auto result = ser64.FormatRVAHex(0x29CC9D);
    EXPECT_EQ(result, L"0x000000000029CC9D");
    EXPECT_EQ(result.size(), 18u);  // "0x" + 16 digits
}

// Test: Non-unique note block appears above RVA with match index
TEST_F(SerializerTest, NotUniqueNote) {
    PatternResult pr;
    pr.bytes = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE };
    pr.target_address = 0x00401000;
    pr.is_unique = false;
    pr.used_fallback = false;
    pr.match_count = 4;
    pr.total_matches = 4;
    pr.target_match_index = 2;

    ModuleInfo mod;
    mod.name = "game.exe";
    mod.base = 0x00400000;
    mod.size = 0x10000;

    auto out = serializer.Serialize(pr, mod);
    // Note block must appear before the first aligned data entry. The " : "
    // separator only appears on data lines (notes use "//"), so it reliably
    // marks where the data section begins.
    auto note_pos = out.combined.find(L"// cep-siggen: NOT UNIQUE");
    auto data_pos = out.combined.find(L" : ");
    EXPECT_NE(note_pos, std::wstring::npos);
    EXPECT_NE(data_pos, std::wstring::npos);
    EXPECT_LT(note_pos, data_pos);
    // Must contain match index info
    EXPECT_NE(out.combined.find(L"#2 of 4"), std::wstring::npos);
    // Must contain caution line
    EXPECT_NE(out.combined.find(L"use with caution"), std::wstring::npos);
}

// Test: Fallback note block shows anchor RVA and offset
TEST_F(SerializerTest, FallbackNote) {
    SignatureSerializer ser32({}, 4);

    PatternResult pr;
    pr.bytes = { 0x55, 0x8B, 0xEC };
    pr.target_address = 0x0040101A;
    pr.is_unique = true;
    pr.used_fallback = true;
    pr.fallback_offset = 0x1A;
    pr.match_count = 1;
    pr.total_matches = 0;
    pr.target_match_index = 0;

    ModuleInfo mod;
    mod.name = "game.exe";
    mod.base = 0x00400000;
    mod.size = 0x10000;

    auto out = ser32.Serialize(pr, mod);
    // Note block must appear before the first aligned data entry.
    auto note_pos = out.combined.find(L"// cep-siggen: FALLBACK ANCHOR");
    auto data_pos = out.combined.find(L" : ");
    EXPECT_NE(note_pos, std::wstring::npos);
    EXPECT_NE(data_pos, std::wstring::npos);
    EXPECT_LT(note_pos, data_pos);
    // Must contain anchor RVA (target RVA 0x101A - offset 0x1A = 0x1000)
    EXPECT_NE(out.combined.find(L"anchor RVA 0x00001000"), std::wstring::npos);
    // Must contain offset
    EXPECT_NE(out.combined.find(L"anchor + 0x1A"), std::wstring::npos);
    // RVA line still shows TARGET address (label is colon-aligned/padded)
    EXPECT_NE(out.combined.find(L"RVA"), std::wstring::npos);
    EXPECT_NE(out.combined.find(L": 0x0000101A"), std::wstring::npos);
}

// Test: Unique pattern has NO note block (clean output)
TEST_F(SerializerTest, UniqueNoNote) {
    PatternResult pr;
    pr.bytes = { 0xE8, 0x12, 0x34, 0x56, 0x78 };
    pr.target_address = 0x00401000;
    pr.is_unique = true;
    pr.used_fallback = false;
    pr.match_count = 1;
    pr.total_matches = 0;
    pr.target_match_index = 0;

    ModuleInfo mod;
    mod.name = "game.exe";
    mod.base = 0x00400000;
    mod.size = 0x10000;

    auto out = serializer.Serialize(pr, mod);
    // No note block
    EXPECT_EQ(out.combined.find(L"// cep-siggen:"), std::wstring::npos);
    // Starts with the RVA entry (label is colon-aligned, so it begins with "RVA")
    EXPECT_EQ(out.combined.find(L"RVA"), 0u);
    // First data line is colon-aligned
    EXPECT_NE(out.combined.find(L" : "), std::wstring::npos);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
