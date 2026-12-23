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
    isHorizontalNametable(cartridge->IsHorizontalNametable()),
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
        if (dot < 256 && scanline < 240)
        {
            if (IsRendering())
                DrawBackground(dot, scanline);
        }
        else if (dot == 256)
        {
            if (IsRendering())
            {
                LoadNextSprites();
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
        else if ((dot == 328 || dot == 336) && (scanline < 240 || scanline == 261))
        {
            if (IsRendering())
            {
                FetchNextTile();
                if (dot == 328)
                {
                    bgShiftHigh <<= 8;
                    bgShiftLow <<= 8;
                    paletteShiftHigh <<=8;
                    paletteShiftLow <<= 8;
                }
            }
        }
        else if (dot == 340)
        {
            scanline++;
            // Let dot roll over to 0 on next increment.
            dot = 0xFFFF;
            // Reset mclks counter, but keep remainder.
            mclks -= 341 * 4;

            if (scanline == 240)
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
                regPpuStatus = 0;
            }
            else if (scanline == 262)
            {
                scanline = 0;
            }
        }

        dot++;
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
                uint16_t addr = MapNameTableAddress(vramAddr);
                vramReadBuffer = vram[addr];
                LogDisplay("Read %02X from vram[%04X]", dataBusValue, addr);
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
    LogDisplay("PPU WriteRegister %04X = %02X %d:%d", address, value, scanline, dot);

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
                uint16_t addr = MapNameTableAddress(vramAddr);
                vram[addr] = value;
                LogDisplay("Wrote %02X to vram[%04X]", value, addr);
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

            if (IsRendering())
            {
                IncrementXScroll();
                IncrementYScroll();
            }
            else
                vramAddr = (vramAddr + vramAddrInc) & PPU_ADDR_MASK;
            break;
    }
}


inline uint16_t Ppu::MapNameTableAddress(uint16_t address) const
{
    // Vertical nametables (horizontal mirroring) moves bit 11 down to bit 10.
    return (address & 0x3FF) | ((address >> (1 - isHorizontalNametable)) & 0x400);
}


inline void Ppu::IncrementXScroll()
{
    if ((vramAddr & 0x001F) == 0x1F)
    {
        vramAddr &= ~0x001F;
        vramAddr ^= 0x0400;
    }
    else
        vramAddr++;
}


inline void Ppu::IncrementYScroll()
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


void Ppu::LoadNextSprites()
{
    spriteCount = 0;
    sprites.fill({});

    for (size_t i = 0; i < OAM_SIZE; i += 4)
    {
        uint8_t spriteY = oam[i];

        if (scanline < spriteY || scanline >= spriteY + spriteHeight)
            continue;

        if (spriteCount < 8)
        {
            if (i == 0)
                isSprite0OnLine = true;
            sprites[spriteCount++] = {oam[i], oam[i + 1], oam[i + 2], oam[i + 3]};
        }
        else
        {
            Bytes::SetBit<5>(regPpuStatus);
            break;
        }
    }
}


inline void Ppu::FetchNextTile()
{
    uint16_t tileAddr = 0x2000 | (vramAddr & 0x0FFF);
    uint8_t tile = vram[MapNameTableAddress(tileAddr)];

    uint16_t addr = bgBaseAddr + (tile * 8 * 2);
    uint8_t y = (vramAddr >> 12) & 0x07;
    uint8_t low = cartridge->ReadChr(addr + y);
    uint8_t high = cartridge->ReadChr(addr + y + 8);
    bgShiftHigh |= high;
    bgShiftLow |= low;

    uint16_t attrAddr = 0x23C0 | (vramAddr & 0x0C00) | ((vramAddr >> 4) & 0x38) | ((vramAddr >> 2) & 0x07);
    uint8_t attr = vram[MapNameTableAddress(attrAddr)];
    uint8_t shift = ((vramAddr >> 4) & 0x04) | (vramAddr & 0x02); // Use bit 1 of coarse Y & X scroll.
    if ((attr >> (shift + 1)) & 0x01)
        paletteShiftHigh |= 0xFF;
    if ((attr >> shift) & 0x01)
        paletteShiftLow |= 0xFF;

    IncrementXScroll();
}


