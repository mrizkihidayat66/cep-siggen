#pragma once
// ─── Pattern Generator ──────────────────────────────────────────────────────
// Core algorithm: reads instructions, applies wildcarding, builds pattern.

#include "instruction_decoder.h"
#include "wildcarding_engine.h"
#include "memory_reader.h"
#include <cstdint>
#include <functional>
#include <vector>

// ─── Pattern Result ─────────────────────────────────────────────────────────

struct PatternResult {
    std::vector<uint8_t> bytes;     // Pattern bytes (0xAE = wildcard)
    size_t match_count = 0;         // Number of matches found in module
    bool is_unique = false;         // True if exactly 1 match
    bool used_fallback = false;     // True if fallback mechanism was used
    int32_t fallback_offset = 0;    // Offset from fallback anchor to target
    uintptr_t target_address = 0;   // Original clicked address
    uint32_t generation_time_ms = 0;// Time taken to generate
    size_t target_match_index = 0;  // 1-based index of target among matches (0 = unique/N/A)
    size_t total_matches = 0;       // Total match count for non-unique patterns
};

// ─── Pattern Generator Configuration ────────────────────────────────────────

struct PatternConfig {
    size_t max_pattern_length = 128;    // Max bytes before fallback
    size_t min_pattern_length = 5;      // Minimum viable pattern
    size_t read_buffer_size = 128;      // Initial read size
};

// ─── Pattern Generator ──────────────────────────────────────────────────────

class PatternGenerator {
public:
    explicit PatternGenerator(const PatternConfig& config = {});

    // Generate pattern from address with wildcarding applied.
    // Does NOT validate uniqueness (that's PatternScanner's job).
    // Returns raw pattern bytes with wildcards.
    std::vector<uint8_t> Generate(uintptr_t address, const MemoryReader& reader) const;

    // Generate pattern incrementally, one instruction at a time, calling
    // `stop_predicate` after each instruction with the current pattern
    // (trailing wildcards trimmed). Returns the trimmed pattern at the moment
    // the predicate returns true; otherwise returns the full pattern when the
    // loop exits (size cap reached or decode error).
    //
    // Used by the orchestrator for shortest-unique pattern search: the
    // predicate runs `PatternScanner::ScanBuffer` and returns is_unique.
    using StopPredicate = std::function<bool(const std::vector<uint8_t>& trimmed)>;
    std::vector<uint8_t> GenerateIncremental(uintptr_t address,
                                              const MemoryReader& reader,
                                              const StopPredicate& stop_predicate) const;

private:
    // Trim trailing wildcard bytes from pattern
    static void TrimTrailingWildcards(std::vector<uint8_t>& pattern);

    PatternConfig m_config;
    InstructionDecoder m_decoder;
    WildcardingEngine m_wildcarding;
};
