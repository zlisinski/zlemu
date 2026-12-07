#include <core/Bytes.h>
#include <core/Logger.h>

#include "Cartridge.h"


namespace Nes
{


bool Cartridge::Load(std::vector<uint8_t> romData)
{
    isLoaded = false;
    rom = std::move(romData);

    if (rom[0] != 'N' || rom[1] != 'E' || rom[2] != 'S' || rom[3] != 0x1A)
    {
        LogError("File is not in iNES format");
        return false;
    }

    prgBankCount = rom[4];
    chrBankCount = rom[5];

    horizontalNametable = Bytes::TestBit<0>(rom[6]);
    hasBattery = Bytes::TestBit<1>(rom[6]);
    hasTrainer = Bytes::TestBit<2>(rom[6]);
    hasAltNametable = Bytes::TestBit<3>(rom[6]);

    mapper = (rom[7] & 0xF0) | (rom[6] >> 4);

    if (rom.size() < 16 + (hasTrainer * 512) + (prgBankCount * PRG_BANK_SIZE) + (chrBankCount * CHR_BANK_SIZE))
    {
        LogError("File is too small for the amount of banks it should have");
        return false;
    }

    if (mapper != 0)
    {
        LogError("Unsupported mapper %d", mapper);
        return false;
    }

    // No mapper yet. Copy first prg bank.
    size_t offset = 16 + (hasTrainer * 512);
    memcpy(&prgRom[0], &rom[offset], PRG_BANK_SIZE);

    // Copy last prg bank.
    offset += ((prgBankCount - 1) * PRG_BANK_SIZE);
    memcpy(&prgRom[PRG_BANK_SIZE], &rom[offset], PRG_BANK_SIZE);

    // Copy first chr bank.
    offset += PRG_BANK_SIZE;
    memcpy(&chrRom[0], &rom[offset], CHR_BANK_SIZE);

    isLoaded = true;
    return true;
}


void Cartridge::Reset()
{
    rom.clear();
    prgRom = {};
    chrRom = {};
    isLoaded = false;
}


uint8_t Cartridge::ReadPrg(uint16_t address) const
{
    return prgRom[address & 0x7FFF];
}


uint8_t Cartridge::ReadChr(uint16_t address) const
{
    return chrRom[address & 0x1FFF];
}


void Cartridge::WritePrg(uint16_t address, uint8_t data)
{
    (void)address;
    (void)data;
}


void Cartridge::WriteChr(uint16_t address, uint8_t data)
{
    (void)address;
    (void)data;
}


}
