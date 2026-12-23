#include <fstream>
#include <vector>

#include <core/Logger.h>
#include "Bus.h"
#include "Cpu.h"
#include "Dma.h"
#include "Emulator.h"
#include "Input.h"
#include "Interrupt.h"
#include "Memory.h"
#include "Ppu.h"
#include "Timer.h"


namespace Nes
{


Emulator::Emulator(DisplayInterface *displayInterface) :
    displayInterface(displayInterface)
{
}


Emulator::~Emulator()
{
    Emulator::EndEmulation();
}


void Emulator::SetBios(std::vector<uint8_t> data)
{
    (void)data;
}


void Emulator::SetRom(std::vector<uint8_t> data)
{
    cartridge.Load(std::move(data));
}


bool Emulator::StartEmulation()
{
    if (!cartridge.IsLoaded())
    {
        LogError("No ROM loaded");
        return false;
    }

    EndEmulation();

    memory = new Memory();
    interrupt = new Interrupt();
    ppu = new Ppu(&cartridge, interrupt, displayInterface);
    dma = new Dma(ppu);
    timer = new Timer(dma, ppu);
    bus = new Bus(&cartridge, dma, memory, ppu);
    cpu = new Cpu(bus, dma, interrupt, timer);

    dma->SetBus(bus);

    workThread = std::thread(&Emulator::ThreadFunc, this);

    return true;
}


void Emulator::EndEmulation()
{
    if (workThread.joinable())
    {
        quit = true;
        workThread.join();
    }
}


void Emulator::ButtonPressed(Buttons::Button button)
{
    Buttons oldButtons = buttons;
    buttons.SetButton(button);

    /*if (interrupt && buttons.IsPausePressed() && !oldButtons.IsPausePressed())
    {
        interrupt->RequestNmi();
        return;
    }

    if (input && buttons != oldButtons)
        input->SetButtons(buttons);*/
}


void Emulator::ButtonReleased(Buttons::Button button)
{
    Buttons oldButtons = buttons;
    buttons.ClearButton(button);

    /*if (input && buttons != oldButtons)
        input->SetButtons(buttons);*/
}


void Emulator::ThreadFunc()
{
    quit = false;

    try
    {
        while (!quit)
        {
            if (!paused)
                cpu->Cycle();
            else
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    catch (const std::exception &e)
    {
        LogError(e.what());
    }

    delete bus;
    delete cpu;
    delete dma;
    delete input;
    delete interrupt;
    delete memory;
    delete ppu;
    delete timer;
    bus = nullptr;
    cpu = nullptr;
    dma = nullptr;
    input = nullptr;
    interrupt = nullptr;
    memory = nullptr;
    ppu = nullptr;
    timer = nullptr;
}


}
