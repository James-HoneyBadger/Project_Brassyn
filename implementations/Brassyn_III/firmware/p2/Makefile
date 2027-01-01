CIRCLEHOME ?= ../circle
NEWLIB ?= ../newlib
OBJS = main.o i386.o fpu.o
LIBS = $(CIRCLEHOME)/lib/libcircle.a $(NEWLIB)/build/aarch64-elf/newlib/libm.a $(NEWLIB)/build/aarch64-elf/newlib/libc.a
EXTRAINCLUDE = -Iinclude -I$(NEWLIB)/build/aarch64-elf/newlib/targ-include -I$(NEWLIB)/newlib/newlib/libc/include
DEFINE += -DI386_ENABLE_FPU -DI386_ENABLE_MMX -DI386_ENABLE_SSE -DI386_ENABLE_SSE2
include $(CIRCLEHOME)/Rules.mk
-include $(DEPS)
