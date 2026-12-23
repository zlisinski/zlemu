#include <stdexcept>

#include <core/Bytes.h>
#include <core/Logger.h>
#include <core/Utils.h>
#include "Bus.h"
#include "Cpu.h"
#include "CpuOpcodes.h"
#include "Dma.h"
#include "Interrupt.h"
#include "Timer.h"


namespace Nes
{

Cpu::Cpu(Bus *bus, Dma *dma, Interrupt *interrupt, Timer *timer) :
    bus(bus),
    dma(dma),
    interrupt(interrupt),
    timer(timer)
{
    Reset();
}


void Cpu::Reset()
{
    reg = Registers();
    // Start at the reset vector.
    reg.pc = PtrRead16(0xFFFC);
}


inline uint8_t Cpu::PtrRead8(uint16_t addr)
{
    return bus->Read(addr);
}


inline uint16_t Cpu::PtrRead16(uint16_t addr)
{
    uint8_t low = PtrRead8(addr);
    uint8_t high = PtrRead8(addr+1);
    return Bytes::Make16Bit(high, low);
}


inline uint16_t Cpu::PtrRead16WrapPage(uint16_t addr)
{
    uint8_t low = PtrRead8(addr);
    uint8_t high = PtrRead8(Bytes::Make16Bit(Bytes::GetByte<1>(addr), Bytes::GetByte<0>(addr + 1)));
    return Bytes::Make16Bit(high, low);
}


inline void Cpu::PtrWrite8(uint16_t addr, uint8_t value)
{
    bus->Write(addr, value);
}


inline uint8_t Cpu::ReadPC8()
{
    uint8_t byte = bus->Read(reg.pc++);
    return byte;
}


inline uint8_t Cpu::FetchOpcode()
{
    return ReadPC8();
}


inline void Cpu::ReadImm8()
{
    operand[operandCount++] = ReadPC8();
}


inline void Cpu::ReadImm16()
{
    ReadImm8();
    ReadImm8();
}


inline void Cpu::SetNZFlags(uint8_t value)
{
    reg.flags.n = Bytes::TestBit<7>(value);
    reg.flags.z = value == 0;
}


inline void Cpu::LoadRegister8(uint8_t &dest, uint8_t src)
{
    dest = src;
    SetNZFlags(src);
    cycles += extraCycles;
}


inline void Cpu::Push8(uint8_t value)
{
    PtrWrite8(Bytes::Make16Bit(0x01, reg.sp), value);
    reg.sp--;
}


inline void Cpu::Push16(uint16_t value)
{
    Push8(Bytes::GetByte<1>(value));
    Push8(Bytes::GetByte<0>(value));
}


inline uint8_t Cpu::Pop8()
{
    reg.sp++;
    return PtrRead8(Bytes::Make16Bit(0x01, reg.sp));
}


inline uint16_t Cpu::Pop16()
{
    uint8_t low = Pop8();
    uint8_t high = Pop8();
    return Bytes::Make16Bit(high, low);
}


inline void Cpu::Plp()
{
    uint8_t value = Pop8();
    reg.p = (value & ~(0x30)) | (reg.p & 0x30); // Keep x and b flags the same.
}


inline void Cpu::And(uint8_t value)
{
    LoadRegister8(reg.a, reg.a & value);
}


inline void Cpu::Ora(uint8_t value)
{
    LoadRegister8(reg.a, reg.a | value);
}


inline void Cpu::Eor(uint8_t value)
{
    LoadRegister8(reg.a, reg.a ^ value);
}


inline void Cpu::Adc(uint8_t value)
{
    uint16_t result = reg.a + value + reg.flags.c;
    reg.flags.v = (((reg.a ^ result) & ~(reg.a ^ value)) & 0x80) != 0;
    reg.flags.c = result > 0xFF;
    LoadRegister8(reg.a, result & 0xFF); // Sets n and z flags
}


inline void Cpu::Sbc(uint8_t value)
{
    Adc(~value);
}


inline void Cpu::Cmp(uint8_t a, uint8_t b)
{
    uint8_t result = a - b;
    reg.flags.c = a >= b;
    SetNZFlags(result);
    cycles += extraCycles;
}


inline void Cpu::Dec(uint8_t &src)
{
    src--;
    SetNZFlags(src);
}


inline void Cpu::DecPtr(uint16_t addr)
{
    uint8_t value = PtrRead8(addr);
    value--;
    PtrWrite8(addr, value);
    SetNZFlags(value);
}


inline void Cpu::Inc(uint8_t &src)
{
    src++;
    SetNZFlags(src);
}


inline void Cpu::IncPtr(uint16_t addr)
{
    uint8_t value = PtrRead8(addr);
    value++;
    PtrWrite8(addr, value);
    SetNZFlags(value);
}


inline void Cpu::Bit(uint8_t value)
{
    uint8_t result = reg.a & value;

    // N and V flag look at data, not result.
    reg.flags.n = Bytes::TestBit<7>(value);
    reg.flags.v = Bytes::TestBit<6>(value);
    reg.flags.z = result == 0;
}


inline void Cpu::Asl(uint8_t &src)
{
    uint8_t result = src << 1;

    reg.flags.c = src >> 7;
    SetNZFlags(result);
    src = result;
}


inline void Cpu::AslPtr(uint16_t addr)
{
    uint8_t value = PtrRead8(addr);
    uint8_t result = value << 1;

    reg.flags.c = value >> 7;
    SetNZFlags(result);
    PtrWrite8(addr, result);
}


inline void Cpu::Lsr(uint8_t &src)
{
    uint8_t result = src >> 1;

    reg.flags.c = src & 0x01;
    SetNZFlags(result);
    src = result;
}


inline void Cpu::LsrPtr(uint16_t addr)
{
    uint8_t value = PtrRead8(addr);
    uint8_t result = value >> 1;

    reg.flags.c = value & 0x01;
    SetNZFlags(result);
    PtrWrite8(addr, result);
}


inline void Cpu::Rol(uint8_t &src)
{
    uint8_t result = (src << 1) | reg.flags.c;

    reg.flags.c = src >> 7;
    SetNZFlags(result);
    src = result;
}


inline void Cpu::RolPtr(uint16_t addr)
{
    uint8_t value = PtrRead8(addr);
    uint8_t result = (value << 1) | reg.flags.c;

    reg.flags.c = value >> 7;
    SetNZFlags(result);
    PtrWrite8(addr, result);
}


inline void Cpu::Ror(uint8_t &src)
{
    uint8_t result = (src >> 1) | (reg.flags.c << 7);

    reg.flags.c = src & 0x01;
    SetNZFlags(result);
    src = result;
}


inline void Cpu::RorPtr(uint16_t addr)
{
    uint8_t value = PtrRead8(addr);
    uint8_t result = (value >> 1) | (reg.flags.c << 7);

    reg.flags.c = value & 0x01;
    SetNZFlags(result);
    PtrWrite8(addr, result);
}


inline void Cpu::Slo(uint16_t addr)
{
    extraCycles = 0;
    uint8_t value = PtrRead8(addr);
    Asl(value);
    Ora(value);
    PtrWrite8(addr, value);
}


inline void Cpu::Rla(uint16_t addr)
{
    extraCycles = 0;
    uint8_t value = PtrRead8(addr);
    Rol(value);
    And(value);
    PtrWrite8(addr, value);
}


inline void Cpu::Sre(uint16_t addr)
{
    extraCycles = 0;
    uint8_t value = PtrRead8(addr);
    Lsr(value);
    Eor(value);
    PtrWrite8(addr, value);
}


inline void Cpu::Rra(uint16_t addr)
{
    extraCycles = 0;
    uint8_t value = PtrRead8(addr);
    Ror(value);
    Adc(value);
    PtrWrite8(addr, value);
}


inline void Cpu::Dcp(uint16_t addr)
{
    extraCycles = 0;
    uint8_t value = PtrRead8(addr);
    Dec(value);
    Cmp(reg.a, value);
    PtrWrite8(addr, value);
}


inline void Cpu::Isc(uint16_t addr)
{
    extraCycles = 0;
    uint8_t value = PtrRead8(addr);
    Inc(value);
    Sbc(value);
    PtrWrite8(addr, value);
}


inline void Cpu::Anc(uint8_t value)
{
    And(value);
    reg.flags.c = Bytes::TestBit<7>(reg.a);
}


inline void Cpu::Alr(uint8_t value)
{
    uint8_t result = reg.a & value;
    reg.flags.c = Bytes::TestBit<0>(result);
    result >>= 1;
    reg.a = result;
    SetNZFlags(reg.a);
}


inline void Cpu::Arr(uint8_t value)
{
    uint8_t result = reg.a & value;
    result = (result >> 1) | (reg.flags.c << 7);
    reg.flags.c = Bytes::TestBit<6>(result);
    reg.flags.v = reg.flags.c ^ Bytes::TestBit<5>(result);
    reg.a = result;
    SetNZFlags(reg.a);
}


inline void Cpu::Branch(bool condition, uint16_t addr)
{
    if (condition)
    {
        cycles++;
        if (Bytes::GetByte<1>(reg.pc) != Bytes::GetByte<1>(addr))
            cycles++;
        reg.pc = addr;
    }
}


inline void Cpu::Jsr(uint16_t addr)
{
    Push16(reg.pc - 1);
    reg.pc = addr;
}


inline void Cpu::Rts()
{
    reg.pc = Pop16() + 1;
}


inline void Cpu::Brk()
{
    Push16(reg.pc + 1);
    Push8(reg.p | 0x10);
    reg.pc = PtrRead16(0xFFFE);
    reg.flags.i = 1;
}


inline void Cpu::Rti()
{
    Plp();
    reg.pc = Pop16();
}


inline void Cpu::LogState() const
{
    LogCpu("State: a=%02X, x=%02X, y=%02X, pc=%04X, sp=%04X, flags=n:%d v:%d b:%d d:%d i:%d z:%d c:%d\n",
           reg.a, reg.x, reg.y, reg.pc, reg.sp,
           reg.flags.n, reg.flags.v, reg.flags.b, reg.flags.d, reg.flags.i, reg.flags.z, reg.flags.c);
}


inline void Cpu::ReadArgsAndLog(uint8_t opcode)
{
    OpcodeInfo info = OpcodeTable[opcode];
    cycles = info.cycles;

    switch (info.addressMode)
    {
        case OpcodeInfo::AddressMode::Absolute:
            ReadImm16();
            LogCpu(info.formatStr, operand[0], operand[1], operandWord);
            operandAddr = operandWord;
            break;
        case OpcodeInfo::AddressMode::AbsoluteX:
            ReadImm16();
            LogCpu(info.formatStr, operand[0], operand[1], operandWord);
            operandAddr = operandWord + reg.x;
            extraCycles += (Bytes::GetByte<0>(operandAddr) < operand[0]); // if page wraps
            break;
        case OpcodeInfo::AddressMode::AbsoluteY:
            ReadImm16();
            LogCpu(info.formatStr, operand[0], operand[1], operandWord);
            operandAddr = operandWord + reg.y;
            extraCycles += (Bytes::GetByte<0>(operandAddr) < operand[0]); // if page wraps
            break;
        case OpcodeInfo::AddressMode::Acc:
            LogCpu(info.formatStr);
            break;
        case OpcodeInfo::AddressMode::Immediate:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], operand[0]);
            break;
        case OpcodeInfo::AddressMode::Implied:
            LogCpu(info.formatStr);
            break;
        case OpcodeInfo::AddressMode::Indirect:
            ReadImm16();
            LogCpu(info.formatStr, operand[0], operand[1], operandWord);
            operandAddr = PtrRead16WrapPage(operandWord);
            break;
        case OpcodeInfo::AddressMode::IndirectX:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], operand[0]);
            operandAddr = PtrRead16WrapPage((operand[0] + reg.x) & 0xFF);
            break;
        case OpcodeInfo::AddressMode::IndirectY:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], operand[0]);
            operandAddr = PtrRead16WrapPage(operand[0]) + reg.y;
            extraCycles += (Bytes::GetByte<0>(operandAddr) < reg.y); // if page wraps
            break;
        case OpcodeInfo::AddressMode::Relative:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], static_cast<int8_t>(operand[0]));
            operandAddr = reg.pc + static_cast<int8_t>(operand[0]);
            break;
        case OpcodeInfo::AddressMode::ZeroPage:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], operand[0]);
            operandAddr = operand[0];
            break;
        case OpcodeInfo::AddressMode::ZeroPageX:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], operand[0]);
            operandAddr = (operand[0] + reg.x) & 0xFF;
            break;
        case OpcodeInfo::AddressMode::ZeroPageY:
            ReadImm8();
            LogCpu(info.formatStr, operand[0], operand[0]);
            operandAddr = (operand[0] + reg.y) & 0xFF;
            break;
    }

    LogState();
}


