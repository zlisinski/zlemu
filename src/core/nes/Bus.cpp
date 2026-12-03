#include "Bus.h"
#include "Cartridge.h"
#include "Memory.h"

namespace Nes
{


Bus::Bus(Cartridge *cartridge, Memory *memory) :
    cartridge(cartridge),
    memory(memory)
{
}


uint8_t Bus::Read(uint16_t address)
{
    if (address < 0x2000)
        return memory->Read(address);

    if (address >= 0x8000)
        return cartridge->ReadPrg(address);

    return 0;
}


void Bus::Write(uint16_t address, uint8_t value)
{
    memory->Write(address, value);
}


}
