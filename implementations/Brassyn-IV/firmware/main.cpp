// SPDX-License-Identifier: GPL-3.0-or-later
// Brassyn III: standalone ARM64 hardware probe; no x86 guest yet.
#include <circle/actled.h>
#include <circle/koptions.h>
#include <circle/devicenameservice.h>
#include <circle/screen.h>
#include <circle/serial.h>
#include <circle/memory.h>
#include <circle/startup.h>
#include <circle/util.h>

static void report(CScreenDevice &screen, CSerialDevice &serial,
                   bool display, bool uart, const char *message)
{
    if (display) screen.Write(message, strlen(message));
    if (uart) serial.Write(message, strlen(message));
}

int main()
{
    CActLED led;
    CKernelOptions options;
    CDeviceNameService devices;
    CScreenDevice screen(options.GetWidth(), options.GetHeight());
    CSerialDevice serial;
    const bool uart = serial.Initialize(115200);
    if (uart) serial.Write("BRASSYN III: ARM64 entry\n", 24);
    const bool display = screen.Initialize();
    report(screen, serial, display, uart,
        "\nBRASSYN III - HONEY BADGER NT LAB\n"
        "Phase 0: Raspberry Pi Zero 2 W hardware probe\n"
        "No Windows guest or x86 emulator loaded.\n");
    report(screen, serial, display, uart,
        display ? "HDMI framebuffer: initialized\n" : "HDMI framebuffer: FAILED\n");
    constexpr size_t bytes=128ul*1024*1024;
    constexpr size_t stride=4096;
    auto *ram=static_cast<volatile unsigned *>(CMemorySystem::HeapAllocate(bytes,HEAP_LOW));
    bool ok=ram!=nullptr;
    if (ok) {
        for (size_t i=0;i<bytes/sizeof(unsigned);i+=stride/sizeof(unsigned))
            ram[i]=0xB3A55EEDu ^ static_cast<unsigned>(i);
        for (size_t i=0;i<bytes/sizeof(unsigned);i+=stride/sizeof(unsigned))
            if (ram[i]!=(0xB3A55EEDu ^ static_cast<unsigned>(i))) { ok=false; break; }
        CMemorySystem::HeapFree(const_cast<unsigned *>(ram));
    }
    report(screen, serial, display, uart, ok ?
        "128 MiB guest backing: sampled page readback PASS\n" :
        "128 MiB guest backing: FAIL\n");
    report(screen, serial, display, uart, (display && ok) ?
        "P0 DISPLAY/RAM PROBE PASS (USB/SD/NT pending)\n" :
        "P0 PROBE FAILED\n");
    led.Blink(ok && display ? 5 : 2);
    halt();
    return EXIT_HALT;
}
