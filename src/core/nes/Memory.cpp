#include <core/Logger.h>
#include "Memory.h"

namespace Nes
{


Memory::Memory()
{
}


uint8_t Memory::Read(uint16_t addr) const
{
    addr &= RAM_SIZE_MASK;
    LogMemory("Read %02X from %04X", memory[addr], addr);
    return memory[addr];
}


void Memory::Write(uint16_t addr, uint8_t value)
{
    addr &= RAM_SIZE_MASK;
    LogMemory("Write %02X to %04X", value, addr);
    memory[addr] = value;
}


}
