// SPDX-License-Identifier: GPL-3.0-only
// Only for the HB Anarchy 720p handoff. No modesetting or VGA BIOS calls.
#include <ntddk.h>
typedef void *PEMULATOR_ACCESS_ENTRY;
typedef void (*PBANKED_SECTION_ROUTINE)(void);
#include <ntddvdeo.h>
#include <video.h>
#define BYTES (5120u * 720)
#define BASE 0x10028000u
#ifdef EMUTRACE
#define TRACE(c) __asm__ volatile("outb %0,$0xe9" ::"a"((UCHAR)(c)))
#else
#define TRACE(c) ((void)0)
#endif
static VIDEO_MODE_INFORMATION mode = {sizeof(VIDEO_MODE_INFORMATION),
                                      0,
                                      1280,
                                      720,
                                      5120,
                                      1,
                                      32,
                                      60,
                                      338,
                                      190,
                                      8,
                                      8,
                                      8,
                                      0xff0000,
                                      0xff00,
                                      0xff,
                                      VIDEO_MODE_COLOR | VIDEO_MODE_GRAPHICS,
                                      1280,
                                      720,
                                      0};
static VP_STATUS NTAPI find(PVOID dev, PVOID ctx, PWSTR args,
                            PVIDEO_PORT_CONFIG_INFO info, PUCHAR again) {
    if (info->SystemIoBusNumber != 0) {
        *again = 0;
        return 55;
    }
    TRACE('F');
    *again = 0;
    info->VdmPhysicalVideoMemoryAddress.QuadPart = 0;
    info->VdmPhysicalVideoMemoryLength = 0;
    return 0;
}
static BOOLEAN NTAPI init(PVOID dev) {
    TRACE('I');
    return TRUE;
}
static BOOLEAN NTAPI io(PVOID dev, PVIDEO_REQUEST_PACKET r) {
    PSTATUS_BLOCK s = r->StatusBlock;
    s->Information = 0;
    s->Status = 0;
#define CHECK_OUT(T)                                                           \
    if (!r->OutputBuffer || r->OutputBufferLength < sizeof(T)) {               \
        s->Status = 122;                                                       \
        break;                                                                 \
    }
#define CHECK_IN(T)                                                            \
    if (!r->InputBuffer || r->InputBufferLength < sizeof(T)) {                 \
        s->Status = 122;                                                       \
        break;                                                                 \
    }
    switch (r->IoControlCode) {
    case IOCTL_VIDEO_QUERY_NUM_AVAIL_MODES: {
        TRACE('N');
        CHECK_OUT(VIDEO_NUM_MODES)
        PVIDEO_NUM_MODES n = r->OutputBuffer;
        n->NumModes = 1;
        n->ModeInformationLength = sizeof(mode);
        s->Information = sizeof(*n);
        break;
    }
    case IOCTL_VIDEO_QUERY_AVAIL_MODES:
    case IOCTL_VIDEO_QUERY_CURRENT_MODE:
        TRACE('Q');
        CHECK_OUT(VIDEO_MODE_INFORMATION)
        *(PVIDEO_MODE_INFORMATION)r->OutputBuffer = mode;
        s->Information = sizeof(mode);
        break;
    case IOCTL_VIDEO_SET_CURRENT_MODE:
        TRACE('S');
        CHECK_IN(VIDEO_MODE)
        if (((PVIDEO_MODE)r->InputBuffer)->RequestedMode & 0x3fffffff)
            s->Status = 87;
        break;
    case IOCTL_VIDEO_MAP_VIDEO_MEMORY: {
        TRACE('M');
        CHECK_IN(VIDEO_MEMORY)
        CHECK_OUT(VIDEO_MEMORY_INFORMATION) PHYSICAL_ADDRESS pa;
        pa.QuadPart = BASE;
        PVOID *slot = dev;
        if (!*slot)
            *slot = MmMapIoSpace(pa, BYTES, MmNonCached);
        PVOID va = *slot;
        s->Status = va ? 0 : 8;
        if (!s->Status) {
            TRACE('V');
            PVIDEO_MEMORY_INFORMATION m = r->OutputBuffer;
            m->FrameBufferBase = m->VideoRamBase = va;
            m->FrameBufferLength = m->VideoRamLength = BYTES;
            s->Information = sizeof(*m);
        }
        break;
    }
    case IOCTL_VIDEO_UNMAP_VIDEO_MEMORY:
        CHECK_IN(VIDEO_MEMORY)
        /* keep the single mapping for the life of the driver */
        break;
    case IOCTL_VIDEO_RESET_DEVICE:
        break;
    default:
        s->Status = 1;
    }
    return TRUE;
}
ULONG NTAPI DriverEntry(PVOID driver, PVOID path) {
    VIDEO_HW_INITIALIZATION_DATA hw = {0};
    TRACE('E');
    // SP4 uses an 80-byte structure. MinGW appends a reserved DWORD.
    C_ASSERT(sizeof(hw) >= 80);
    hw.HwInitDataSize = 80;
    hw.AdapterInterfaceType = PCIBus;
    hw.HwFindAdapter = find;
    hw.HwInitialize = init;
    hw.HwStartIO = io;
    hw.HwDeviceExtensionSize = 16;
    ULONG rc = VideoPortInitialize(driver, path, &hw, NULL);
    TRACE('R');
    for (int j = 28; j >= 0; j -= 4)
        TRACE("0123456789abcdef"[(rc >> j) & 15]);
    return rc;
}
