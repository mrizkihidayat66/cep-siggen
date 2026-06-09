// ─── Integration Test: End-to-End Pattern Generation ────────────────────────
// Tests the full pipeline: decode → wildcard → generate → scan → serialize
// Uses synthetic byte buffers (no live process needed).

#include <gtest/gtest.h>
#include "../src/instruction_decoder.h"
#include "../src/wildcarding_engine.h"
#include "../src/pattern_generator.h"
#include "../src/pattern_scanner.h"
#include "../src/signature_serializer.h"

class IntegrationTest : public ::testing::Test {
protected:
    InstructionDecoder decoder{DecoderMode::X86};
    WildcardingEngine wildcarding;
    SignatureSerializer serializer;
};

// Test: Full decode → wildcard → serialize pipeline for a CALL instruction
TEST_F(IntegrationTest, CallInstructionFullPipeline) {
    // E8 78 56 34 12 = CALL rel32 (relative displacement 0x12345678)
    uint8_t code[] = { 0xE8, 0x78, 0x56, 0x34, 0x12, 0x8B, 0xC0 };

    // Step 1: Decode
    InstructionInfo info;
    ASSERT_TRUE(decoder.Decode(code, sizeof(code), 0x00401000, info));
    EXPECT_EQ(info.length, 5);
    EXPECT_EQ(info.mnemonic, ZYDIS_MNEMONIC_CALL);

    // Step 2: Wildcard
    wildcarding.Analyze(info);
    ASSERT_EQ(info.wildcard_ranges.size(), 1u);
    EXPECT_EQ(info.wildcard_ranges[0].offset, 1);
    EXPECT_EQ(info.wildcard_ranges[0].length, 4);

    // Step 3: Build pattern bytes with wildcards applied
    std::vector<uint8_t> pattern(code, code + 5);
    wildcarding.Apply(pattern.data(), info);

    EXPECT_EQ(pattern[0], 0xE8);
    EXPECT_EQ(pattern[1], 0xAE);
    EXPECT_EQ(pattern[2], 0xAE);
    EXPECT_EQ(pattern[3], 0xAE);
    EXPECT_EQ(pattern[4], 0xAE);

    // Step 4: Serialize to all formats
    auto pat_dq = serializer.FormatPatternDoubleQMark(pattern);
    auto pat_sq = serializer.FormatPatternSingleQMark(pattern);
    auto pat_bx = serializer.FormatBackslashX(pattern);
    auto mask = serializer.FormatMask(pattern);
    auto cpp = serializer.FormatCppArray(pattern);

    EXPECT_EQ(pat_dq, L"E8 ?? ?? ?? ??");
    EXPECT_EQ(pat_sq, L"E8 ? ? ? ?");
    EXPECT_EQ(pat_bx, L"\\xE8\\xAE\\xAE\\xAE\\xAE");
    EXPECT_EQ(mask, L"x????");
    EXPECT_NE(cpp.find(L"0xE8"), std::wstring::npos);
    EXPECT_NE(cpp.find(L"0xAE"), std::wstring::npos);
}

// Test: Multi-instruction pattern with mixed wildcarding
TEST_F(IntegrationTest, MultiInstructionPattern) {
    // PUSH EBP; MOV EBP, ESP; SUB ESP, 0x20; CALL rel32
    uint8_t code[] = {
        0x55,                           // PUSH EBP
        0x8B, 0xEC,                     // MOV EBP, ESP
        0x83, 0xEC, 0x20,               // SUB ESP, 0x20
        0xE8, 0x12, 0x34, 0x56, 0x78    // CALL rel32
    };

    std::vector<uint8_t> pattern;
    size_t offset = 0;

    while (offset < sizeof(code)) {
        InstructionInfo info;
        ASSERT_TRUE(decoder.Decode(code + offset, sizeof(code) - offset,
                                    0x00401000 + offset, info));

        wildcarding.Analyze(info);

        // Copy bytes
        size_t start = pattern.size();
        for (uint8_t i = 0; i < info.length; ++i) {
            pattern.push_back(code[offset + i]);
        }

        // Apply wildcards
        wildcarding.Apply(pattern.data() + start, info);

        offset += info.length;
    }

    // Expected: 55 8B EC 83 EC 20 E8 AE AE AE AE
    ASSERT_EQ(pattern.size(), 11u);
    EXPECT_EQ(pattern[0], 0x55);    // PUSH EBP — no wildcard
    EXPECT_EQ(pattern[1], 0x8B);    // MOV EBP, ESP — no wildcard
    EXPECT_EQ(pattern[2], 0xEC);
    EXPECT_EQ(pattern[3], 0x83);    // SUB ESP, 0x20 — small imm, no wildcard
    EXPECT_EQ(pattern[4], 0xEC);
    EXPECT_EQ(pattern[5], 0x20);
    EXPECT_EQ(pattern[6], 0xE8);    // CALL — opcode preserved
    EXPECT_EQ(pattern[7], 0xAE);    // displacement wildcarded
    EXPECT_EQ(pattern[8], 0xAE);
    EXPECT_EQ(pattern[9], 0xAE);
    EXPECT_EQ(pattern[10], 0xAE);

    // Serialize
    auto pat = serializer.FormatPatternDoubleQMark(pattern);
    EXPECT_EQ(pat, L"55 8B EC 83 EC 20 E8 ?? ?? ?? ??");
}

