#include "pattern_generator.h"
#include "logger.h"

#include <algorithm>

// ─── Constructor ────────────────────────────────────────────────────────────

PatternGenerator::PatternGenerator(const PatternConfig& config)
    : m_config(config), m_decoder(DecoderMode::X86), m_wildcarding() {
}

// ─── Generate Pattern ───────────────────────────────────────────────────────
// Non-incremental form: expand to max_pattern_length, then return.
// Implemented as a delegate to GenerateIncremental with a never-stop predicate
// to avoid duplicating the decode/wildcard loop.

std::vector<uint8_t> PatternGenerator::Generate(uintptr_t address,
                                                  const MemoryReader& reader) const {
    return GenerateIncremental(
        address, reader,
        [](const std::vector<uint8_t>&) { return false; });
}

// ─── Generate Pattern Incrementally ───────────────────────────────────────────────
// Decode one instruction at a time, copy bytes into pattern, apply wildcards,
// then ask `stop_predicate` whether the current trimmed pattern is acceptable.
// Stops as soon as the predicate returns true — enabling shortest-unique
// signature search.

std::vector<uint8_t> PatternGenerator::GenerateIncremental(
    uintptr_t address,
    const MemoryReader& reader,
    const StopPredicate& stop_predicate) const {

    // Read initial bytes from target address
    auto buffer = reader.ReadBytes(address, m_config.read_buffer_size);
    if (buffer.empty()) {
        Logger::Error("Failed to read bytes at target address");
        return {};
    }

    std::vector<uint8_t> pattern;
    pattern.reserve(m_config.max_pattern_length);

    size_t offset = 0;

    while (offset < buffer.size() && pattern.size() < m_config.max_pattern_length) {
        InstructionInfo info;
        if (!m_decoder.Decode(buffer.data() + offset, buffer.size() - offset,
                              address + offset, info)) {
            Logger::Error("Disassembler failed at offset %zu", offset);
            break;
        }

        // Analyze instruction for wildcarding
        m_wildcarding.Analyze(info);

        // Copy instruction bytes to pattern
        size_t instr_start = pattern.size();
        for (uint8_t i = 0; i < info.length; ++i) {
            pattern.push_back(buffer[offset + i]);
        }

        // Apply wildcards to the instruction bytes in pattern
        m_wildcarding.Apply(pattern.data() + instr_start, info);

        offset += info.length;

        // Check candidate: trimmed pattern, terminated by a non-wildcard byte,
        // at or above the configured minimum length. Only then ask the caller.
        std::vector<uint8_t> candidate = pattern;
        TrimTrailingWildcards(candidate);

        if (candidate.size() >= m_config.min_pattern_length &&
            !candidate.empty() && candidate.back() != WILDCARD_BYTE) {
            if (stop_predicate(candidate)) {
                return candidate;
            }
        }
    }

    // Loop exhausted without predicate accepting — return the full trimmed
    // pattern (matches the legacy behavior of `Generate`).
    TrimTrailingWildcards(pattern);

    if (pattern.size() < m_config.min_pattern_length) {
        Logger::Error("Pattern too short (%zu bytes)", pattern.size());
        return {};
    }

    return pattern;
}

// ─── Trim Trailing Wildcards ────────────────────────────────────────────────

void PatternGenerator::TrimTrailingWildcards(std::vector<uint8_t>& pattern) {
    while (!pattern.empty() && pattern.back() == WILDCARD_BYTE) {
        pattern.pop_back();
    }
}
