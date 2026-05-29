// ─── Test: Wildcarding Engine ────────────────────────────────────────────────
// Unit tests for instruction wildcarding rules.

#include <gtest/gtest.h>
#include "../src/wildcarding_engine.h"
#include "../src/instruction_decoder.h"

class WildcardingTest : public ::testing::Test {
protected:
    InstructionDecoder decoder{DecoderMode::X86};
    WildcardingEngine engine;
};

// Test: Relative CALL (E8 xx xx xx xx) should wildcard 4-byte displacement
TEST_F(WildcardingTest, RelativeCallWildcarded) {
    // E8 12 34 56 78 = CALL rel32
    uint8_t bytes[] = { 0xE8, 0x12, 0x34, 0x56, 0x78 };

    InstructionInfo info;
    ASSERT_TRUE(decoder.Decode(bytes, sizeof(bytes), 0x00401000, info));

    engine.Analyze(info);

    // Should have one wildcard range covering the displacement
    ASSERT_EQ(info.wildcard_ranges.size(), 1u);
    EXPECT_EQ(info.wildcard_ranges[0].offset, 1u);
    EXPECT_EQ(info.wildcard_ranges[0].length, 4u);
}

// Test: Relative JMP (E9 xx xx xx xx) should wildcard 4-byte displacement
TEST_F(WildcardingTest, RelativeJmpWildcarded) {
    // E9 AB CD EF 01 = JMP rel32
    uint8_t bytes[] = { 0xE9, 0xAB, 0xCD, 0xEF, 0x01 };

    InstructionInfo info;
    ASSERT_TRUE(decoder.Decode(bytes, sizeof(bytes), 0x00401000, info));

    engine.Analyze(info);

    ASSERT_EQ(info.wildcard_ranges.size(), 1u);
    EXPECT_EQ(info.wildcard_ranges[0].offset, 1u);
    EXPECT_EQ(info.wildcard_ranges[0].length, 4u);
}

// Test: Simple register-to-register MOV should NOT be wildcarded
TEST_F(WildcardingTest, RegToRegNotWildcarded) {
    // 89 C8 = MOV EAX, ECX
    uint8_t bytes[] = { 0x89, 0xC8 };

    InstructionInfo info;
    ASSERT_TRUE(decoder.Decode(bytes, sizeof(bytes), 0x00401000, info));

    engine.Analyze(info);

    EXPECT_TRUE(info.wildcard_ranges.empty());
}

// Test: PUSH immediate small value should NOT be wildcarded
TEST_F(WildcardingTest, PushSmallImmNotWildcarded) {
    // 6A 01 = PUSH 1
    uint8_t bytes[] = { 0x6A, 0x01 };

    InstructionInfo info;
    ASSERT_TRUE(decoder.Decode(bytes, sizeof(bytes), 0x00401000, info));

    engine.Analyze(info);

    EXPECT_TRUE(info.wildcard_ranges.empty());
}

// Test: MOV with memory displacement should wildcard the displacement
TEST_F(WildcardingTest, MemoryDisplacementWildcarded) {
    // 8B 83 78 56 34 12 = MOV EAX, [EBX+0x12345678]
    uint8_t bytes[] = { 0x8B, 0x83, 0x78, 0x56, 0x34, 0x12 };

    InstructionInfo info;
    ASSERT_TRUE(decoder.Decode(bytes, sizeof(bytes), 0x00401000, info));

    engine.Analyze(info);

    ASSERT_GE(info.wildcard_ranges.size(), 1u);
    // Displacement should be wildcarded (4 bytes at offset 2)
    bool found_disp = false;
    for (const auto& range : info.wildcard_ranges) {
        if (range.offset == 2 && range.length == 4) {
            found_disp = true;
            break;
        }
    }
    EXPECT_TRUE(found_disp);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
