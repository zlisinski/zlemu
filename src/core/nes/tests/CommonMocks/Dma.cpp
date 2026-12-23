#include <core/Bytes.h>
#include <core/Logger.h>

#include "Dma.h"


namespace Nes
{


Dma::Dma(Ppu *ppu) :
    ppu(ppu)
{

}


void Dma::RequestOamDma(uint8_t addrHigh)
{
    (void)addrHigh;
}


void Dma::Run(uint32_t cpuClocks)
{
    (void)cpuClocks;
}


}