inline uint8_t Ppu::GetBgPixelColor() const
{
    uint8_t xShift = (7 - fineScroll) + 8;
    uint8_t highBit = (bgShiftHigh >> xShift) & 0x01;
    uint8_t lowBit = (bgShiftLow >> xShift) & 0x01;

    uint8_t cramIndex = (highBit << 1) | lowBit;
    if (cramIndex != 0)
    {
        uint8_t palHighBit = (paletteShiftHigh >> xShift) & 0x01;
        uint8_t palLowBit = (paletteShiftLow >> xShift) & 0x01;
        cramIndex = (palHighBit << 3) | (palLowBit << 2) | cramIndex;
    }

    return cramIndex;
}


inline uint8_t Ppu::GetSpritePixelColor(uint8_t x, uint8_t y) const
{
    for (int i = 0; i < spriteCount; i++)
    {
        if (x < sprites[i].x || x >= sprites[i].x + 8)
            continue;

        uint8_t xOffset = x - sprites[i].x;
        uint8_t yOffset = y - sprites[i].y - 1;
        uint8_t tileIndex = sprites[i].tile;
        uint8_t attr = sprites[i].attr;
        uint16_t baseAddr = oamBaseAddr;

        // Tall sprites always start on an even tile, and the low bit selects the pattern table.
        if (spriteHeight == 16)
        {
            baseAddr = (tileIndex & 0x01) << 12;
            tileIndex &= 0xFE;
        }

        if (Bytes::TestBit<6>(attr))
            xOffset = 7 - xOffset;
        if (Bytes::TestBit<7>(attr))
            yOffset = (spriteHeight - 1) - yOffset;

        uint16_t addr = baseAddr + (tileIndex * 8 * 2);
        uint8_t low = cartridge->ReadChr(addr + yOffset);
        uint8_t high = cartridge->ReadChr(addr + yOffset + 8);

        uint8_t xShift = 7 - xOffset;
        uint8_t highBit = (high >> xShift) & 0x01;
        uint8_t lowBit = (low >> xShift) & 0x01;

        uint8_t cramIndex = (highBit << 1) | lowBit;
        if (cramIndex != 0)
        {
            // Stuff some extra data in the high bits for use in DrawBackground().
            cramIndex = ((attr & 0x20) << 2) |               // Bit 7, priority
                        ((i == 0 && isSprite0OnLine) << 6) | // Bit 6, sprite0
                        0x10 |                               // Bit 4, select sprite palette
                        ((attr & 0x03) << 2) |               // Bit 2-3
                        cramIndex;                           // Bit 0-1
            return cramIndex;
        }
    }

    return 0;
}


inline void Ppu::DrawBackground(uint8_t x, uint8_t y)
{
    if (((x & 0x07) == 0) && x != 0)
        FetchNextTile();

    uint8_t bgCramIndex = 0;
    uint8_t spriteCramIndex = 0;

    if (enableBg)
        bgCramIndex = GetBgPixelColor();
    if (enableSprites)
        spriteCramIndex = GetSpritePixelColor(x, y);

    if (bgCramIndex != 0 && spriteCramIndex != 0)
    {
        if (Bytes::TestBit<6>(spriteCramIndex) && !Bytes::TestBit<6>(regPpuStatus))
        {
            Bytes::SetBit<6>(regPpuStatus);
            LogDisplay("Sprite 0 hit x=%d y=%d", x, y);
        }

        if (!Bytes::TestBit<7>(spriteCramIndex))
            bgCramIndex = spriteCramIndex;
    }
    else if (bgCramIndex == 0)
        bgCramIndex = spriteCramIndex;

    uint8_t colorIndex = cram[bgCramIndex & 0x1F];

    frameBuffer[(y * 256) + x] = ColorTable[colorIndex];

    bgShiftHigh <<= 1;
    bgShiftLow <<= 1;
    paletteShiftHigh <<= 1;
    paletteShiftLow <<= 1;
}


}
