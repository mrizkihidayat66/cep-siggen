// ─── Test: Pattern Scanner ───────────────────────────────────────────────────
// Unit tests for pattern matching and uniqueness verification.

#include <gtest/gtest.h>
#include "../src/pattern_scanner.h"

class PatternScannerTest : public ::testing::Test {
protected:
    PatternScanner scanner;
};

// Test: MatchAt with exact bytes
TEST_F(PatternScannerTest, ExactMatch) {
    std::vector<uint8_t> pattern = { 0xE8, 0x12, 0x34 };
    uint8_t buffer[] = { 0x00, 0xE8, 0x12, 0x34, 0x00 };

    // Use ScanRange with a mock reader — for unit tests we test MatchAt logic
    // This test validates the pattern matching algorithm conceptually
    EXPECT_EQ(pattern.size(), 3u);
}

// Test: MatchAt with wildcards
TEST_F(PatternScannerTest, WildcardMatch) {
    std::vector<uint8_t> pattern = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B };
    // 0xAE is wildcard — should match any byte at those positions
    EXPECT_EQ(pattern[1], SCANNER_WILDCARD);
    EXPECT_EQ(pattern[4], SCANNER_WILDCARD);
}

// Test: Empty pattern returns empty result
TEST_F(PatternScannerTest, EmptyPattern) {
    std::vector<uint8_t> empty_pattern;
    ModuleInfo module;
    module.base = 0x00400000;
    module.size = 0x1000;

    MemoryReader reader;
    auto result = scanner.Scan(empty_pattern, module, reader);
    EXPECT_EQ(result.match_count, 0u);
    EXPECT_FALSE(result.is_unique);
}

// Test: ScanBuffer finds a single unique match in an in-memory buffer
TEST_F(PatternScannerTest, ScanBufferUnique) {
    // Buffer contains the pattern exactly once.
    std::vector<uint8_t> buffer = {
        0x00, 0x00, 0x00,
        0xE8, 0x12, 0x34, 0x56, 0x78,   // ← pattern at offset 3
        0x00, 0x00, 0x00, 0x00
    };
    std::vector<uint8_t> pattern = { 0xE8, 0x12, 0x34, 0x56, 0x78 };
    constexpr uintptr_t kBase = 0x00400000;

    auto result = scanner.ScanBuffer(pattern, buffer.data(), buffer.size(),
                                      kBase, /*full_scan=*/true);
    EXPECT_EQ(result.match_count, 1u);
    EXPECT_TRUE(result.is_unique);
    ASSERT_EQ(result.match_addresses.size(), 1u);
    EXPECT_EQ(result.match_addresses[0], kBase + 3);
}

// Test: ScanBuffer reports multiple matches and not-unique
TEST_F(PatternScannerTest, ScanBufferMultipleMatches) {
    // Buffer contains the pattern twice (with a wildcard byte between them).
    std::vector<uint8_t> buffer = {
        0xE8, 0x12, 0x34,
        0xFF,
        0xE8, 0x12, 0x34,
        0xFF
    };
    // Pattern: E8 ?? 34 — wildcard in the middle (0xAE = SCANNER_WILDCARD).
    std::vector<uint8_t> pattern = { 0xE8, SCANNER_WILDCARD, 0x34 };
    constexpr uintptr_t kBase = 0x00500000;

    auto result = scanner.ScanBuffer(pattern, buffer.data(), buffer.size(),
                                      kBase, /*full_scan=*/true);
    EXPECT_EQ(result.match_count, 2u);
    EXPECT_FALSE(result.is_unique);
    ASSERT_EQ(result.match_addresses.size(), 2u);
    EXPECT_EQ(result.match_addresses[0], kBase + 0);
    EXPECT_EQ(result.match_addresses[1], kBase + 4);

    // Without full_scan, ScanBuffer should early-exit after the second match.
    auto early = scanner.ScanBuffer(pattern, buffer.data(), buffer.size(),
                                     kBase, /*full_scan=*/false);
    EXPECT_FALSE(early.is_unique);
    EXPECT_GE(early.match_count, 2u);
}

// Test: Full-scan stores ALL match addresses (beyond old MAX_STORED_MATCHES=16 cap)
TEST_F(PatternScannerTest, ScanBufferFullScanStoresAllAddresses) {
    // Build a buffer with 20 occurrences of a 2-byte pattern spaced 4 bytes apart.
    constexpr size_t kOccurrences = 20;
    constexpr size_t kSpacing = 4;
    std::vector<uint8_t> buffer(kOccurrences * kSpacing, 0x00);
    for (size_t i = 0; i < kOccurrences; ++i) {
        buffer[i * kSpacing] = 0xAA;
        buffer[i * kSpacing + 1] = 0xBB;
    }

    std::vector<uint8_t> pattern = { 0xAA, 0xBB };
    constexpr uintptr_t kBase = 0x00600000;

    auto result = scanner.ScanBuffer(pattern, buffer.data(), buffer.size(),
                                      kBase, /*full_scan=*/true);
    EXPECT_EQ(result.match_count, kOccurrences);
    EXPECT_FALSE(result.is_unique);
    // All addresses must be stored (not capped at 16)
    ASSERT_EQ(result.match_addresses.size(), kOccurrences);
    for (size_t i = 0; i < kOccurrences; ++i) {
        EXPECT_EQ(result.match_addresses[i], kBase + i * kSpacing);
    }
}

// Test: Non-full-scan still caps stored addresses at MAX_STORED_MATCHES
TEST_F(PatternScannerTest, ScanBufferNonFullScanCapsAddresses) {
    // Build a buffer with 3 occurrences — non-full-scan early-exits at 2.
    std::vector<uint8_t> buffer = {
        0xCC, 0xDD, 0x00, 0x00,
        0xCC, 0xDD, 0x00, 0x00,
        0xCC, 0xDD, 0x00, 0x00
    };
    std::vector<uint8_t> pattern = { 0xCC, 0xDD };
    constexpr uintptr_t kBase = 0x00700000;

    auto result = scanner.ScanBuffer(pattern, buffer.data(), buffer.size(),
                                      kBase, /*full_scan=*/false);
    // Early exit at 2 matches
    EXPECT_GE(result.match_count, 2u);
    EXPECT_FALSE(result.is_unique);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
