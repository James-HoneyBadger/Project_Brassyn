CIRCLEHOME ?= ../circle
NEWLIB ?= ../newlib
OBJS = main.o i386.o fpu.o
LIBS = $(CIRCLEHOME)/addon/fatfs/libfatfs.a $(CIRCLEHOME)/addon/SDCard/libsdcard.a $(CIRCLEHOME)/lib/fs/libfs.a $(CIRCLEHOME)/lib/libcircle.a $(NEWLIB)/build/aarch64-elf/newlib/libm.a $(NEWLIB)/build/aarch64-elf/newlib/libc.a
EXTRAINCLUDE = -I$(CIRCLEHOME)/addon -Iinclude -I$(NEWLIB)/build/aarch64-elf/newlib/targ-include -I$(NEWLIB)/newlib/newlib/libc/include
DEFINE += -DNO_SDHOST  -DI386_ENABLE_FPU -DI386_ENABLE_MMX -DI386_ENABLE_SSE -DI386_ENABLE_SSE2
include $(CIRCLEHOME)/Rules.mk
-include $(DEPS)
