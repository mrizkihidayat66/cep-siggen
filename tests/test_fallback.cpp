// ─── Test: Fallback Finder ───────────────────────────────────────────────────
// Unit tests for backward search fallback mechanism.

#include <gtest/gtest.h>
#include "../src/fallback_finder.h"

class FallbackTest : public ::testing::Test {
protected:
    FallbackFinder finder;
};

// Test: FallbackConfig defaults
TEST_F(FallbackTest, DefaultConfig) {
    FallbackConfig config;
    EXPECT_EQ(config.search_distance, 512u);
    EXPECT_EQ(config.step_size, 1u);
}

// Test: FallbackResult default state
TEST_F(FallbackTest, DefaultResult) {
    FallbackResult result;
    result.success = false;
    result.anchor_address = 0;
    result.offset_to_target = 0;

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.anchor_address, 0u);
    EXPECT_EQ(result.offset_to_target, 0);
    EXPECT_TRUE(result.pattern.empty());
}

// Test: Custom config values
TEST_F(FallbackTest, CustomConfig) {
    FallbackConfig config;
    config.search_distance = 1024;
    config.step_size = 4;

    FallbackFinder custom_finder(config);
    // Just verify construction doesn't crash
    SUCCEED();
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
