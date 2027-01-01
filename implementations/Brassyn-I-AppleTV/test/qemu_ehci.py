#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Synthetic controller coexistence test, does not emulate the real HS hub TT.
from qemu_menu import run
if __name__=="__main__":
    run("qemu-system-i386","mach_kernel.ehci-qemu","480","dual")
    run("qemu-system-i386","mach_kernel.ehci-qemu","480","dual-storage")
