#include "wildcarding_engine.h"
#include "logger.h"

// ─── Analyze Instruction ────────────────────────────────────────────────────

void WildcardingEngine::Analyze(InstructionInfo& info) const {
    info.wildcard_ranges.clear();

    const auto& instr = info.raw;

    // Rule 1: Relative CALL/JMP — wildcard the displacement
    if (IsRelativeBranch(info)) {
        uint8_t offset = 0, size = 0;
        if (GetDisplacementInfo(instr, offset, size) || GetImmediateInfo(instr, offset, size)) {
            if (size >= 2) {
                info.wildcard_ranges.push_back({offset, size});
            }
        }
        return;
    }

    // Rule 2: Memory displacement (MOV/LEA/CMP/etc. with [reg+disp])
    if (HasMemoryDisplacement(info)) {
        uint8_t offset = 0, size = 0;
        if (GetDisplacementInfo(instr, offset, size)) {
            if (size >= 2) {
                info.wildcard_ranges.push_back({offset, size});
            }
        }
    }

    // Rule 3: Large immediate operands (> 2 bytes, likely addresses/offsets)
    if (HasLargeImmediate(info)) {
        uint8_t offset = 0, size = 0;
        if (GetImmediateInfo(instr, offset, size)) {
            if (size > 2) {
                info.wildcard_ranges.push_back({offset, size});
            }
        }
    }
}

// ─── Apply Wildcards to Buffer ──────────────────────────────────────────────

void WildcardingEngine::Apply(uint8_t* buffer, const InstructionInfo& info) const {
    for (const auto& range : info.wildcard_ranges) {
        for (uint8_t i = 0; i < range.length; ++i) {
            if (range.offset + i < info.length) {
                buffer[range.offset + i] = WILDCARD_BYTE;
            }
        }
    }
}

// ─── Is Relative Branch ─────────────────────────────────────────────────────

bool WildcardingEngine::IsRelativeBranch(const InstructionInfo& info) const {
    switch (info.mnemonic) {
        case ZYDIS_MNEMONIC_CALL:
        case ZYDIS_MNEMONIC_JMP:
        // Conditional jumps
        case ZYDIS_MNEMONIC_JB:
        case ZYDIS_MNEMONIC_JBE:
        case ZYDIS_MNEMONIC_JL:
        case ZYDIS_MNEMONIC_JLE:
        case ZYDIS_MNEMONIC_JNB:
        case ZYDIS_MNEMONIC_JNBE:
        case ZYDIS_MNEMONIC_JNL:
        case ZYDIS_MNEMONIC_JNLE:
        case ZYDIS_MNEMONIC_JNO:
        case ZYDIS_MNEMONIC_JNP:
        case ZYDIS_MNEMONIC_JNS:
        case ZYDIS_MNEMONIC_JNZ:
        case ZYDIS_MNEMONIC_JO:
        case ZYDIS_MNEMONIC_JP:
        case ZYDIS_MNEMONIC_JS:
        case ZYDIS_MNEMONIC_JZ:
            break;
        default:
            return false;
    }

    // Check if first operand is relative immediate
    if (info.raw.operand_count > 0) {
        const auto& op = info.operands[0];
        if (op.type == ZYDIS_OPERAND_TYPE_IMMEDIATE && op.imm.is_relative) {
            return true;
        }
    }

    return false;
}

// ─── Has Memory Displacement ────────────────────────────────────────────────

bool WildcardingEngine::HasMemoryDisplacement(const InstructionInfo& info) const {
    for (uint8_t i = 0; i < info.raw.operand_count; ++i) {
        const auto& op = info.operands[i];
        if (op.type == ZYDIS_OPERAND_TYPE_MEMORY) {
            if (op.mem.disp.has_displacement && op.mem.disp.value != 0) {
                return true;
            }
        }
    }
    return false;
}

// ─── Has Large Immediate ────────────────────────────────────────────────────

bool WildcardingEngine::HasLargeImmediate(const InstructionInfo& info) const {
    // Skip if already handled as relative branch
    if (IsRelativeBranch(info)) return false;

    for (uint8_t i = 0; i < info.raw.operand_count; ++i) {
        const auto& op = info.operands[i];
        if (op.type == ZYDIS_OPERAND_TYPE_IMMEDIATE) {
            if (op.size > 16) {  // > 2 bytes (size is in bits)
                return true;
            }
        }
    }
    return false;
}

// ─── Get Displacement Info ──────────────────────────────────────────────────

bool WildcardingEngine::GetDisplacementInfo(const ZydisDecodedInstruction& instr,
                                             uint8_t& offset, uint8_t& size) const {
    if (instr.raw.disp.size == 0) return false;

    offset = static_cast<uint8_t>(instr.raw.disp.offset);
    size = static_cast<uint8_t>(instr.raw.disp.size / 8);  // bits to bytes
    return true;
}

// ─── Get Immediate Info ─────────────────────────────────────────────────────

bool WildcardingEngine::GetImmediateInfo(const ZydisDecodedInstruction& instr,
                                          uint8_t& offset, uint8_t& size) const {
    // Use the first immediate (imm[0])
    if (instr.raw.imm[0].size == 0) return false;

    offset = static_cast<uint8_t>(instr.raw.imm[0].offset);
    size = static_cast<uint8_t>(instr.raw.imm[0].size / 8);  // bits to bytes
    return true;
}
