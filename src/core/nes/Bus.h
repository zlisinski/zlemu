#ifndef ZLEMU_CORE_SNES_BUS_H
#define ZLEMU_CORE_SNES_BUS_H

#include <core/Zlemu.h>


namespace Nes
{

class Memory;

class Bus
{
public:
    Bus(Memory *memory);
    ~Bus() = default;

    uint8_t Read(uint16_t address);
    void Write(uint16_t address, uint8_t value);

protected:
    Memory *memory = nullptr;
};


}

#endif
