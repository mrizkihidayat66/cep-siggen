#include "fallback_finder.h"
#include "logger.h"

// ─── Constructor ────────────────────────────────────────────────────────────

FallbackFinder::FallbackFinder(const FallbackConfig& config)
    : m_config(config) {
}

// ─── Find Anchor ────────────────────────────────────────────────────────────

FallbackResult FallbackFinder::FindAnchor(uintptr_t target_address,
                                           const ModuleInfo& module,
                                           const MemoryReader& reader,
                                           const PatternGenerator& generator,
                                           const PatternScanner& scanner) const {
    FallbackResult result;
    result.success = false;
    result.anchor_address = 0;
    result.offset_to_target = 0;

    // Determine search start (go backward from target)
    uintptr_t search_start = target_address;
    if (target_address > m_config.search_distance) {
        search_start = target_address - m_config.search_distance;
    } else {
        search_start = module.base;  // Don't go below module base
    }

    // Clamp to module bounds
    if (search_start < module.base) {
        search_start = module.base;
    }

    Logger::Info("Fallback: searching backward from 0x%p (distance: %zu bytes)",
                 reinterpret_cast<void*>(target_address), m_config.search_distance);

    // Read the backward region for instruction decoding
    size_t region_size = target_address - search_start;
    if (region_size == 0) {
        Logger::Error("Fallback: no backward search space available");
        return result;
    }

    // Try each instruction-aligned position backward
    // We read the region and decode instructions forward from search_start
    auto region_bytes = reader.ReadBytes(search_start, region_size);
    if (region_bytes.empty()) {
        Logger::Error("Fallback: failed to read backward region");
        return result;
    }

    // Decode instructions in the region to get valid instruction boundaries
    InstructionDecoder decoder;
    auto instructions = decoder.DecodeAll(region_bytes.data(), region_bytes.size(),
                                           search_start, 0);

    // Try each instruction as a potential anchor (from closest to farthest)
    // Reverse iterate to prefer closer anchors
    for (auto it = instructions.rbegin(); it != instructions.rend(); ++it) {
        uintptr_t candidate_addr = it->address;

        // Skip if too close to target (would be same pattern)
        if (candidate_addr >= target_address) continue;

        // Generate pattern at this candidate
        auto pattern = generator.Generate(candidate_addr, reader);
        if (pattern.empty()) continue;

        // Check uniqueness
        auto scan_result = scanner.Scan(pattern, module, reader, false);
        if (scan_result.is_unique) {
            result.pattern = std::move(pattern);
            result.anchor_address = candidate_addr;
            result.offset_to_target = static_cast<int32_t>(target_address - candidate_addr);
            result.success = true;

            Logger::Info("Fallback: found unique anchor at 0x%p (offset: +%d)",
                         reinterpret_cast<void*>(candidate_addr), result.offset_to_target);
            return result;
        }
    }

    Logger::Error("Fallback: no unique anchor found within search distance");
    return result;
}
