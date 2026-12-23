#ifndef ZLEMU_CORE_NES_EMULATOR_H
#define ZLEMU_CORE_NES_EMULATOR_H

#include <thread>
#include <vector>

#include <core/AbsEmulator.h>
#include <core/Buttons.h>
#include <core/Region.h>
#include "Cartridge.h"


class DisplayInterface;

namespace Nes
{

class Bus;
class Cpu;
class Dma;
class Input;
class Interrupt;
class Memory;
class Ppu;
class Timer;


class Emulator : public AbsEmulator
{
public:
    Emulator(DisplayInterface *displayInterface);
    ~Emulator() override;

    void SetBios(std::vector<uint8_t> data) override;
    void SetRom(std::vector<uint8_t> data) override;
    void SetRegion(ERegion region) override {this->region = region;}
    bool StartEmulation() override;
    void EndEmulation() override;
    void Reset() override {}
    void Pause(bool pause) override {paused = pause;}
    void ButtonPressed(Buttons::Button button) override;
    void ButtonReleased(Buttons::Button button) override;

protected:
    void ThreadFunc();

    volatile bool paused = false;
    volatile bool quit = false;

    std::thread workThread;

    Cartridge cartridge;

    Bus *bus = nullptr;
    Buttons buttons;
    Cpu *cpu = nullptr;
    Dma *dma = nullptr;
    Input *input = nullptr;
    Interrupt *interrupt = nullptr;
    Memory *memory = nullptr;
    Ppu *ppu = nullptr;
    Timer *timer = nullptr;

    DisplayInterface *displayInterface = nullptr;

    ERegion region = ERegion::AutoDetect;
};


}

#endif