void Cpu::CheckInterrupt()
{
    if (interrupt->IsNmi() || (!reg.flags.i && interrupt->IsIrq()))
    {
        LogCpu("Processing %s", interrupt->IsNmi() ? "NMI" : "IRQ");

        const uint32_t vectors[] = {0xFFFE, 0xFFFA}; // IRQ, NMI
        Push16(reg.pc);
        Push8(reg.p);
        reg.flags.i = 1;
        reg.pc = PtrRead16(vectors[interrupt->IsNmi()]);

        if (interrupt->IsNmi())
            interrupt->ClearNmi();
        else if (interrupt->IsIrq())
            interrupt->ClearIrq();
    }
}


void Cpu::Cycle()
{
    operandCount = 0;
    cycles = 0;
    extraCycles = 0;

    if (dma->IsDmaInProgress())
    {
        cycles = 2;
        LogCpu("CPU halted while DMA in progress");
        timer->AddCycles(cycles);
        return;
    }

    CheckInterrupt();

    uint8_t opcode = FetchOpcode();

    ReadArgsAndLog(opcode);

    switch (opcode)
    {
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Load / Store
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0xAA: // TAX
            LoadRegister8(reg.x, reg.a); break;
        case 0x8A: // TXA
            LoadRegister8(reg.a, reg.x); break;
        case 0xA8: // TAY
            LoadRegister8(reg.y, reg.a); break;
        case 0x98: // TYA
            LoadRegister8(reg.a, reg.y); break;
        case 0x9A: // TXS
            reg.sp = reg.x; break;
        case 0xBA: // TSX
            LoadRegister8(reg.x, reg.sp); break;

        case 0xA9: // LDA Immediate
            LoadRegister8(reg.a, operand[0]); break;
        case 0xA1: // LDA Indirect,X
        case 0xA5: // LDA Zero page
        case 0xAD: // LDA Absolute
        case 0xB1: // LDA Indirect,Y
        case 0xB5: // LDA Zero page,X
        case 0xB9: // LDA Absolute,Y
        case 0xBD: // LDA Absolute,X
            LoadRegister8(reg.a, PtrRead8(operandAddr)); break;

        case 0xA2: // LDX Immediate
            LoadRegister8(reg.x, operand[0]); break;
        case 0xA6: // LDX Zero page
        case 0xAE: // LDX Absolute
        case 0xB6: // LDX Zero page,Y
        case 0xBE: // LDX Absolute,Y
            LoadRegister8(reg.x, PtrRead8(operandAddr)); break;

        case 0xA0: // LDY Immediate
            LoadRegister8(reg.y, operand[0]); break;
        case 0xA4: // LDY Zero page
        case 0xAC: // LDY Absolute
        case 0xB4: // LDY Zero page,X
        case 0xBC: // LDY Absolute,X
            LoadRegister8(reg.y, PtrRead8(operandAddr)); break;

        case 0xA3: // LAX Indirect,X (Undocumented)
        case 0xA7: // LAX Zero page (Undocumented)
        case 0xAF: // LAX Absolute (Undocumented)
        case 0xB3: // LAX Indirect,Y (Undocumented)
        case 0xB7: // LAX Zero page,Y (Undocumented)
        case 0xBF: // LAX Absolute,Y (Undocumented)
            LoadRegister8(reg.a, PtrRead8(operandAddr)); reg.x = reg.a; break;

        case 0x81: // STA Indirect,X
        case 0x85: // STA Zero page
        case 0x8D: // STA Absolute
        case 0x91: // STA Indirect,Y
        case 0x95: // STA Zero page,X
        case 0x99: // STA Absolute,Y
        case 0x9D: // STA Absolute,X
            PtrWrite8(operandAddr, reg.a); break;

        case 0x86: // STX Zero page
        case 0x8E: // STX Absolute
        case 0x96: // STX Zero page,Y
            PtrWrite8(operandAddr, reg.x); break;

        case 0x84: // STY Zero page
        case 0x8C: // STY Absolute
        case 0x94: // STY Zero page,X
            PtrWrite8(operandAddr, reg.y); break;

        case 0x83: // SAX Indirect,X (Undocumented)
        case 0x87: // SAX Zero page (Undocumented)
        case 0x8F: // SAX Absolute (Undocumented)
        case 0x97: // SAX Zero page,Y (Undocumented)
            PtrWrite8(operandAddr, reg.a & reg.x); break;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Stack
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0x48: // PHA
            Push8(reg.a); break;
        case 0x08: // PHP
            Push8(reg.p | 0x30); break; // The x and b flag always push set.
        case 0x68: // PLA
            reg.a = Pop8(); SetNZFlags(reg.a); break;
        case 0x28: // PLP
            Plp(); break;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Logic
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0x29: // AND Immediate
            And(operand[0]); break;
        case 0x21: // AND Indirect,X
        case 0x25: // AND Zero Page
        case 0x2D: // AND Absolute
        case 0x31: // AND Indirect,Y
        case 0x35: // AND Zero Page,X
        case 0x39: // AND Absolute,Y
        case 0x3D: // AND Absolute,X
            And(PtrRead8(operandAddr)); break;

        case 0x09: // ORA Immediate
            Ora(operand[0]); break;
        case 0x01: // ORA Indirect,X
        case 0x05: // ORA Zero Page
        case 0x0D: // ORA Absolute
        case 0x11: // ORA Indirect,Y
        case 0x15: // ORA Zero Page,X
        case 0x19: // ORA Absolute,Y
        case 0x1D: // ORA Absolute,X
            Ora(PtrRead8(operandAddr)); break;

        case 0x49: // EOR Immediate
            Eor(operand[0]); break;
        case 0x41: // EOR Indirect,X
        case 0x45: // EOR Zero Page
        case 0x4D: // EOR Absolute
        case 0x51: // EOR Indirect,Y
        case 0x55: // EOR Zero Page,X
        case 0x59: // EOR Absolute,Y
        case 0x5D: // EOR Absolute,X
            Eor(PtrRead8(operandAddr)); break;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Arithmetic
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0x69: // ADC Immediate
            Adc(operand[0]); break;
        case 0x61: // ADC Indirect,X
        case 0x65: // ADC Zero Page
        case 0x6D: // ADC Absolute
        case 0x71: // ADC Indirect,Y
        case 0x75: // ADC Zero Page,X
        case 0x79: // ADC Absolute,Y
        case 0x7D: // ADC Absolute,X
            Adc(PtrRead8(operandAddr)); break;

        case 0xE9: // SBC Immediate
            Sbc(operand[0]); break;
        case 0xE1: // SBC Indirect,X
        case 0xE5: // SBC Zero Page
        case 0xED: // SBC Absolute
        case 0xF1: // SBC Indirect,Y
        case 0xF5: // SBC Zero Page,X
        case 0xF9: // SBC Absolute,Y
        case 0xFD: // SBC Absolute,X
            Sbc(PtrRead8(operandAddr)); break;

        case 0xC9: // CMP Immediate
            Cmp(reg.a, operand[0]); break;
        case 0xC1: // CMP Indirect,X
        case 0xC5: // CMP Zero Page
        case 0xCD: // CMP Absolute
        case 0xD1: // CMP Indirect,Y
        case 0xD5: // CMP Zero Page,X
        case 0xD9: // CMP Absolute,Y
        case 0xDD: // CMP Absolute,X
            Cmp(reg.a, PtrRead8(operandAddr)); break;

        case 0xE0: // CPX Immediate
            Cmp(reg.x, operand[0]); break;
        case 0xE4: // CPX Zero Page
        case 0xEC: // CPX Absolute
            Cmp(reg.x, PtrRead8(operandAddr)); break;

        case 0xC0: // CPY Immediate
            Cmp(reg.y, operand[0]); break;
        case 0xC4: // CPY Zero Page
        case 0xCC: // CPY Absolute
            Cmp(reg.y, PtrRead8(operandAddr)); break;

        case 0xC6: // DEC Zero Page
        case 0xCE: // DEC Absolute
        case 0xD6: // DEC Zero Page,X
        case 0xDE: // DEC Absolute,X
            DecPtr(operandAddr); break;
        case 0xCA: // DEX
            Dec(reg.x); break;
        case 0x88: // DEY
            Dec(reg.y); break;

        case 0xE6: // INC Zero Page
        case 0xEE: // INC Absolute
        case 0xF6: // INC Zero Page,X
        case 0xFE: // INC Absolute,X
            IncPtr(operandAddr); break;
        case 0xE8: // INX
            Inc(reg.x); break;
        case 0xC8: // INY
            Inc(reg.y); break;

        case 0x24: // BIT Zero Page
        case 0x2C: // BIT Absolute
            Bit(PtrRead8(operandAddr)); break;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Shift and Rotate
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0x0A: // ASL Accumulator
            Asl(reg.a); break;
        case 0x06: // ASL Zero Page
        case 0x0E: // ASL Absolute
        case 0x16: // ASL Zero Page,X
        case 0x1E: // ASL Absolute,X
            AslPtr(operandAddr); break;

        case 0x4A: // LSR Accumulator
            Lsr(reg.a); break;
        case 0x46: // LSR Zero Page
        case 0x4E: // LSR Absolute
        case 0x56: // LSR Zero Page,X
        case 0x5E: // LSR Absolute,X
            LsrPtr(operandAddr); break;

        case 0x2A: // ROL Accumulator
            Rol(reg.a); break;
        case 0x26: // ROL Zero Page
        case 0x2E: // ROL Absolute
        case 0x36: // ROL Zero Page,X
        case 0x3E: // ROL Absolute,X
            RolPtr(operandAddr); break;

        case 0x6A: // ROR Accumulator
            Ror(reg.a); break;
        case 0x66: // ROR Zero Page
        case 0x6E: // ROR Absolute
        case 0x76: // ROR Zero Page,X
        case 0x7E: // ROR Absolute,X
            RorPtr(operandAddr); break;

        case 0x03: // SLO Indirect,X (Undocumented)
        case 0x07: // SLO Zero Page (Undocumented)
        case 0x0F: // SLO Absolute (Undocumented)
        case 0x13: // SLO Indirect,Y (Undocumented)
        case 0x17: // SLO Zero Page,X (Undocumented)
        case 0x1B: // SLO Absolute,Y (Undocumented)
        case 0x1F: // SLO Absolute,X (Undocumented)
            Slo(operandAddr); break;

        case 0x23: // RLA Indirect,X (Undocumented)
        case 0x27: // RLA Zero Page (Undocumented)
        case 0x2F: // RLA Absolute (Undocumented)
        case 0x33: // RLA Indirect,Y (Undocumented)
        case 0x37: // RLA Zero Page,X (Undocumented)
        case 0x3B: // RLA Absolute,Y (Undocumented)
        case 0x3F: // RLA Absolute,X (Undocumented)
            Rla(operandAddr); break;

        case 0x43: // SRE Indirect,X (Undocumented)
        case 0x47: // SRE Zero Page (Undocumented)
        case 0x4F: // SRE Absolute (Undocumented)
        case 0x53: // SRE Indirect,Y (Undocumented)
        case 0x57: // SRE Zero Page,X (Undocumented)
        case 0x5B: // SRE Absolute,Y (Undocumented)
        case 0x5F: // SRE Absolute,X (Undocumented)
            Sre(operandAddr); break;

        case 0x63: // RRA Indirect,X (Undocumented)
        case 0x67: // RRA Zero Page (Undocumented)
        case 0x6F: // RRA Absolute (Undocumented)
        case 0x73: // RRA Indirect,Y (Undocumented)
        case 0x77: // RRA Zero Page,X (Undocumented)
        case 0x7B: // RRA Absolute,Y (Undocumented)
        case 0x7F: // RRA Absolute,X (Undocumented)
            Rra(operandAddr); break;

        case 0xC3: // DCP Indirect,X (Undocumented)
        case 0xC7: // DCP Zero Page (Undocumented)
        case 0xCF: // DCP Absolute (Undocumented)
        case 0xD3: // DCP Indirect,Y (Undocumented)
        case 0xD7: // DCP Zero Page,X (Undocumented)
        case 0xDB: // DCP Absolute,Y (Undocumented)
        case 0xDF: // DCP Absolute,X (Undocumented)
            Dcp(operandAddr); break;

        case 0xE3: // ISC Indirect,X (Undocumented)
        case 0xE7: // ISC Zero Page (Undocumented)
        case 0xEF: // ISC Absolute (Undocumented)
        case 0xF3: // ISC Indirect,Y (Undocumented)
        case 0xF7: // ISC Zero Page,X (Undocumented)
        case 0xFB: // ISC Absolute,Y (Undocumented)
        case 0xFF: // ISC Absolute,X (Undocumented)
            Isc(operandAddr); break;

        case 0x0B: // ANC Immediate (Undocumented)
        case 0x2B:
            Anc(operand[0]); break;

        case 0x4B: // ALR Immediate (Undocumented)
            Alr(operand[0]); break;

        case 0x6B: // ARR Immediate (Undocumented)
            Arr(operand[0]); break;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Branching
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0x10: // BPL
            Branch(reg.flags.n == 0, operandAddr); break;
        case 0x30: // BMI
            Branch(reg.flags.n == 1, operandAddr); break;
        case 0x50: // BVC
            Branch(reg.flags.v == 0, operandAddr); break;
        case 0x70: // BVS
            Branch(reg.flags.v == 1, operandAddr); break;
        case 0x90: // BCC
            Branch(reg.flags.c == 0, operandAddr); break;
        case 0xB0: // BCS
            Branch(reg.flags.c == 1, operandAddr); break;
        case 0xD0: // BNE
            Branch(reg.flags.z == 0, operandAddr); break;
        case 0xF0: // BEQ
            Branch(reg.flags.z == 1, operandAddr); break;

        case 0x4C: // JMP Absolute
        case 0x6C: // JMP Indirect
            reg.pc = operandAddr; break;
        case 0x20: // JSR
            Jsr(operandAddr); break;
        case 0x60: // RTS
            Rts(); break;

        case 0x00: // BRK
            Brk(); break;
        case 0x40: // RTI
            Rti(); break;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Misc
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        case 0x18: // CLC
            reg.flags.c = 0; break;
        case 0x38: // SEC
            reg.flags.c = 1; break;
        case 0x58: // CLI
            reg.flags.i = 0; break;
        case 0x78: // SEI
            reg.flags.i = 1; break;
        case 0xB8: // CLV
            reg.flags.v = 0; break;
        case 0xD8: // CLD
            reg.flags.d = 0; break;
        case 0xF8: // SED
            reg.flags.d = 1; break;

        case 0xEA: // NOP
            break;
        // Undocumented NOP
        case 0x04: case 0x0C:
        case 0x14: case 0x1A: case 0x1C:
        case 0x34: case 0x3A: case 0x3C:
        case 0x44:
        case 0x54: case 0x5A: case 0x5C:
        case 0x64:
        case 0x74: case 0x7A: case 0x7C:
        case 0x80: case 0x82: case 0x89:
        case 0xC2:
        case 0xD4: case 0xDA: case 0xDC:
        case 0xE2:
        case 0xF4: case 0xFA: case 0xFC:
            cycles += extraCycles;
            break;

        // STOP
        case 0x02: case 0x12: case 0x22:
        case 0x32: case 0x42: case 0x52:
        case 0x62: case 0x72: case 0x92:
        case 0xB2: case 0xD2: case 0xF2:
            throw std::runtime_error(fmt("Hit STOP opcode %02X at %04X", opcode, reg.pc - 1));

        default:
            NotYetImplemented(opcode);
    }

    timer->AddCycles(cycles);
}


void Cpu::NotYetImplemented(uint8_t opcode) const
{
    throw std::runtime_error(fmt("NYI opcode 0x%02X at 0x%04X", opcode, reg.pc - 1));
}


}