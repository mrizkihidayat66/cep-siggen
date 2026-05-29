#include "instruction_decoder.h"
#include "logger.h"

// ─── Constructor ────────────────────────────────────────────────────────────

InstructionDecoder::InstructionDecoder(DecoderMode mode)
    : m_mode(mode), m_decoder{} {
    InitDecoder();
}

// ─── Init Decoder ───────────────────────────────────────────────────────────

void InstructionDecoder::InitDecoder() {
    ZydisMachineMode machine_mode;
    ZydisStackWidth stack_width;

    switch (m_mode) {
        case DecoderMode::X64:
            machine_mode = ZYDIS_MACHINE_MODE_LONG_64;
            stack_width = ZYDIS_STACK_WIDTH_64;
            break;
        case DecoderMode::X86:
        default:
            machine_mode = ZYDIS_MACHINE_MODE_LEGACY_32;
            stack_width = ZYDIS_STACK_WIDTH_32;
            break;
    }

    if (!ZYAN_SUCCESS(ZydisDecoderInit(&m_decoder, machine_mode, stack_width))) {
        Logger::Error("Failed to initialize Zydis decoder");
    }
}

// ─── Decode Single Instruction ──────────────────────────────────────────────

bool InstructionDecoder::Decode(const uint8_t* buffer, size_t buffer_size,
                                 uintptr_t runtime_address, InstructionInfo& out) const {
    if (!buffer || buffer_size == 0) return false;

    ZydisDecodedInstruction instruction;
    ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];

    ZyanStatus status = ZydisDecoderDecodeFull(
        &m_decoder, buffer, buffer_size, &instruction, operands
    );

    if (!ZYAN_SUCCESS(status)) {
        return false;
    }

    out.address = runtime_address;
    out.length = static_cast<uint8_t>(instruction.length);
    out.mnemonic = instruction.mnemonic;
    out.raw = instruction;
    std::memcpy(out.operands, operands, sizeof(operands));
    out.wildcard_ranges.clear();

    return true;
}

// ─── Decode All Instructions ────────────────────────────────────────────────

std::vector<InstructionInfo> InstructionDecoder::DecodeAll(
    const uint8_t* buffer, size_t buffer_size,
    uintptr_t runtime_address, size_t max_count) const {

    std::vector<InstructionInfo> results;
    size_t offset = 0;
    size_t count = 0;

    while (offset < buffer_size) {
        if (max_count > 0 && count >= max_count) break;

        InstructionInfo info;
        if (!Decode(buffer + offset, buffer_size - offset,
                    runtime_address + offset, info)) {
            break;  // Stop on decode failure
        }

        results.push_back(std::move(info));
        offset += info.length;
        ++count;
    }

    return results;
}

// ─── Set Mode ───────────────────────────────────────────────────────────────

void InstructionDecoder::SetMode(DecoderMode mode) {
    m_mode = mode;
    InitDecoder();
}
