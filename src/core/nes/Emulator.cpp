#include <fstream>
#include <vector>

#include <core/Logger.h>
#include "Bus.h"
#include "Cpu.h"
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
    bios = std::move(data);
}


void Emulator::SetRom(std::vector<uint8_t> data)
{
    //cartridge.Load(std::move(data));
}


bool Emulator::StartEmulation()
{
    /*if (!cartridge.IsLoaded())
    {
        LogError("No ROM loaded");
        return false;
    }

    EndEmulation();

    interrupt = new Interrupt();
    ppu = new Ppu(interrupt, displayInterface);
    input = new Input(ppu);
    memory = new Memory();
    bus = new Bus(input, memory, ppu);
    timer = new Timer(ppu);
    cpu = new Cpu(bus, memory, timer, interrupt);

    if (!bios.empty())
        memory->SetBios(bios);
    memory->SetRom(cartridge.GetRom());
    memory->Reset();

    workThread = std::thread(&Emulator::ThreadFunc, this);*/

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
    delete input;
    delete interrupt;
    delete memory;
    delete ppu;
    delete timer;
    bus = nullptr;
    cpu = nullptr;
    input = nullptr;
    interrupt = nullptr;
    memory = nullptr;
    ppu = nullptr;
    timer = nullptr;
}


}
