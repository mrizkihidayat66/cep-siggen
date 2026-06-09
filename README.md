<p align="center">
  <h1 align="center">CEP-SigGen</h1>
  <p align="center">
    <strong>Cheat Engine Signature Generator Plugin</strong><br>
    Generate unique memory byte-patterns directly from CE's disassembler — one click, seven formats, clipboard-ready.
  </p>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Windows-blue?logo=windows" alt="Windows">
  <img src="https://img.shields.io/badge/arch-x86%20%7C%20x64-green" alt="Architecture">
  <img src="https://img.shields.io/badge/CE-7.4%2B-orange" alt="Cheat Engine 7.4+">
  <img src="https://img.shields.io/badge/C%2B%2B-17-blueviolet?logo=cplusplus" alt="C++17">
  <img src="https://img.shields.io/badge/license-MIT-lightgrey" alt="MIT License">
</p>

---

## Overview

**CEP-SigGen** is a Cheat Engine plugin that generates unique, relocatable memory signatures (byte patterns) from any instruction in the disassembler view. It intelligently wildcards architecture-dependent bytes, verifies uniqueness across the target module, and copies the result to your clipboard in multiple formats simultaneously.

```mermaid
flowchart LR
    A[Right-click instruction] --> B[Decode & Wildcard]
    B --> C[Generate Pattern]
    C --> D{Unique?}
    D -->|Yes| E[Serialize 7 formats]
    D -->|No| F[Expand / Fallback]
    F --> C
    E --> G[Clipboard + Notify]
```

## Features

| Feature | Description |
|---------|-------------|
| **One-click generation** | Right-click → "Generate Signature" or `Ctrl+Alt+S` |
| **Smart wildcarding** | Auto-wildcards CALL/JMP displacements, memory operands, large immediates |
| **Uniqueness scan** | Verifies pattern matches exactly once in the target module |
| **Fallback search** | If target can't be unique, searches backward for a nearby anchor |
| **7 output formats** | All copied to clipboard simultaneously (see below) |
| **Dual architecture** | Builds as `cep-siggen_x86.dll` and `cep-siggen_x64.dll` |
| **Configurable** | INI file for pattern limits, format toggles, notifications |

## Output Formats

When you generate a signature, all enabled formats are copied to clipboard at once.
The single-line entries are **colon-aligned** so values line up in one column
(the multi-line C++ array is the only exception):

```
RVA              : 0x1A2B3
Module+Offset    : game.exe+0x1A2B3
Pattern 1        : E8 ? ? ? ? 8B 45 FC 83 C0 04
Pattern 2        : E8 ?? ?? ?? ?? 8B 45 FC 83 C0 04
Pattern 3        : \xE8\xAE\xAE\xAE\xAE\x8B\x45\xFC\x83\xC0\x04
Mask             : x????xxxxxxx
C++ Array:
constexpr uint8_t sig[] = { 0xE8, 0xAE, 0xAE, 0xAE, 0xAE, 0x8B, 0x45, 0xFC, 0x83, 0xC0, 0x04 };
```

> `0xAE` = wildcard byte in the C++ array format. The colon column width adapts
> to the longest enabled label (`Pattern 2` when all formats are on).

## Output Scenarios

Before generating the format lines, CEP-SigGen runs a uniqueness scan across the
target module and prepends a short status note describing **how trustworthy** the
signature is. The note is written as C/C++ line comments (`//`) so it is safe to
paste directly into source — your compiler ignores it, but you keep the context.

There are three outcomes:

### 1. Unique — clean output

The pattern matches **exactly once** in the module. This is the ideal result, so
no note is added and the output starts straight at the `RVA` line.

```
RVA              : 0x0029CC9D

Module+Offset    : game.exe+0x0029CC9D

Pattern 2        : E8 ?? ?? ?? ?? 8B 45 FC

...
```

### 2. Non-unique — `NOT UNIQUE` marker

If the pattern still matches **more than once** after the generator has expanded
it to the maximum allowed length (and fallback did not produce a unique anchor),
CEP-SigGen emits a best-effort signature and flags it. The note records which
match corresponds to your clicked address (1-based) and the total match count:

