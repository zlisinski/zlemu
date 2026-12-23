#include <core/Bytes.h>
#include <core/Logger.h>

#include "Bus.h"
#include "Dma.h"
#include "Ppu.h"


namespace Nes
{


Dma::Dma(Ppu *ppu) :
    ppu(ppu)
{

}


void Dma::RequestOamDma(uint8_t addrHigh)
{
    isOamDmaInProgress = true;
    oamAddr = Bytes::Make16Bit(addrHigh, 0);
    clks = 0;
    LogDma("OAM DMA requested for %04X", oamAddr);
}


void Dma::Run(uint32_t cpuClocks)
{
    if (!isOamDmaInProgress)
        return;

    if (clks == 0)
        LogDma("Start DMA, %d %d", ppu->GetScanline(), ppu->GetDot());

    for (uint32_t i = 0; i < cpuClocks; i++)
    {
        if ((clks & 1) == 0)
        {
            oamData = bus->Read(oamAddr);
            LogDma("Read %02X from %04X", oamData, oamAddr);
        }
        else
        {
            ppu->WriteRegister(0x2004, oamData);
            LogDma("Write %02X to 2004", oamData);

            oamAddr++;

            if ((oamAddr & 0xFF) == 0)
            {
                isOamDmaInProgress = false;
                LogDma("DMA finished");
            }
        }

        clks++;
    }
}


}
