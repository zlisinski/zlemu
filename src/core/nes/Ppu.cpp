#include <core/Bytes.h>
#include <core/Logger.h>

#include "Ppu.h"

#include "Cartridge.h"
#include "Interrupt.h"


namespace Nes
{

Ppu::Ppu(Cartridge *cartridge, Interrupt *interrupt, DisplayInterface *displayInterface) :
    cartridge(cartridge),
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
            isRendering = false;
            isBeforeFirstVblank = false;

            Bytes::SetBit<7>(regPpuStatus);
            if (Bytes::TestBit<7>(regPpuCtrl))
            {
                interrupt->RequestNmi();
            }
        }
        else if (vPosition == 261)
        {
            vPosition = 0;
            regPpuStatus = 0;
            isRendering = true;
        }
    }
}


uint8_t Ppu::ReadRegister(uint16_t address)
{
    switch (address & 0x07)
    {
        case 0x02: // PPUSTATUS
            dataBusValue = (regPpuStatus & 0xE0) | (dataBusValue & 0x1F);
            Bytes::ClearBit<7>(regPpuStatus);
            writeLatch = false;
            break;

        case 0x04: // OAMDATA
            dataBusValue = oam[regOamAddr];
            // oamAddr is not incremented on reads.
            break;

        case 0x07: // VRAMDATA
            dataBusValue = vram[vramAddr];

            if (vramAddr < NAMETABLE_START_ADDR)
            {
                LogDisplay("Redirecting read to cartridge");
                dataBusValue = cartridge->ReadChr(vramAddr & PATTERNTABLE_SIZE_MASK);
            }
            else if (vramAddr < PALETTE_START_ADDR)
            {
                // TODO: Handle extra nametables on cartridge.
                dataBusValue = vram[vramAddr & VRAM_SIZE_MASK];
                LogDisplay("Read %02X from vram[%04X]", dataBusValue, (vramAddr & VRAM_SIZE_MASK));
            }
            else
            {
                dataBusValue = cram[vramAddr & CRAM_SIZE_MASK];
                LogDisplay("Read %02X from cram[%02X]", dataBusValue, (vramAddr & CRAM_SIZE_MASK));
            }

            vramAddr = (vramAddr + vramAddrInc) & PPU_ADDR_MASK;
            break;

        default:
            break;
    }

    LogDisplay("PPU ReadRegister %04X = %02X", address, dataBusValue);

    return dataBusValue;
}


void Ppu::WriteRegister(uint16_t address, uint8_t value)
{
    LogDisplay("PPU WriteRegister %04X = %02X", address, value);

    dataBusValue = value;

    switch (address & 0x07)
    {
        case 0x00: // PPUCTRL
            if (isBeforeFirstVblank)
            {
                LogDisplay("Ignoring write before first vblank");
                return;
            }

            regPpuCtrl = value;

            nametableBaseAddr = NAMETABLE_START_ADDR | ((value & 0x03) << 10);
            vramAddrInc = Bytes::TestBit<2>(value) ? 32 : 1;
            oamBaseAddr = Bytes::GetBit<3>(value) << 12;
            bgBaseAddr = Bytes::GetBit<4>(value) << 12;
            spriteHeight = 8 + (8 * Bytes::GetBit<5>(value));
            enableVBlankNmi = Bytes::TestBit<7>(value);

            LogDisplay("nametableBaseAddr=%04X vramAddrInc=%d oamBaseAddr=%04X bgBaseAddr=%04X spriteHeight=%d enableVBlankNmi=%d",
                       nametableBaseAddr, vramAddrInc, oamBaseAddr, bgBaseAddr, spriteHeight, enableVBlankNmi);

            // Enabling vblank NMI while in vblank immediately triggers NMI.
            if (Bytes::TestBit<7>(regPpuCtrl) && Bytes::TestBit<7>(regPpuStatus))
            {
                LogDisplay("Immediately requesting vblank NMI");
                interrupt->RequestNmi();
            }

            break;

        case 0x01: // PPUMASK
            if (isBeforeFirstVblank)
            {
                LogDisplay("Ignoring write before first vblank");
                return;
            }

            regPpuMask = value;

            enableGrayscale = Bytes::TestBit<0>(value);
            enableLeftColumnBg = Bytes::TestBit<1>(value);
            enableLeftColumSprites = Bytes::TestBit<2>(value);
            enableBg = Bytes::TestBit<3>(value);
            enableSprites = Bytes::TestBit<4>(value);
            boostRed = Bytes::TestBit<5>(value);
            boostGreen = Bytes::TestBit<6>(value);
            boostBlue = Bytes::TestBit<7>(value);

            LogDisplay("Grayscale=%d LeftColumnBg=%d LeftColumSprites=%d Bg=%d Sprites=%d Red=%d Green=%d Blue=%d",
                       enableGrayscale, enableLeftColumnBg, enableLeftColumSprites, enableBg, enableSprites,
                       boostRed, boostGreen, boostBlue);
            break;

        case 0x02: // PPUSTATUS
            LogDisplay("Ignoring write to PPUSTATUS");
            break;

        case 0x03: // OAMADDR
            regOamAddr = value;
            LogDisplay("regOamAddr=%02X", value);
            break;

        case 0x04: // OAMDATA
            oam[regOamAddr] = value;
            LogDisplay("Wrote %02X to oam[%02X]", value, regOamAddr);
            regOamAddr++;
            break;

        case 0x05: // PPUSCROLL
            if (!writeLatch)
            {
                xScroll = value;
                LogDisplay("xScroll=%d", value);
                writeLatch = true;
            }
            else
            {
                yScroll = value;
                LogDisplay("yScroll=%d", value);
            }
            break;

        case 0x06: // PPUADDR
            if (!writeLatch)
            {
                vramAddr = ((value & 0x3F) << 8) | (vramAddr & 0x00FF);
                LogDisplay("vramAddr=%04X first write", vramAddr);
                writeLatch = true;
            }
            else
            {
                vramAddr = (vramAddr & 0xFF00) | value;
                LogDisplay("vramAddr=%04X second write", vramAddr);
            }
            break;

        case 0x07: // PPUDATA
            if (vramAddr < NAMETABLE_START_ADDR)
            {
                LogDisplay("Redirecting write to cartridge");
                cartridge->WriteChr(vramAddr & PATTERNTABLE_SIZE_MASK, value);
            }
            else if (vramAddr < PALETTE_START_ADDR)
            {
                // TODO: Handle extra nametables on cartridge.
                vram[vramAddr & VRAM_SIZE_MASK] = value;
                LogDisplay("Wrote %02X to vram[%04X]", value, (vramAddr & VRAM_SIZE_MASK));
            }
            else
            {
                cram[vramAddr & CRAM_SIZE_MASK] = value;
                LogDisplay("Wrote %02X to cram[%02X]", value, (vramAddr & CRAM_SIZE_MASK));
            }

            vramAddr = (vramAddr + vramAddrInc) & PPU_ADDR_MASK;
            break;
    }
}


}
