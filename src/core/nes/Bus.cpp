#include "Bus.h"
#include "Cartridge.h"
#include "Memory.h"
#include "Ppu.h"

namespace Nes
{


Bus::Bus(Cartridge *cartridge, Memory *memory, Ppu *ppu) :
    cartridge(cartridge),
    memory(memory),
    ppu(ppu)
{
}


uint8_t Bus::Read(uint16_t address)
{
    if (address < 0x2000)
        return memory->Read(address);

    if (address < 0x4000)
        return ppu->ReadRegister(address);

    if (address >= 0x8000)
        return cartridge->ReadPrg(address);

    return 0;
}


void Bus::Write(uint16_t address, uint8_t value)
{
    if (address < 0x2000)
    {
        memory->Write(address, value);
        return;
    }

    if (address < 0x4000)
    {
        ppu->WriteRegister(address, value);
        return;
    }

    if (address >= 0x8000)
    {
        cartridge->WritePrg(address, value);
        return;
    }
}


}
