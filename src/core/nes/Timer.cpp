#include "Dma.h"
#include "Ppu.h"
#include "Timer.h"

namespace Nes
{


Timer::Timer(Dma *dma, Ppu *ppu) :
    dma(dma),
    ppu(ppu)
{

}


void Timer::AddCycles(uint32_t cycles)
{
    counter += cycles;

    if (dma->IsDmaInProgress())
        dma->Run(cycles);

    // The PPU runs 3 cycles for each CPU cycle.
    ppu->Run(cycles * 12);
}


}
