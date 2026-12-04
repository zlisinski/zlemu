#include "Timer.h"

namespace Nes
{


Timer::Timer(Ppu *ppu) :
    ppu(ppu)
{

}


void Timer::AddCycles(uint32_t cycles)
{
    (void)cycles;
}


}