#ifndef ZLEMU_CORE_NES_PPU_H
#define ZLEMU_CORE_NES_PPU_H

#include <array>
#include <string>

#include <core/Zlemu.h>

class DisplayInterface;

namespace Nes
{

class Cartridge;
class Interrupt;

class Ppu
{
public:
    Ppu(Cartridge *cartridge, Interrupt *interrupt, DisplayInterface *displayInterface);

    void Run(uint32_t masterClocks);

    uint8_t ReadRegister(uint16_t address);
    void WriteRegister(uint16_t address, uint8_t value);

    uint16_t GetScanline() const {return scanline;}
    uint16_t GetDot() const {return dot;}

protected:
    bool IsRendering() const {return isRendering && (enableBg || enableSprites);}
    uint16_t MapNameTableAddress(uint16_t address) const;
    void IncrementXScroll();
    void IncrementYScroll();
    void LoadNextSprites();
    void FetchNextTile();
    uint8_t GetBgPixelColor() const;
    uint8_t GetSpritePixelColor(uint8_t x, uint8_t y) const;
    void DrawBackground(uint8_t x, uint8_t y);

    constexpr static size_t PPU_ADDR_MASK = 0x3FFF;

    constexpr static size_t PATTERNTABLE_START_ADDR = 0;
    constexpr static size_t PATTERNTABLE_SIZE = 0x2000;
    constexpr static size_t PATTERNTABLE_SIZE_MASK = 0x1FFF;

    constexpr static size_t NAMETABLE_START_ADDR = 0x2000;
    constexpr static size_t NAMETABLE_SIZE = 0x1000;
    constexpr static size_t NAMETABLE_SIZE_MASK = 0x0FFF;

    constexpr static size_t PALETTE_START_ADDR = 0x3F00;

    constexpr static size_t VRAM_SIZE = 0x0800;
    constexpr static size_t VRAM_SIZE_MASK = 0x07FF;
    constexpr static size_t CRAM_SIZE = 0x20;
    constexpr static size_t CRAM_SIZE_MASK = 0x1F;
    constexpr static size_t OAM_SIZE = 0x100;
    constexpr static size_t OAM_SIZE_MASK = 0xFF;

    std::array<uint8_t, VRAM_SIZE> vram = {};
    std::array<uint8_t, CRAM_SIZE> cram = {};
    std::array<uint8_t, OAM_SIZE> oam = {};
    std::array<uint32_t, 256 * 240> frameBuffer = {};

    uint16_t mclks = 0;

    uint16_t dot = 0;
    uint16_t scanline = 0;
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

    // Internal Registers
    uint16_t vramAddr = 0;     // v
    uint16_t tempVramAddr = 0; // t
    uint8_t fineScroll = 0;    // x
    bool writeLatch = false;   // w
    uint8_t vramReadBuffer = 0;

    uint16_t bgShiftLow = 0;
    uint16_t bgShiftHigh = 0;
    uint16_t paletteShiftLow = 0;
    uint16_t paletteShiftHigh = 0;

    const bool isHorizontalNametable = false;

    struct Sprite
    {
        uint8_t y = 0xFF;
        uint8_t tile = 0xFF;
        uint8_t attr = 0xFF;
        uint8_t x = 0xFF;
    };
    std::array<Sprite, 8> sprites = {};
    uint8_t spriteCount = 0;

    bool isSprite0OnLine = false;

    Cartridge *cartridge = nullptr;
    Interrupt *interrupt = nullptr;
    DisplayInterface *displayInterface = nullptr;
};


}

#endif
