#pragma once
// ─── Wildcarding Engine ─────────────────────────────────────────────────────
// Determines which bytes of an instruction should be wildcarded (0xAE).
// Rules based on instruction semantics: CALL/JMP displacements, MOV/LEA
// memory operands, etc.

#include "instruction_decoder.h"
#include <cstdint>
#include <vector>

// ─── Wildcard Byte Constant ─────────────────────────────────────────────────

constexpr uint8_t WILDCARD_BYTE = 0xAE;

// ─── Wildcarding Engine ─────────────────────────────────────────────────────

class WildcardingEngine {
public:
    WildcardingEngine() = default;

    // Analyze an instruction and determine which byte ranges to wildcard.
    // Populates info.wildcard_ranges.
    void Analyze(InstructionInfo& info) const;

    // Apply wildcarding to a byte buffer based on instruction analysis.
    // buffer points to the instruction bytes, length = info.length.
    // Bytes that should be wildcarded are set to WILDCARD_BYTE (0xAE).
    void Apply(uint8_t* buffer, const InstructionInfo& info) const;

private:
    // Check if instruction is a relative CALL (E8) or JMP (E9, 0F 8x)
    bool IsRelativeBranch(const InstructionInfo& info) const;

    // Check if instruction has memory displacement operand
    bool HasMemoryDisplacement(const InstructionInfo& info) const;

    // Check if instruction has immediate operand > 2 bytes
    bool HasLargeImmediate(const InstructionInfo& info) const;

    // Get displacement offset and size within instruction encoding
    bool GetDisplacementInfo(const ZydisDecodedInstruction& instr,
                             uint8_t& offset, uint8_t& size) const;

    // Get immediate offset and size within instruction encoding
    bool GetImmediateInfo(const ZydisDecodedInstruction& instr,
                          uint8_t& offset, uint8_t& size) const;
};
