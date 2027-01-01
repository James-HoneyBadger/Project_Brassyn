# SPDX-License-Identifier: GPL-3.0-only
# Windows 2000 SP4 private framebuffer miniport research; no hardware installer.
CC = i686-w64-mingw32-gcc
FLAGS = -I/usr/i686-w64-mingw32/include/ddk -Os -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -nostdlib -shared -s
LINK = -Wl,--subsystem,native:5.0,--entry,_DriverEntry@8,--image-base,0x10000,--no-insert-timestamp
all: hbfb.sys hbfb-trace.sys
hbfb.sys hbfb-trace.sys: hbfb.c
	$(CC) $(FLAGS) $(LINK) $(if $(filter hbfb-trace.sys,$@),-DEMUTRACE) -o $@ $< -lvideoprt -lntoskrnl -lgcc
.PHONY: all clean
clean:
	rm -f hbfb.sys hbfb-trace.sys
