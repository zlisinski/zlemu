#ifndef ZLEMU_CORE_NES_MEMORY_H
#define ZLEMU_CORE_NES_MEMORY_H

#include <array>

#include <core/Zlemu.h>


namespace Nes
{


class Memory
{
public:
    Memory();
    ~Memory() = default;

    uint8_t Read(uint16_t addr) const;
    void Write(uint16_t addr, uint8_t value);

    void ClearMemory()
    {
        memory.fill(0);
    }

protected:
    std::array<uint8_t, 0x10000> memory = {0};
};


}

#endif