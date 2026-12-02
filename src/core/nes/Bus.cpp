#include "Bus.h"
#include "Memory.h"

namespace Nes
{


Bus::Bus(Memory *memory) :
    memory(memory)
{
}


uint8_t Bus::Read(uint16_t address)
{
    return memory->Read(address);
}


void Bus::Write(uint16_t address, uint8_t value)
{
    memory->Write(address, value);
}


}
