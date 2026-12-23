#ifndef ZLEMU_CORE_NES_DMA_H
#define ZLEMU_CORE_NES_DMA_H

#include <core/Zlemu.h>

namespace Nes
{

class Bus;
class Ppu;


class Dma
{
public:
    Dma(Ppu *ppu);
    void SetBus(Bus *bus) {this->bus = bus;}

    void RequestOamDma(uint8_t addrHigh);
    bool IsDmaInProgress() const {return isOamDmaInProgress;}

    void Run(uint32_t cpuClocks);

protected:
    bool isOamDmaInProgress = false;
    uint16_t oamAddr = 0;
    uint8_t oamData = 0;

    uint16_t clks = 0;

    Bus *bus = nullptr;
    Ppu *ppu = nullptr;
};


}

#endif
