CIRCLEHOME ?= ../circle
NEWLIB ?= ../newlib
OBJS = main.o i386.o fpu.o pc.o i8259.o i8254.o ide.o vga.o vgafont.o i8042.o misc.o adlib.o ne2000.o i8257.o sb16.o pcspk.o pci.o
LIBS = $(CIRCLEHOME)/lib/usb/libusb.a $(CIRCLEHOME)/lib/input/libinput.a $(CIRCLEHOME)/addon/fatfs/libfatfs.a $(CIRCLEHOME)/addon/SDCard/libsdcard.a $(CIRCLEHOME)/lib/fs/libfs.a $(CIRCLEHOME)/lib/libcircle.a $(NEWLIB)/build/aarch64-elf/newlib/libm.a $(NEWLIB)/build/aarch64-elf/newlib/libc.a
GC_SECTIONS = 1
C_STANDARD = -std=gnu11
EXTRAINCLUDE = -I$(shell $(CC) -print-file-name=include) -I$(CIRCLEHOME)/addon -Iinclude -I$(NEWLIB)/build/aarch64-elf/newlib/targ-include -I$(NEWLIB)/newlib/newlib/libc/include
DEFINE += -DNO_SDHOST -DI386_ENABLE_FPU -DI386_ENABLE_MMX -DI386_ENABLE_SSE -DI386_ENABLE_SSE2
include $(CIRCLEHOME)/Rules.mk
-include $(DEPS)