```
// cep-siggen: NOT UNIQUE — target = match #2 of 4
// pattern matches multiple locations; use with caution

RVA              : 0x00401000

Module+Offset    : game.exe+0x00401000

Pattern 2        : E8 ?? ?? ?? ??

...
```

> **What to do:** the signature works, but a scanner will land on the first match
> by default. Use the `match #N of M` index to pick the correct hit, or pick a
> nearby instruction with more distinctive bytes and regenerate.

### 3. Fallback anchor — `FALLBACK ANCHOR` marker

When the target instruction itself cannot be made unique, the fallback finder
searches backward for a nearby **anchor** instruction that *is* unique, then
expresses your target as `anchor + offset`. The note shows the anchor's RVA, the
offset back to your target, and the target's own RVA:

```
// cep-siggen: FALLBACK ANCHOR
// pattern @ anchor RVA 0x00001000; target = anchor + 0x1A (RVA 0x0000101A)

RVA              : 0x0000101A

Module+Offset    : game.exe+0x0000101A

Pattern 2        : 55 8B EC

...
```

> **What to do:** scan for the pattern to locate the anchor, then add the printed
> offset (`0x1A` here) to reach your target address.

| Scenario | Marker | Meaning |
|----------|--------|---------|
| Unique | *(none)* | Pattern matches exactly once — safe to use as-is |
| Non-unique | `// cep-siggen: NOT UNIQUE — target = match #N of M` | Multiple matches; target is the N-th. Use with caution |
| Fallback | `// cep-siggen: FALLBACK ANCHOR` | Pattern locates a unique anchor; add the printed offset to reach the target |

## Architecture

```mermaid
graph TD
    subgraph "CE Plugin Interface"
        A[DllMain + Exports] --> B[Plugin Interface]
    end

    subgraph "Core Engine"
        B --> C[Memory Reader]
        B --> D[Instruction Decoder<br><i>Zydis 4.1</i>]
        D --> E[Wildcarding Engine]
        E --> F[Pattern Generator]
        F --> G[Pattern Scanner]
        G --> H[Fallback Finder]
    end

    subgraph "Output Layer"
        F --> I[Signature Serializer]
        I --> J[Clipboard Manager]
        I --> K[Notification]
    end

    subgraph "Support"
        L[Config <i>.ini</i>]
        M[Logger]
    end

    B --> L
    B --> M
```

### Module Responsibilities

```
src/
├── main.cpp                  DllMain + 3 CE plugin exports (GetVersion, Initialize, Disable)
├── plugin_interface.*        CE SDK lifecycle, menu registration, pipeline orchestration
├── memory_reader.*           ReadProcessMemory via CE API, module enumeration, RVA calc
├── instruction_decoder.*     Zydis wrapper — decode single/multiple instructions
├── wildcarding_engine.*      Rules: relative branches, memory disp, large immediates
├── pattern_generator.*       Iterative pattern building with uniqueness expansion
├── pattern_scanner.*         Chunked module scan (64KB blocks), early-exit on 2nd match
├── fallback_finder.*         Backward anchor search (±512 bytes default)
├── signature_serializer.*    7-format output builder
├── clipboard_manager.*       Win32 clipboard (CF_UNICODETEXT)
├── notification.*            CE ShowMessage wrapper (info/error)
├── config.*                  INI parser (GetPrivateProfileIntA)
└── logger.*                  OutputDebugStringA (verbose Debug / minimal Release)
```

## Pipeline Flow

```mermaid
sequenceDiagram
    participant User
    participant CE as Cheat Engine
    participant Plugin as CEP-SigGen
    participant Mem as Memory Reader
    participant Zydis as Decoder
    participant Scan as Scanner

    User->>CE: Right-click → Generate Signature
    CE->>Plugin: OnGenerateSignature(address)
    Plugin->>Mem: ReadBytes(address, max_len)
    Mem-->>Plugin: raw bytes
    Plugin->>Zydis: DecodeAll(bytes)
    Zydis-->>Plugin: InstructionInfo[]
    Plugin->>Plugin: Apply wildcarding rules
    Plugin->>Plugin: Build pattern (min 5 bytes)
    Plugin->>Scan: Scan module for pattern
    Scan-->>Plugin: match_count

    alt match_count == 1
        Plugin->>Plugin: Serialize → 7 formats
        Plugin->>User: Clipboard + notification ✓
    else match_count > 1
        Plugin->>Plugin: Expand pattern (add instructions)
        Plugin->>Scan: Re-scan
    else match_count == 0 after fallback
        Plugin->>User: Error notification ✗
    end
```

