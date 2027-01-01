#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Interactive ATA menu confirmation and actual relocated entry, QEMU only."""
from qemu_handoff import run, ROOT
from payload_fixture import archive,ntatv_fixture

def main():
    k=(ROOT/"build/mellivora-fixture.bin").read_bytes()
    run("qemu-system-i386",k,archive(k),0,"guarded-fixture",internal=True)
    run("qemu-system-i386",ntatv_fixture(),None,3,"ntatv-fixture",internal=True)
    run("qemu-system-i386",ntatv_fixture(),None,3,"digest-bad",internal=True)
if __name__=="__main__":main()