// Test: Pattern matching with wildcards against a buffer
TEST_F(IntegrationTest, PatternMatchingWithWildcards) {
    // Pattern: E8 ?? ?? ?? ?? 8B 45
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B, 0x45 };

    // Buffer containing two potential matches
    uint8_t buffer[] = {
        0x90, 0x90,                                     // NOP NOP
        0xE8, 0x11, 0x22, 0x33, 0x44, 0x8B, 0x45,     // Match 1 at offset 2
        0x90, 0x90, 0x90,                               // padding
        0xE8, 0xAA, 0xBB, 0xCC, 0xDD, 0x8B, 0x45,     // Match 2 at offset 12
        0x90
    };

    // Manual pattern match (simulating scanner logic)
    size_t match_count = 0;
    for (size_t i = 0; i + pattern.size() <= sizeof(buffer); ++i) {
        bool match = true;
        for (size_t j = 0; j < pattern.size(); ++j) {
            if (pattern[j] == 0xAE) continue;
            if (pattern[j] != buffer[i + j]) { match = false; break; }
        }
        if (match) match_count++;
    }

    EXPECT_EQ(match_count, 2u);  // Not unique — would trigger fallback
}

// Test: Serializer combined output contains all formats
TEST_F(IntegrationTest, SerializerCombinedOutput) {
    PatternResult result;
    result.bytes = { 0x55, 0x8B, 0xEC, 0xE8, 0xAE, 0xAE, 0xAE, 0xAE };
    result.target_address = 0x00401234;
    result.match_count = 1;
    result.is_unique = true;
    result.used_fallback = false;
    result.generation_time_ms = 5;

    ModuleInfo module;
    module.name = "test.exe";
    module.base = 0x00400000;
    module.size = 0x10000;

    OutputFormats all_on;
    SignatureSerializer full_serializer(all_on);
    auto output = full_serializer.Serialize(result, module);

    // All formats should be present in combined output. Single-line entries are
    // colon-aligned ("<label padded> : <value>"), so match the label text only.
    // C++ Array is multi-line and intentionally not aligned ("C++ Array:").
    EXPECT_NE(output.combined.find(L"RVA"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"Module+Offset"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"Pattern 1"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"Pattern 2"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"Pattern 3"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"Mask"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"C++ Array:"), std::wstring::npos);

    // Colon-aligned separator must be present on the single-line entries.
    EXPECT_NE(output.combined.find(L" : "), std::wstring::npos);

    // Verify specific format content
    // RVA / Module+offset are now zero-padded to pointer width — check for the
    // unpadded literal as a substring of the padded form (e.g. "0x00001234").
    EXPECT_NE(output.combined.find(L"00001234"), std::wstring::npos);          // RVA (padded)
    EXPECT_NE(output.combined.find(L"test.exe+0x"), std::wstring::npos);       // Module+offset prefix
    EXPECT_NE(output.combined.find(L"55 8B EC E8 ?? ?? ?? ??"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"55 8B EC E8 ? ? ? ?"), std::wstring::npos);
    EXPECT_NE(output.combined.find(L"xxxx????"), std::wstring::npos);          // mask: x for non-wild, ? for wild
    // Removed: x64dbg mask check (already covered above)
}

// Test: x64 mode decoding
TEST_F(IntegrationTest, X64ModeDecoding) {
    InstructionDecoder decoder64(DecoderMode::X64);

    // 48 8B 05 78 56 34 12 = MOV RAX, [RIP+0x12345678]
    uint8_t code[] = { 0x48, 0x8B, 0x05, 0x78, 0x56, 0x34, 0x12 };

    InstructionInfo info;
    ASSERT_TRUE(decoder64.Decode(code, sizeof(code), static_cast<uintptr_t>(0x40001000), info));
    EXPECT_EQ(info.length, 7);
    EXPECT_EQ(info.mnemonic, ZYDIS_MNEMONIC_MOV);

    // Should wildcard the RIP-relative displacement
    wildcarding.Analyze(info);
    EXPECT_FALSE(info.wildcard_ranges.empty());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
