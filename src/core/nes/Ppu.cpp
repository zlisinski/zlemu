#include <core/Bytes.h>
#include <core/DisplayInterface.h>
#include <core/Logger.h>

#include "Ppu.h"

#include "Cartridge.h"
#include "Interrupt.h"


namespace Nes
{

static constexpr uint32_t ColorTable[] = {
    0x00757575, 0x00271B8F, 0x000000AB, 0x0047009F, 0x008F0077, 0x00AB0013, 0x00A70000, 0x007F0B00,
    0x00432F00, 0x00004700, 0x00005100, 0x00003F17, 0x001B3F5F, 0x00000000, 0x00000000, 0x00000000,
    0x00BCBCBC, 0x000073EF, 0x00233BEF, 0x008300F3, 0x00BF00BF, 0x00E7005B, 0x00DB2B00, 0x00CB4F0F,
    0x008B7300, 0x00009700, 0x0000AB00, 0x0000933B, 0x0000838B, 0x00000000, 0x00000000, 0x00000000,
    0x00FFFFFF, 0x003FBFFF, 0x005F97FF, 0x00A78BFD, 0x00F77BFF, 0x00FF77B7, 0x00FF7763, 0x00FF9B3B,
    0x00F3BF3F, 0x0083D313, 0x004FDF4B, 0x0058F898, 0x0000EBDB, 0x00000000, 0x00000000, 0x00000000,
    0x00FFFFFF, 0x00ABE7FF, 0x00C7D7FF, 0x00D7CBFF, 0x00FFC7FF, 0x00FFC7DB, 0x00FFBFB3, 0x00FFDBAB,
    0x00FFE7A3, 0x00E3FFA3, 0x00ABF3BF, 0x00B3FFCF, 0x009FFFF3, 0x00000000, 0x00000000, 0x00000000,
};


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
    int dotDiff = (mclks >> 2) - dot;

    for (int i = 0; i < dotDiff; i++)
    {
        dot++;

        if (dot < 256)
            continue;

        if (dot == 256)
        {
            if (IsRendering())
            {
                if (scanline < 240)
                    DrawScanline(scanline);

                IncrementYScroll();
            }
        }
        else if (dot == 257)
        {
            if (IsRendering())
                vramAddr = (vramAddr & ~0x041F) | (tempVramAddr & 0x041F);
        }
        else if (dot >= 280 && dot <= 304 && scanline == 261)
        {
            if (IsRendering())
                vramAddr = (vramAddr & ~0x7BE0) | (tempVramAddr & 0x7BE0);
        }
        else if (dot == 341)
        {
            scanline++;
            dot = 0;
            // Reset mclks counter, but keep remainder.
            mclks -= 341 * 4;

            if (scanline == 241)
            {
                isRendering = false;
                isBeforeFirstVblank = false;

                Bytes::SetBit<7>(regPpuStatus);
                if (Bytes::TestBit<7>(regPpuCtrl))
                {
                    interrupt->RequestNmi();
                }

                displayInterface->FrameReady(frameBuffer);
            }
            else if (scanline == 261)
            {
                isRendering = true;
            }
            else if (scanline == 262)
            {
                scanline = 0;
                regPpuStatus = 0;
            }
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
                dataBusValue = vramReadBuffer;
                vramReadBuffer = cartridge->ReadChr(vramAddr & PATTERNTABLE_SIZE_MASK);
            }
            else if (vramAddr < PALETTE_START_ADDR)
            {
                // TODO: Handle extra nametables on cartridge.
                dataBusValue = vramReadBuffer;
                vramReadBuffer = vram[vramAddr & VRAM_SIZE_MASK];
                LogDisplay("Read %02X from vram[%04X]", dataBusValue, (vramAddr & VRAM_SIZE_MASK));
            }
            else
            {
                dataBusValue = cram[vramAddr & CRAM_SIZE_MASK];
                LogDisplay("Read %02X from cram[%02X]", dataBusValue, (vramAddr & CRAM_SIZE_MASK));
            }

            if (IsRendering())
            {
                IncrementXScroll();
                IncrementYScroll();
            }
            else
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
            tempVramAddr = (tempVramAddr & 0xF3FF) | ((value & 0x03) << 10);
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
                tempVramAddr = (tempVramAddr & 0xFFE0) | (value >> 3);
                fineScroll = value & 7;
                LogDisplay("xScroll=%d, tempVramAddr=%04X", value, tempVramAddr);
            }
            else
            {
                yScroll = value;
                tempVramAddr = (tempVramAddr & 0x0C1F) | ((value >> 3) << 5) | ((value & 0x07) << 12);
                LogDisplay("yScroll=%d, tempVramAddr=%04X", value, tempVramAddr);
            }
            writeLatch = !writeLatch;
            break;

