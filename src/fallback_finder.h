#pragma once
// ─── Fallback Finder ────────────────────────────────────────────────────────
// When a pattern at the target address is not unique, searches backward
// for a nearby unique anchor and records the offset.

#include "pattern_generator.h"
#include "pattern_scanner.h"
#include "memory_reader.h"
#include <cstdint>
#include <optional>

// ─── Fallback Result ────────────────────────────────────────────────────────

struct FallbackResult {
    std::vector<uint8_t> pattern;   // The unique anchor pattern
    uintptr_t anchor_address;       // Address where the anchor pattern starts
    int32_t offset_to_target;       // Signed offset from anchor to original target
    bool success;                   // Whether a unique fallback was found
};

// ─── Fallback Configuration ─────────────────────────────────────────────────

struct FallbackConfig {
    size_t search_distance = 512;   // How far backward to search (bytes)
    size_t step_size = 1;           // Step size for backward search (instruction-aligned)
};

// ─── Fallback Finder ────────────────────────────────────────────────────────

class FallbackFinder {
public:
    explicit FallbackFinder(const FallbackConfig& config = {});

    // Search backward from target_address for a unique pattern.
    // Returns FallbackResult with the anchor pattern and offset.
    FallbackResult FindAnchor(uintptr_t target_address,
                              const ModuleInfo& module,
                              const MemoryReader& reader,
                              const PatternGenerator& generator,
                              const PatternScanner& scanner) const;

private:
    FallbackConfig m_config;
};
