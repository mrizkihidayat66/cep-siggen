#pragma once
// ─── Instruction Decoder ────────────────────────────────────────────────────
// Thin wrapper around Zydis for decoding x86/x64 instructions.

#include <Zydis/Zydis.h>
#include <cstdint>
#include <vector>

// ─── Decoded Instruction Info ───────────────────────────────────────────────

struct InstructionInfo {
    uintptr_t address;                      // Instruction virtual address
    uint8_t length;                         // Instruction length in bytes
    ZydisMnemonic mnemonic;                 // Instruction mnemonic (CALL, JMP, MOV, etc.)
    ZydisDecodedInstruction raw;            // Full Zydis decoded instruction
    ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT]; // Decoded operands

    // Byte ranges that should be wildcarded [offset_from_start, length]
    struct WildcardRange {
        uint8_t offset;     // Offset from instruction start
        uint8_t length;     // Number of bytes to wildcard
    };
    std::vector<WildcardRange> wildcard_ranges;
};

// ─── Decoder Modes ──────────────────────────────────────────────────────────

enum class DecoderMode {
    X86,    // 32-bit mode
    X64     // 64-bit mode
};

// ─── Instruction Decoder Class ──────────────────────────────────────────────

class InstructionDecoder {
public:
    explicit InstructionDecoder(DecoderMode mode = DecoderMode::X86);

    // Decode a single instruction from buffer
    // Returns true on success, fills out InstructionInfo
    bool Decode(const uint8_t* buffer, size_t buffer_size,
                uintptr_t runtime_address, InstructionInfo& out) const;

    // Decode multiple instructions from buffer
    // Stops when buffer is exhausted or max_count reached
    std::vector<InstructionInfo> DecodeAll(const uint8_t* buffer, size_t buffer_size,
                                           uintptr_t runtime_address,
                                           size_t max_count = 0) const;

    // Change decoder mode
    void SetMode(DecoderMode mode);
    DecoderMode GetMode() const { return m_mode; }

private:
    void InitDecoder();

    DecoderMode m_mode;
    ZydisDecoder m_decoder;
};
