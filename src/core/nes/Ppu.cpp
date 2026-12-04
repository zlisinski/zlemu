#include "Ppu.h"

#include "Interrupt.h"
#include "core/Bytes.h"

namespace Nes
{

Ppu::Ppu(Interrupt *interrupt, DisplayInterface *displayInterface) :
    interrupt(interrupt),
    displayInterface(displayInterface)
{
}


void Ppu::Run(uint32_t masterClocks)
{
    mclks += masterClocks;

    // 4 master clock cycles per dot.
    hPosition = mclks / 4;

    if (hPosition >= 341)
    {
        // Reset mclks counter, but keep remainder.
        mclks -= 341 * 4;
        hPosition = mclks / 4;
        vPosition++;

        if (vPosition == 241)
        {
            Bytes::SetBit<7>(regPpuStatus);
            if (Bytes::TestBit<7>(regPpuCtrl))
            {
                interrupt->RequestNmi();
            }
        }
        else if (vPosition == 261)
        {
            vPosition = 0;
            Bytes::ClearBit<7>(regPpuStatus);
        }
    }
}


uint8_t Ppu::ReadRegister(uint16_t address)
{
    switch (address & 0x07)
    {
        case 0x02:
            openBusValue = (regPpuStatus & 0xE0) | (openBusValue & 0x1F);
            Bytes::ClearBit<7>(regPpuStatus);
            return openBusValue;
        case 0x04:
            // TODO: read OAM
            return 0;
        case 0x07:
            // TODO: read VRAM
            return 0;
        default:
            return openBusValue;
    }
}


void Ppu::WriteRegister(uint16_t address, uint8_t value)
{
    openBusValue = value;

    switch (address & 0x07)
    {
        case 0x00:
            regPpuCtrl = value;

            // Enabling vblank NMI while in vblank immediately triggers NMI.
            if (Bytes::TestBit<7>(regPpuCtrl) && Bytes::TestBit<7>(regPpuStatus))
                interrupt->RequestNmi();
            break;
        case 0x01:
            break;
        case 0x02:
            break;
        case 0x03:
            break;
        case 0x04:
            break;
        case 0x05:
            break;
        case 0x06:
            break;
        case 0x07:
            break;
    }
}


}