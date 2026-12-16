#include "Ppu.h"
#include "Timer.h"

namespace Nes
{


Timer::Timer(Ppu *ppu) :
    ppu(ppu)
{

}


void Timer::AddCycles(uint32_t cycles)
{
    counter += cycles;

    // The PPU runs 3 cycles for each CPU cycle.
    ppu->Run(cycles * 12);
}


}