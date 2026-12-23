#ifndef ZLEMU_CORE_NES_CARTRIDGE_H
#define ZLEMU_CORE_NES_CARTRIDGE_H

#include <array>
#include <vector>
#include <core/Zlemu.h>

namespace Nes
{


class Cartridge
{
public:
    bool Load(std::vector<uint8_t> romData);
    void Reset();

    uint8_t ReadPrg(uint16_t address) const;
    uint8_t ReadChr(uint16_t address) const;
    void WritePrg(uint16_t address, uint8_t data);
    void WriteChr(uint16_t address, uint8_t data);

    bool IsLoaded() const {return isLoaded;}
    bool IsHorizontalNametable() const {return horizontalNametable;}

    const std::vector<uint8_t> &GetRom() const {return rom;}

protected:
    constexpr static size_t PRG_BANK_SIZE = 0x4000;
    constexpr static size_t CHR_BANK_SIZE = 0x2000;
    std::vector<uint8_t> rom;
    std::array<uint8_t, PRG_BANK_SIZE * 2> prgRom = {0};
    std::array<uint8_t, CHR_BANK_SIZE> chrRom = {0};

    bool isLoaded = false;

    uint8_t prgBankCount = 0;
    uint8_t chrBankCount = 0;

    bool horizontalNametable = false;
    bool hasBattery = false;
    bool hasTrainer = false;
    bool hasAltNametable = false;

    uint8_t mapper = 0;
};


}

#endif