        case 0x06: // PPUADDR
            if (!writeLatch)
            {
                tempVramAddr = (tempVramAddr & 0x00FF) | ((value & 0x3F) << 8);
                LogDisplay("tempVramAddr=%04X first write", tempVramAddr);
            }
            else
            {
                tempVramAddr = (tempVramAddr & 0xFF00) | value;
                vramAddr = tempVramAddr;
                LogDisplay("tempVramAddr=%04X second write", tempVramAddr);
            }
            writeLatch = !writeLatch;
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
                // Writes to entry 0 in either palette get mirrored.
                if ((vramAddr & 0x0F) == 0)
                {
                    cram[0] = value;
                    cram[0x10] = value;
                }
                else
                    cram[vramAddr & CRAM_SIZE_MASK] = (value & 0x3F);
                LogDisplay("Wrote %02X to cram[%02X]", value, (vramAddr & CRAM_SIZE_MASK));
            }

            vramAddr = (vramAddr + vramAddrInc) & PPU_ADDR_MASK;
            break;
    }
}


void Ppu::IncrementXScroll()
{
    if ((vramAddr & 0x001F) == 0x1F)
    {
        vramAddr &= ~0x001F;
        vramAddr ^= 0x0400;
    }
    else
        vramAddr++;
}


void Ppu::IncrementYScroll()
{
    if ((vramAddr & 0x7000) != 0x7000)
        vramAddr += 0x1000;
    else
    {
        vramAddr &= ~0x7000;
        int y = (vramAddr & 0x03E0) >> 5;
        if (y == 29)
        {
            y = 0;
            vramAddr ^= 0x0800;
        }
        else if (y == 31)
            y = 0;
        else
            y += 1;
        vramAddr = (vramAddr & ~0x03E0) | (y << 5);
    }
}


uint8_t Ppu::GetPixelColor(uint16_t tile, uint8_t x, uint8_t y) const
{
    uint16_t addr = bgBaseAddr + (tile * 8 * 2);
    uint8_t low = cartridge->ReadChr(addr + y);
    uint8_t high = cartridge->ReadChr(addr + y + 8);

    uint8_t xOffset = 7 - x;
    uint8_t bit0 = (low >> xOffset) & 0x01;
    uint8_t bit1 = (high >> xOffset) & 0x01;

    return (bit1 << 1) | bit0;
}


void Ppu::DrawScanline(uint16_t scanline)
{
    for (int i = 0; i < 256; i++)
    {
        uint16_t tileAddr = 0x2000 | (vramAddr & 0x0FFF);
        uint16_t attrAddr = 0x23C0 | (vramAddr & 0x0C00) | ((vramAddr >> 4) & 0x38) | ((vramAddr >> 2) & 0x07);
        uint8_t xOffset = (i + fineScroll) & 0x07;
        uint8_t yOffset = (vramAddr >> 12) & 0x07;

        uint8_t tile = vram[tileAddr & NAMETABLE_SIZE_MASK];
        uint8_t attr = vram[attrAddr & NAMETABLE_SIZE_MASK];

        uint8_t cramIndex = GetPixelColor(tile, xOffset, yOffset);

        // If the low bits are 0, we don't care about the high bits, since it will be the backdrop color.
        if (cramIndex != 0)
        {
            uint8_t shift = ((vramAddr >> 4) & 0x04) | (vramAddr & 0x02);
            uint8_t highBits = ((attr >> shift) & 0x03) << 2;
            cramIndex = highBits | cramIndex;
        }
        uint8_t colorIndex = cram[cramIndex];

        frameBuffer[(scanline * 256) + i] = ColorTable[colorIndex];

        if (xOffset == 7)
            IncrementXScroll();
    }
}


}
