#include "Memory.h"

namespace Nes
{


Memory::Memory()
{
}


uint8_t Memory::Read(uint16_t addr) const
{
    return memory[addr];
}


void Memory::Write(uint16_t addr, uint8_t value)
{
    memory[addr] = value;
}


}
