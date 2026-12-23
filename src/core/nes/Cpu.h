#ifndef ZLEMU_CORE_NES_CPU_H
#define ZLEMU_CORE_NES_CPU_H

#include <core/Zlemu.h>

namespace Nes
{

class Bus;
class Dma;
class Interrupt;
class Timer;
struct OpcodeInfo;


enum EFlagBit
{
    CF = 0,
    ZF = 1,
    IF = 2,
    DF = 3,
    BF = 4,
    XF = 5,
    VF = 6,
    NF = 7
};


struct Registers
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"

    uint8_t a = 0; // Accumulator.
    uint8_t x = 0; // X index.
    uint8_t y = 0; // Y index.
    uint8_t sp = 0xFF; // Stack pointer.
    uint16_t pc = 0; // Program counter.

    union
    {
        uint8_t p = 0;
        struct
        {
            uint8_t c:1; // Carry, bit 0.
            uint8_t z:1; // Zero, bit 1.
            uint8_t i:1; // IRQ Disable, bit 2.
            uint8_t d:1; // Decimal, bit 3.
            uint8_t b:1; // Break, bit 4.
            uint8_t x:1; // Unused, bit 5.
            uint8_t v:1; // Overflow, bit 6.
            uint8_t n:1; // Negative, bit 7.
        } flags;
    };

#pragma GCC diagnostic pop
};


class Cpu
{
public:
    Cpu(Bus *bus, Dma *dma, Interrupt *interrupt, Timer *timer);

    void Reset();
    void Cycle();

protected:
    uint8_t PtrRead8(uint16_t addr);
    uint16_t PtrRead16(uint16_t addr);
    uint16_t PtrRead16WrapPage(uint16_t addr);
    void PtrWrite8(uint16_t addr, uint8_t value);

    uint8_t ReadPC8();
    uint8_t FetchOpcode();

    void ReadImm8();
    void ReadImm16();

    void SetNZFlags(uint8_t value);

    void LoadRegister8(uint8_t &dest, uint8_t src);

    void Push8(uint8_t value);
    void Push16(uint16_t value);
    uint8_t Pop8();
    uint16_t Pop16();
    void Plp();

    void And(uint8_t value);
    void Ora(uint8_t value);
    void Eor(uint8_t value);

    void Adc(uint8_t value);
    void Sbc(uint8_t value);
    void Cmp(uint8_t a, uint8_t b);
    void Dec(uint8_t &src);
    void DecPtr(uint16_t addr);
    void Inc(uint8_t &src);
    void IncPtr(uint16_t addr);
    void Bit(uint8_t value);
    void Asl(uint8_t &src);
    void AslPtr(uint16_t addr);
    void Lsr(uint8_t &src);
    void LsrPtr(uint16_t addr);
    void Rol(uint8_t &src);
    void RolPtr(uint16_t addr);
    void Ror(uint8_t &src);
    void RorPtr(uint16_t addr);

    void Slo(uint16_t addr);
    void Rla(uint16_t addr);
    void Sre(uint16_t addr);
    void Rra(uint16_t addr);
    void Dcp(uint16_t addr);
    void Isc(uint16_t addr);
    void Anc(uint8_t value);
    void Alr(uint8_t value);
    void Arr(uint8_t value);

    void Branch(bool condition, uint16_t addr);
    void Jsr(uint16_t addr);
    void Rts();
    void Brk();
    void Rti();

    void LogState() const;
    void ReadArgsAndLog(uint8_t op);

    void CheckInterrupt();

    void NotYetImplemented(uint8_t opcode) const;

    Registers reg;

    union
    {
        uint8_t operand[2] = {0};
        uint16_t operandWord;
    };
    uint8_t operandCount = 0;
    uint16_t operandAddr = 0;

    uint8_t cycles = 0;
    uint8_t extraCycles = 0;

    Bus *bus = nullptr;
    Dma *dma = nullptr;
    Interrupt *interrupt = nullptr;
    Timer *timer = nullptr;
};

}

#endif
