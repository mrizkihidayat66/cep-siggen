#include "pattern_scanner.h"
#include "logger.h"

#include <algorithm>

// ─── Scan Module ────────────────────────────────────────────────────────────

ScanResult PatternScanner::Scan(const std::vector<uint8_t>& pattern,
                                 const ModuleInfo& module,
                                 const MemoryReader& reader,
                                 bool full_scan) const {
    return ScanRange(pattern, module.base, module.size, reader, full_scan);
}

// ─── Scan Range ─────────────────────────────────────────────────────────────

ScanResult PatternScanner::ScanRange(const std::vector<uint8_t>& pattern,
                                      uintptr_t start, size_t size,
                                      const MemoryReader& reader,
                                      bool full_scan) const {
    ScanResult result;

    if (pattern.empty() || size == 0) return result;

    // Scan in chunks to avoid huge allocations
    size_t pattern_len = pattern.size();
    size_t overlap = pattern_len - 1;  // Overlap to catch patterns spanning chunks

    uintptr_t current = start;
    uintptr_t end = start + size;

    while (current < end) {
        size_t read_size = std::min<size_t>(SCAN_CHUNK_SIZE + overlap, end - current);
        auto buffer = reader.ReadBytes(current, read_size);

        if (buffer.empty()) {
            // Skip unreadable region
            current += SCAN_CHUNK_SIZE;
            continue;
        }

        // Search within this chunk
        for (size_t i = 0; i + pattern_len <= buffer.size(); ++i) {
            if (MatchAt(pattern, buffer.data(), buffer.size(), i)) {
                uintptr_t match_addr = current + i;
                result.match_count++;

                if (full_scan || result.match_addresses.size() < MAX_STORED_MATCHES) {
                    result.match_addresses.push_back(match_addr);
                }

                // Early exit for uniqueness check
                if (!full_scan && result.match_count > 1) {
                    result.is_unique = false;
                    return result;
                }
            }
        }

        // Advance by chunk size (not chunk + overlap)
        current += SCAN_CHUNK_SIZE;
    }

    result.is_unique = (result.match_count == 1);
    return result;
}

// ─── Match At Offset ────────────────────────────────────────────────────────

bool PatternScanner::MatchAt(const std::vector<uint8_t>& pattern,
                              const uint8_t* buffer, size_t buffer_size,
                              size_t offset) const {
    if (offset + pattern.size() > buffer_size) return false;

    for (size_t i = 0; i < pattern.size(); ++i) {
        if (pattern[i] == SCANNER_WILDCARD) continue;  // Wildcard matches anything
        if (pattern[i] != buffer[offset + i]) return false;
    }

    return true;
}

// ─── Scan In-Memory Buffer ──────────────────────────────────────────────────
// No syscalls / no MemoryReader. Used for repeated uniqueness checks during
// incremental pattern expansion: caller pre-loads the entire module once,
// then calls ScanBuffer many times against the cached bytes.

ScanResult PatternScanner::ScanBuffer(const std::vector<uint8_t>& pattern,
                                       const uint8_t* buffer_data,
                                       size_t buffer_size,
                                       uintptr_t buffer_base,
                                       bool full_scan) const {
    ScanResult result;

    if (pattern.empty() || buffer_size == 0 || buffer_data == nullptr) {
        return result;
    }

    const size_t pattern_len = pattern.size();
    if (pattern_len > buffer_size) return result;

    const size_t last_offset = buffer_size - pattern_len;
    for (size_t i = 0; i <= last_offset; ++i) {
        if (MatchAt(pattern, buffer_data, buffer_size, i)) {
            result.match_count++;

            if (full_scan || result.match_addresses.size() < MAX_STORED_MATCHES) {
                result.match_addresses.push_back(buffer_base + i);
            }

            // Early exit for uniqueness check
            if (!full_scan && result.match_count > 1) {
                result.is_unique = false;
                return result;
            }
        }
    }

    result.is_unique = (result.match_count == 1);
    return result;
}
