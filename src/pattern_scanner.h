#pragma once
// ─── Pattern Scanner ────────────────────────────────────────────────────────
// Scans module memory for pattern matches to verify uniqueness.

#include "memory_reader.h"
#include <cstdint>
#include <vector>

constexpr uint8_t SCANNER_WILDCARD = 0xAE;

// ─── Scan Result ────────────────────────────────────────────────────────────

struct ScanResult {
    size_t match_count = 0;                 // Total matches found
    std::vector<uintptr_t> match_addresses; // Addresses of matches (capped)
    bool is_unique = false;                 // Exactly 1 match
};

// ─── Pattern Scanner ────────────────────────────────────────────────────────

class PatternScanner {
public:
    PatternScanner() = default;

    // Scan entire module for pattern matches.
    // Stops early if more than 1 match found (for uniqueness check).
    // If full_scan is true, finds ALL matches.
    ScanResult Scan(const std::vector<uint8_t>& pattern,
                    const ModuleInfo& module,
                    const MemoryReader& reader,
                    bool full_scan = false) const;

    // Scan a specific memory range
    ScanResult ScanRange(const std::vector<uint8_t>& pattern,
                         uintptr_t start, size_t size,
                         const MemoryReader& reader,
                         bool full_scan = false) const;

    // Scan a pre-loaded in-memory buffer (no MemoryReader / no syscalls).
    // buffer_base is the absolute address that buffer_data[0] corresponds
    // to (used to populate match_addresses). Use this for hot-path uniqueness
    // checks where the same module bytes are scanned many times.
    ScanResult ScanBuffer(const std::vector<uint8_t>& pattern,
                          const uint8_t* buffer_data,
                          size_t buffer_size,
                          uintptr_t buffer_base,
                          bool full_scan = false) const;

private:
    // Match pattern against buffer at given offset
    bool MatchAt(const std::vector<uint8_t>& pattern,
                 const uint8_t* buffer, size_t buffer_size,
                 size_t offset) const;

    // Read chunk size for scanning (64KB)
    static constexpr size_t SCAN_CHUNK_SIZE = 64 * 1024;

    // Max matches to store addresses for
    static constexpr size_t MAX_STORED_MATCHES = 16;
};
