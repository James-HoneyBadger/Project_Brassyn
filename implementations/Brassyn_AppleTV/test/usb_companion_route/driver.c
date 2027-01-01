/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone, diagnostic boot-start driver. No bootloader/display modification. */
typedef unsigned U;
extern int hb_usb_companion_route(void);
U __stdcall DriverEntry(void *driver, void *path) {
#ifdef HB_COMPANION_EMULATOR
    __asm__ volatile("outb %%al,$0xe9"::"a"((unsigned char)'J'));
#endif
    int result=hb_usb_companion_route();
#ifdef HB_COMPANION_EMULATOR
    __asm__ volatile("outb %%al,$0xe9"::"a"((unsigned char)(result==1?'R':result==2?'A':'F')));
#endif
    /* Failure to qualify the controller must not block Windows startup. */
    return 0;
}
