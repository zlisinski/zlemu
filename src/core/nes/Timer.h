#ifndef ZLEMU_CORE_NES_TIMER_H
#define ZLEMU_CORE_NES_TIMER_H

#include <core/Zlemu.h>


namespace Nes
{

class Dma;
class Ppu;

class Timer
{
public:
    Timer(Dma *dma, Ppu *ppu);

    void AddCycles(uint32_t cycles);

protected:
    uint64_t counter = 0;

    Dma *dma = nullptr;
    Ppu *ppu  = nullptr;
};


}

#endif
