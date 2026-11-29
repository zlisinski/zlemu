#ifndef ZLEMU_CORE_NES_CPUOPCODES_H
#define ZLEMU_CORE_NES_CPUOPCODES_H

#include <array>

#include <core/Zlemu.h>


namespace Nes
{


struct OpcodeInfo
{
    const char *formatStr;
    enum class AddressMode : uint8_t
    {
        Absolute,
        AbsoluteX,
        AbsoluteY,
        Acc,
        Immediate,
        Implied,
        Indirect,
        IndirectX,
        IndirectY,
        Relative,
        ZeroPage,
        ZeroPageX,
        ZeroPageY,
    } addressMode;
    uint8_t cycles;
};


inline constexpr std::array<OpcodeInfo, 256> OpcodeTable = {{
    {"00: BRK",                  OpcodeInfo::AddressMode::Implied,   7}, // 00
    {"01 %02X: ORA (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // 01
    {"02: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 02
    {"03 %02X: SLO (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 8}, // 03
    {"04 %02X: NOP %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 04
    {"05 %02X: ORA %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 05
    {"06 %02X: ASL %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 06
    {"07 %02X: SLO %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 07
    {"08: PHP",                  OpcodeInfo::AddressMode::Implied,   3}, // 08
    {"09 %02X: ORA %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 09
    {"0A: ASL A",                OpcodeInfo::AddressMode::Acc,       2}, // 0A
    {"0B %02X: ANC %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 0B
    {"0C %02X %02X: NOP %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 0C
    {"0D %02X %02X: ORA %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 0D
    {"0E %02X %02X: ASL %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 0E
    {"0F %02X %02X: SLO %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 0F
    {"10 %02X: BPL (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // 10
    {"11 %02X: ORA (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // 11
    {"12: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 12
    {"13 %02X: SLO (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 8}, // 13
    {"14 %02X: NOP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 14
    {"15 %02X: ORA %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 15
    {"16 %02X: ASL %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 16
    {"17 %02X: SLO %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 17
    {"18: CLC",                  OpcodeInfo::AddressMode::Implied,   2}, // 18
    {"19 %02X %02X: ORA %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // 19
    {"1A: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // 1A
    {"1B %02X %02X: SLO %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 7}, // 1B
    {"1C %02X %02X: NOP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 1C
    {"1D %02X %02X: ORA %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 1D
    {"1E %02X %02X: ASL %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 1E
    {"1F %02X %02X: SLO %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 1F
    {"20 %02X %02X: JSR %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 20
    {"21 %02X: AND (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // 21
    {"22: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 22
    {"23 %02X: RLA (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 8}, // 23
    {"24 %02X: BIT %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 24
    {"25 %02X: AND %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 25
    {"26 %02X: ROL %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 26
    {"27 %02X: RLA %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 27
    {"28: PLP",                  OpcodeInfo::AddressMode::Implied,   4}, // 28
    {"29 %02X: AND %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 29
    {"2A: ROL A",                OpcodeInfo::AddressMode::Acc,       2}, // 2A
    {"2B %02X: ANC %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 2B
    {"2C %02X %02X: BIT %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 2C
    {"2D %02X %02X: AND %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 2D
    {"2E %02X %02X: ROL %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 2E
    {"2F %02X %02X: RLA %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 2F
    {"30 %02X: BMI (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // 30
    {"31 %02X: AND (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // 31
    {"32: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 32
    {"33 %02X: RLA (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 8}, // 33
    {"34 %02X: NOP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 34
    {"35 %02X: AND %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 35
    {"36 %02X: ROL %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 36
    {"37 %02X: RLA %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 37
    {"38: SEC",                  OpcodeInfo::AddressMode::Implied,   2}, // 38
    {"39 %02X %02X: AND %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // 39
    {"3A: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // 3A
    {"3B %02X %02X: RLA %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 7}, // 3B
    {"3C %02X %02X: NOP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 3C
    {"3D %02X %02X: AND %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 3D
    {"3E %02X %02X: ROL %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 3E
    {"3F %02X %02X: RLA %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 3F
    {"40: RTI",                  OpcodeInfo::AddressMode::Implied,   6}, // 40
    {"41 %02X: EOR (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // 41
    {"42: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 42
    {"43 %02X: SRE (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 8}, // 43
    {"44 %02X: NOP %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 44
    {"45 %02X: EOR %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 45
    {"46 %02X: LSR %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 46
    {"47 %02X: SRE %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 47
    {"48: PHA",                  OpcodeInfo::AddressMode::Implied,   3}, // 48
    {"49 %02X: EOR %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 49
    {"4A: LSR A",                OpcodeInfo::AddressMode::Acc,       2}, // 4A
    {"4B %02X: ALR %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 4B
    {"4C %02X %02X: JMP %04X",   OpcodeInfo::AddressMode::Absolute,  3}, // 4C
    {"4D %02X %02X: EOR %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 4D
    {"4E %02X %02X: LSR %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 4E
    {"4F %02X %02X: SRE %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 4F
    {"50 %02X: BVC (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // 50
    {"51 %02X: EOR (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // 51
    {"52: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 52
    {"53 %02X: SRE (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 8}, // 53
    {"54 %02X: NOP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 54
    {"55 %02X: EOR %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 55
    {"56 %02X: LSR %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 56
    {"57 %02X: SRE %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 57
    {"58: CLI",                  OpcodeInfo::AddressMode::Implied,   2}, // 58
    {"59 %02X %02X: EOR %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // 59
    {"5A: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // 5A
    {"5B %02X %02X: SRE %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 7}, // 5B
    {"5C %02X %02X: NOP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 5C
    {"5D %02X %02X: EOR %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 5D
    {"5E %02X %02X: LSR %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 5E
    {"5F %02X %02X: SRE %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 5F
    {"60: RTS",                  OpcodeInfo::AddressMode::Implied,   6}, // 60
    {"61 %02X: ADC (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // 61
    {"62: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 62
    {"63 %02X: RRA (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 8}, // 63
    {"64 %02X: NOP %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 64
    {"65 %02X: ADC %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 65
    {"66 %02X: ROR %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 66
    {"67 %02X: RRA %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // 67
    {"68: PLA",                  OpcodeInfo::AddressMode::Implied,   4}, // 68
    {"69 %02X: ADC %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 69
    {"6A: ROR A",                OpcodeInfo::AddressMode::Acc,       2}, // 6A
    {"6B %02X: ARR %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 6B
    {"6C %02X %02X: JMP (%04X)", OpcodeInfo::AddressMode::Indirect,  5}, // 6C
    {"6D %02X %02X: ADC %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 6D
    {"6E %02X %02X: ROR %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 6E
    {"6F %02X %02X: RRA %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // 6F
    {"70 %02X: BVS (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // 70
    {"71 %02X: ADC (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // 71
    {"72: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 72
    {"73 %02X: RRA (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 8}, // 73
    {"74 %02X: NOP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 74
    {"75 %02X: ADC %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 75
    {"76 %02X: ROR %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 76
    {"77 %02X: RRA %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // 77
    {"78: SEI",                  OpcodeInfo::AddressMode::Implied,   2}, // 78
    {"79 %02X %02X: ADC %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // 79
    {"7A: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // 7A
    {"7B %02X %02X: RRA %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 7}, // 7B
    {"7C %02X %02X: NOP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 7C
    {"7D %02X %02X: ADC %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // 7D
    {"7E %02X %02X: ROR %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 7E
    {"7F %02X %02X: RRA %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // 7F
    {"80 %02X: NOP %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 80
    {"81 %02X: STA (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // 81
    {"82 %02X: NOP %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 82
    {"83 %02X: SAX (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // 83
    {"84 %02X: STY %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 84
    {"85 %02X: STA %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 85
    {"86 %02X: STX %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 86
    {"87 %02X: SAX %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // 87
    {"88: DEY",                  OpcodeInfo::AddressMode::Implied,   2}, // 88
    {"89 %02X: NOP %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 89
    {"8A: TXA",                  OpcodeInfo::AddressMode::Implied,   2}, // 8A
    {"8B %02X: ANE %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // 8B
    {"8C %02X %02X: STY %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 8C
    {"8D %02X %02X: STA %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 8D
    {"8E %02X %02X: STX %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 8E
    {"8F %02X %02X: SAX %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // 8F
    {"90 %02X: BCC (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // 90
    {"91 %02X: STA (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 6}, // 91
    {"92: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // 92
    {"93 %02X: SHA (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 6}, // 93
    {"94 %02X: STY %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 94
    {"95 %02X: STA %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // 95
    {"96 %02X: STX %02X,Y",      OpcodeInfo::AddressMode::ZeroPageY, 4}, // 96
    {"97 %02X: SAX %02X,Y",      OpcodeInfo::AddressMode::ZeroPageY, 4}, // 97
    {"98: TYA",                  OpcodeInfo::AddressMode::Implied,   2}, // 98
    {"99 %02X %02X: STA %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 5}, // 99
    {"9A: TXS",                  OpcodeInfo::AddressMode::Implied,   2}, // 9A
    {"9B %02X %02X: TAS %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 5}, // 9B
    {"9C %02X %02X: SHY %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 5}, // 9C
    {"9D %02X %02X: STA %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 5}, // 9D
    {"9E %02X %02X: SHX %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 5}, // 9E
    {"9F %02X %02X: SHA %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 5}, // 9F
    {"A0 %02X: LDY %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // A0
    {"A1 %02X: LDA (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // A1
    {"A2 %02X: LDX %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // A2
    {"A3 %02X: LAX (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // A3
    {"A4 %02X: LDY %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // A4
    {"A5 %02X: LDA %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // A5
    {"A6 %02X: LDX %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // A6
    {"A7 %02X: LAX %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // A7
    {"A8: TAY",                  OpcodeInfo::AddressMode::Implied,   2}, // A8
    {"A9 %02X: LDA %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // A9
    {"AA: TAX",                  OpcodeInfo::AddressMode::Implied,   2}, // AA
    {"AB %02X: LXA %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // AB
    {"AC %02X %02X: LDY %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // AC
    {"AD %02X %02X: LDA %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // AD
    {"AE %02X %02X: LDX %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // AE
    {"AF %02X %02X: LAX %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // AF
    {"B0 %02X: BCS (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // B0
    {"B1 %02X: LDA (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // B1
    {"B2: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // B2
    {"B3 %02X: LAX (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // B3
    {"B4 %02X: LDY %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // B4
    {"B5 %02X: LDA %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // B5
    {"B6 %02X: LDX %02X,Y",      OpcodeInfo::AddressMode::ZeroPageY, 4}, // B6
    {"B7 %02X: LAX %02X,Y",      OpcodeInfo::AddressMode::ZeroPageY, 4}, // B7
    {"B8: CLV",                  OpcodeInfo::AddressMode::Implied,   2}, // B8
    {"B9 %02X %02X: LDA %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // B9
    {"BA: TSX",                  OpcodeInfo::AddressMode::Implied,   2}, // BA
    {"BB %02X %02X: LAS %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // BB
    {"BC %02X %02X: LDY %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // BC
    {"BD %02X %02X: LDA %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // BD
    {"BE %02X %02X: LDX %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // BE
    {"BF %02X %02X: LAX %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // BF
    {"C0 %02X: CPY %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // C0
    {"C1 %02X: CMP (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // C1
    {"C2 %02X: NOP %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // C2
    {"C3 %02X: DCP (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 8}, // C3
    {"C4 %02X: CPY %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // C4
    {"C5 %02X: CMP %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // C5
    {"C6 %02X: DEC %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // C6
    {"C7 %02X: DCP %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // C7
    {"C8: INY",                  OpcodeInfo::AddressMode::Implied,   2}, // C8
    {"C9 %02X: CMP %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // C9
    {"CA: DEX",                  OpcodeInfo::AddressMode::Implied,   2}, // CA
    {"CB %02X: SBX %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // CB
    {"CC %02X %02X: CPY %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // CC
    {"CD %02X %02X: CMP %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // CD
    {"CE %02X %02X: DEC %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // CE
    {"CF %02X %02X: DCP %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // CF
    {"D0 %02X: BNE (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // D0
    {"D1 %02X: CMP (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // D1
    {"D2: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // D2
    {"D3 %02X: DCP (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 8}, // D3
    {"D4 %02X: NOP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // D4
    {"D5 %02X: CMP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // D5
    {"D6 %02X: DEC %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // D6
    {"D7 %02X: DCP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // D7
    {"D8: CLD",                  OpcodeInfo::AddressMode::Implied,   2}, // D8
    {"D9 %02X %02X: CMP %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // D9
    {"DA: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // DA
    {"DB %02X %02X: DCP %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 7}, // DB
    {"DC %02X %02X: NOP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // DC
    {"DD %02X %02X: CMP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // DD
    {"DE %02X %02X: DEC %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // DE
    {"DF %02X %02X: DCP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // DF
    {"E0 %02X: CPX %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // E0
    {"E1 %02X: SBC (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 6}, // E1
    {"E2 %02X: NOP %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // E2
    {"E3 %02X: ISB (%02X,X)",    OpcodeInfo::AddressMode::IndirectX, 8}, // E3
    {"E4 %02X: CPX %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // E4
    {"E5 %02X: SBC %02X",        OpcodeInfo::AddressMode::ZeroPage,  3}, // E5
    {"E6 %02X: INC %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // E6
    {"E7 %02X: ISB %02X",        OpcodeInfo::AddressMode::ZeroPage,  5}, // E7
    {"E8: INX",                  OpcodeInfo::AddressMode::Implied,   2}, // E8
    {"E9 %02X: SBC %02X",        OpcodeInfo::AddressMode::Immediate, 2}, // E9
    {"EA: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // EA
    {"EB %02X: USBC %02X",       OpcodeInfo::AddressMode::Immediate, 2}, // EB
    {"EC %02X %02X: CPX %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // EC
    {"ED %02X %02X: SBC %04X",   OpcodeInfo::AddressMode::Absolute,  4}, // ED
    {"EE %02X %02X: INC %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // EE
    {"EF %02X %02X: ISB %04X",   OpcodeInfo::AddressMode::Absolute,  6}, // EF
    {"F0 %02X: BEQ (%d)",        OpcodeInfo::AddressMode::Relative,  2}, // F0
    {"F1 %02X: SBC (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 5}, // F1
    {"F2: JAM",                  OpcodeInfo::AddressMode::Implied,   0}, // F2
    {"F3 %02X: ISB (%02X),Y",    OpcodeInfo::AddressMode::IndirectY, 8}, // F3
    {"F4 %02X: NOP %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // F4
    {"F5 %02X: SBC %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 4}, // F5
    {"F6 %02X: INC %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // F6
    {"F7 %02X: ISB %02X,X",      OpcodeInfo::AddressMode::ZeroPageX, 6}, // F7
    {"F8: SED",                  OpcodeInfo::AddressMode::Implied,   2}, // F8
    {"F9 %02X %02X: SBC %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 4}, // F9
    {"FA: NOP",                  OpcodeInfo::AddressMode::Implied,   2}, // FA
    {"FB %02X %02X: ISB %04X.Y", OpcodeInfo::AddressMode::AbsoluteY, 7}, // FB
    {"FC %02X %02X: NOP %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // FC
    {"FD %02X %02X: SBC %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 4}, // FD
    {"FE %02X %02X: INC %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // FE
    {"FF %02X %02X: ISB %04X.X", OpcodeInfo::AddressMode::AbsoluteX, 7}, // FF
}};

};

#endif