## Requirements

| Component | Version |
|-----------|---------|
| Cheat Engine | 7.4+ (Plugin SDK v6) |
| Windows | 10 / 11 |
| Visual Studio | 2022 (MSVC v143) |
| CMake | 3.21+ |

## Installation

1. Download the latest release from [Releases](../../releases)
2. Extract and copy the DLL matching your CE architecture:
   - `x86/cep-siggen_x86.dll` → CE plugins folder (32-bit CE)
   - `x64/cep-siggen_x64.dll` → CE plugins folder (64-bit CE)
3. Optionally place `cep-siggen.ini` next to the DLL for custom settings
4. Restart Cheat Engine — plugin loads automatically

> **CE plugins folder**: typically `C:\Program Files\Cheat Engine\plugins\`

## Configuration

Place `cep-siggen.ini` next to the DLL:

```ini
[General]
max_pattern_length = 128       ; Maximum bytes in a pattern
min_pattern_length = 5         ; Minimum bytes required
fallback_search_distance = 512 ; Backward search range (bytes)

[Output]
rva_hex = 1                    ; Include RVA hex line
module_offset = 1              ; Include module+offset line
pattern_single_qmark = 1       ; Pattern 1: "A1 ? ? ? ? 56 3B 07"
pattern_double_qmark = 1       ; Pattern 2: "A1 ?? ?? ?? ?? 56 3B 07"
pattern_backslash_x = 1        ; Pattern 3: "\xA1\xAE\xAE\xAE\xAE\x56\x3B\x07"
mask = 1                       ; Mask: "x????xxx"
cpp_array = 1                  ; C++ constexpr array

[Notification]
duration_ms = 3000             ; Toast duration in milliseconds
```

## Building from Source

```powershell
# Clone
git clone https://github.com/mrizkihidayat66/cep-siggen.git
cd cep-siggen

# ─── Build x86 ───────────────────────────────────────────────────
cmake -B build/build-win/x86 -A Win32
cmake --build build/build-win/x86 --config Release

# ─── Build x64 ───────────────────────────────────────────────────
cmake -B build/build-win/x64 -A x64
cmake --build build/build-win/x64 --config Release

# ─── Run Tests ────────────────────────────────────────────────────
ctest --test-dir build/build-win/x86 -C Release --output-on-failure
```

### Build Output Structure

```
build/
├── bin/
│   ├── Debug/
│   │   ├── cep-siggen_x86.dll
│   │   └── cep-siggen_x64.dll
│   └── Release/
│       ├── cep-siggen_x86.dll
│       └── cep-siggen_x64.dll
└── build-win/
    ├── x86/   (CMake intermediate: _deps, obj, etc.)
    └── x64/   (CMake intermediate: _deps, obj, etc.)
```

### Dependencies (auto-fetched via CMake FetchContent)

| Library | Version | Purpose |
|---------|---------|---------|
| [Zydis](https://github.com/zyantific/zydis) | 4.1.0 | x86/x64 instruction decoder |
| [Google Test](https://github.com/google/googletest) | 1.14.0 | Unit testing framework |

## CI/CD

GitHub Actions workflow (`.github/workflows/ci.yml`):

- **Automatic**: Runs on push/PR to `main` — builds & tests all 4 matrix combinations
- **Manual trigger**: `workflow_dispatch` with option to create a GitHub Release
- **Release**: Packages both DLLs + config + README into a downloadable zip

To create a release manually:
1. Go to **Actions** → **CI** → **Run workflow**
2. Set `create_release` = `true` and `version` = `v1.x.x`
3. The workflow builds, tests, and publishes a zip to GitHub Releases

## License

MIT
