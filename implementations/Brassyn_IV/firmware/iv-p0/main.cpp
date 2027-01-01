// SPDX-License-Identifier: GPL-3.0-or-later
// Brassyn IV: first standalone Raspberry Pi 5 ARM64 hardware qualification.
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

static bool probe(size_t bytes, int heap)
{
    constexpr size_t step = 4096 / sizeof(unsigned);
    const size_t count = bytes / sizeof(unsigned);
    auto *ram = static_cast<volatile unsigned *>(CMemorySystem::HeapAllocate(bytes, heap));
    if (!ram) return false;
    bool ok = true;
    for (size_t i = 0; i < count; i += step)
        ram[i] = 0xB4A55EEDu ^ static_cast<unsigned>(i);
    for (size_t i = 0; i < count; i += step)
        if (ram[i] != (0xB4A55EEDu ^ static_cast<unsigned>(i))) { ok = false; break; }
    CMemorySystem::HeapFree(const_cast<unsigned *>(ram));
    return ok;
}

int main()
{
    CActLED led;
    CKernelOptions options;
    CDeviceNameService devices;
    CScreenDevice screen(options.GetWidth(), options.GetHeight());
    CSerialDevice serial;
    const bool uart = serial.Initialize(115200);
    const bool display = screen.Initialize();
    report(screen, serial, display, uart,
        "\nBRASSYN IV - PI 5 ARM64 HARDWARE PROBE\n"
        "P0: bare metal, no guest or emulator loaded.\n");
    report(screen, serial, display, uart, display ? "HDMI framebuffer: PASS\n" : "HDMI framebuffer: FAIL\n");
    const bool low = probe(128ul * 1024 * 1024, HEAP_LOW);
    report(screen, serial, display, uart, low ? "128 MiB low heap: sampled page PASS\n" : "128 MiB low heap: FAIL\n");
    const bool high = probe(512ul * 1024 * 1024, HEAP_HIGH);
    report(screen, serial, display, uart, high ? "512 MiB high heap: sampled page PASS\n" : "512 MiB high heap: FAIL\n");
    const bool ok = display && low && high;
    report(screen, serial, display, uart, ok ? "IV P0 DISPLAY/RAM PASS (USB/SD/NT pending)\n" :
        "IV P0 PROBE INCOMPLETE\n");
    led.Blink(ok ? 5 : 2);
    halt();
    return EXIT_HALT;
}
