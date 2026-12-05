#ifndef ZLEMU_CORE_NES_PPU_H
#define ZLEMU_CORE_NES_PPU_H

#include <array>

#include <core/Zlemu.h>

class DisplayInterface;

namespace Nes
{

class Interrupt;

class Ppu
{
public:
    Ppu(Interrupt *interrupt, DisplayInterface *displayInterface);

    void Run(uint32_t masterClocks);

    uint8_t ReadRegister(uint16_t address);
    void WriteRegister(uint16_t address, uint8_t value);

protected:
    std::array<uint8_t, 0x800> vram = {};
    std::array<uint8_t, 0x20> cram = {};
    std::array<uint8_t, 0x100> oam = {};
    std::array<uint32_t, 256 * 240> frameBuffer = {};

    uint16_t mclks = 0;

    uint16_t vPosition = 0;
    uint16_t hPosition = 0;
    bool isRendering = false;
    bool isBeforeFirstVblank = true;

    uint8_t regPpuCtrl = 0;   //0x2000
    uint8_t regPpuMask = 0;   //0x2001
    uint8_t regPpuStatus = 0; //0x2002
    uint8_t regOamAddr = 0;   //0x2003
    uint8_t regOamData = 0;   //0x2004
    uint8_t regPpuScroll = 0; //0x2005
    uint8_t regPpuAddr = 0;   //0x2006
    uint8_t regPpuData = 0;   //0x2007
    uint8_t regOamDma = 0;    //0x4014

    // Used for open bus values
    uint8_t dataBusValue = 0x00;

    // PPUCTRL
    uint16_t nametableBaseAddr = 0x2000;
    uint8_t vramAddrInc = 1;
    uint16_t oamBaseAddr = 0x0000;
    uint16_t bgBaseAddr = 0x0000;
    uint8_t spriteHeight = 8;
    bool enableVBlankNmi = false;

    // PPUMASK
    bool enableGrayscale = false;
    bool enableLeftColumnBg = false;
    bool enableLeftColumSprites = false;
    bool enableBg = false;
    bool enableSprites = false;
    bool boostRed = false;
    bool boostGreen = false;
    bool boostBlue = false;

    // PPUSCROLL
    uint8_t xScroll = 0;
    uint8_t yScroll = 0;

    // PPUADDR
    uint16_t vramAddr = 0x0000;

    bool writeLatch = false;

    Interrupt *interrupt = nullptr;
    DisplayInterface *displayInterface = nullptr;
};


}

#endif
