
#include <core/Logger.h>
#include "Bus.h"
#include "Cartridge.h"
#include "Dma.h"
#include "Memory.h"
#include "Ppu.h"

namespace Nes
{


Bus::Bus(Cartridge *cartridge, Dma *dma, Memory *memory, Ppu *ppu) :
    cartridge(cartridge),
    dma(dma),
    memory(memory),
    ppu(ppu)
{
}


uint8_t Bus::Read(uint16_t address)
{
    uint8_t value = 0xFF;

    if (address < 0x2000)
        value = memory->Read(address);
    else if (address < 0x4000)
        value = ppu->ReadRegister(address);
    else if (address >= 0x8000)
        value = cartridge->ReadPrg(address);

    //LogBus("Read %02X from %04X", value, address);
    return value;
}


void Bus::Write(uint16_t address, uint8_t value)
{
    //LogBus("Write %02X to %04X", value, address);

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

    if (address == 0x4014)
    {
        dma->RequestOamDma(value);
        return;
    }

    if (address >= 0x8000)
    {
        cartridge->WritePrg(address, value);
        return;
    }
}


}
