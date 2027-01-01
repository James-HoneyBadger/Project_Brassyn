# SPDX-License-Identifier: GPL-3.0-only
CC = gcc
CXX = g++
LD = ld
HOST_CXX ?= c++
HOST_CC ?= cc
PYTHON ?= python3
FLAGS = -m32 -march=pentium-m -Os -ffreestanding -fno-builtin -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-sse -mno-mmx -msoft-float -Wall -Wextra -Werror
CPP = -std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics
COMMON = build/entry.o build/bootargs.o build/console.o build/menu.o build/runtime.o
HEADERS = $(wildcard src/*.h src/*.hpp)
.PHONY: all check emulator-test clean
all: build/mach_kernel build/mach_kernel.input build/mach_kernel.usb-qemu
build:
	mkdir -p build
build/entry.o: src/entry.S | build
	$(CC) $(FLAGS) -c $< -o $@
build/%.o: src/%.c $(HEADERS) | build
	$(CC) $(FLAGS) -c $< -o $@
build/%.o: src/%.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -c $< -o $@
build/boot-usb.o: src/boot.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_USB -c $< -o $@
build/uhci-qemu.o: src/uhci.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_QEMU -c $< -o $@
build/menu.elf: $(COMMON) build/boot.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/input.elf: $(COMMON) build/boot-usb.o build/input.o build/uhci.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/usb-qemu.elf: $(COMMON) build/boot-usb.o build/input.o build/uhci-qemu.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel: build/menu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/mach_kernel.input: build/input.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/mach_kernel.usb-qemu: build/usb-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/host-%.o: src/%.c $(HEADERS) | build
	$(HOST_CC) -O2 -Wall -Wextra -Werror -c $< -o $@
build/test_menu: test/test_menu.cpp src/menu.cpp src/input.cpp $(HEADERS) build/host-bootargs.o build/host-console.o
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $(filter %.cpp %.o,$^) -o $@
build/test_input: test/test_input.cpp src/input.cpp $(HEADERS) | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $(filter %.cpp,$^) -o $@
build/test_hub: test/test_hub.cpp src/hub.hpp | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $< -o $@
check: all build/test_menu build/test_input build/test_hub
	build/test_menu
	build/test_input
	build/test_hub
	build/test_ehci
	build/test_dma_gate
	build/test_storage
	build/test_native_plan
	build/test_resident
	build/test_payload
	! nm -C build/input.elf build/menu.elf build/ehci.elf build/ehci-qemu.elf | grep -E "storage::Reader|adapters::inspect|native::launch|payload::stage"
	! nm -C build/storage-qemu.elf build/usb-qemu.elf | grep -E "native::launch|payload::stage"
	PYTHONPATH=src $(PYTHON) -m unittest discover -s test -p 'test_*.py' -v
emulator-test: check
	$(PYTHON) test/qemu_menu.py
	$(PYTHON) test/qemu_ehci.py
	$(PYTHON) test/qemu_handoff.py
clean:
	rm -rf build

# Storage research is explicitly emulator-only.
all: build/mach_kernel.storage-qemu
build/uhci-storage-qemu.o: src/uhci.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_QEMU -DHB_BOOT_STORAGE_QEMU -c $< -o $@
build/storage-qemu.elf: $(COMMON) build/boot-usb.o build/input.o build/uhci-storage-qemu.o build/storage.o build/adapters.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.storage-qemu: build/storage-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/test_storage: test/test_storage.cpp src/storage.cpp src/adapters.cpp $(HEADERS) | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $(filter %.cpp,$^) -o $@
check: build/test_storage

# Executable handoff is a separate emulator-only target.
all: build/mach_kernel.handoff-qemu
NATIVE_HEADERS = src/native/plan.h src/native/layout.h
build/boot-handoff.o: src/boot.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_USB -DHB_BOOT_HANDOFF_QEMU -c $< -o $@
build/uhci-handoff-qemu.o: src/uhci.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_QEMU -DHB_BOOT_STORAGE_QEMU -DHB_BOOT_HANDOFF_QEMU -c $< -o $@
build/native-plan.o: src/native/plan.c $(NATIVE_HEADERS) $(HEADERS) | build
	$(CC) $(FLAGS) -c $< -o $@
build/native.o: src/native.cpp $(NATIVE_HEADERS) $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -c $< -o $@
build/native-trampoline.o: src/native/trampoline.S | build
	$(CC) $(FLAGS) -c $< -o $@
build/native-vega.o: src/native/vega.S | build
	$(CC) $(FLAGS) -c $< -o $@
build/handoff-qemu.elf: $(COMMON) build/boot-handoff.o build/input.o build/uhci-handoff-qemu.o build/storage.o build/adapters.o build/payload.o build/native.o build/native-plan.o build/native-trampoline.o build/native-vega.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.handoff-qemu: build/handoff-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/native-fixture.o: test/native_fixture.S | build
	$(CC) $(FLAGS) -c $< -o $@
build/native-fixture.elf: build/native-fixture.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $<
build/native-fixture.macho: build/native-fixture.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/mellivora-fixture.o: test/mellivora_fixture.S | build
	$(CC) $(FLAGS) -c $< -o $@
build/mellivora-fixture.bin: build/mellivora-fixture.o
	objcopy -O binary -j .text $< $@
build/test_payload: test/test_payload.cpp src/payload.cpp src/adapters.cpp $(HEADERS) | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $(filter %.cpp,$^) -o $@
build/test_native_plan: test/test_native_plan.c src/native/plan.c src/bootargs.c $(NATIVE_HEADERS) | build
	$(HOST_CC) -O2 -Wall -Wextra -Werror -Isrc/native $(filter %.c,$^) -o $@
check: build/test_payload build/test_native_plan build/native-fixture.macho build/mellivora-fixture.bin

build/basic-fixture.o: test/native_fixture.S | build
	$(CC) $(FLAGS) -DHB_BASIC_FIXTURE -c $< -o $@
build/basic-fixture.elf: build/basic-fixture.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $<
build/basic-fixture.macho: build/basic-fixture.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
check: build/basic-fixture.macho

# Physical EHCI research: input only, no executable handoff or block I/O.
all: build/mach_kernel.ehci build/mach_kernel.ehci-qemu
build/boot-ehci.o: src/boot.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_USB -DHB_BOOT_EHCI -DHB_BOOT_PHYSICAL_DIAG -c $< -o $@
build/ehci-qemu.o: src/ehci.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_EHCI_QEMU -c $< -o $@
build/ehci.elf: $(COMMON) build/boot-ehci.o build/input.o build/uhci.o build/ehci.o build/diagnostics.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/ehci-qemu.elf: $(COMMON) build/boot-ehci.o build/input.o build/uhci-qemu.o build/ehci-qemu.o build/diagnostics.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.ehci: build/ehci.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/mach_kernel.ehci-qemu: build/ehci-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/test_ehci: test/test_ehci.cpp $(HEADERS) | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $< -o $@
check: build/test_ehci

build/test_dma_gate: test/test_dma_gate.c src/bootargs.c src/bootargs.h | build
	$(HOST_CC) -O2 -Wall -Wextra -Werror -Isrc $(filter %.c,$^) -o $@
check: build/test_dma_gate

build/test_resident: test/test_resident.c src/native/resident.c src/native/resident.h src/native/plan.h src/bootargs.c | build
	$(HOST_CC) -O2 -Wall -Wextra -Werror -Isrc/native $(filter %.c,$^) -o $@
check: build/test_resident

# Opt-in G3 resident handoff; separate from input-only hardware builds.
G3_KERNEL ?= /nonexistent/g3-kernel.bin
G3_ARCHIVE ?= /nonexistent/g3-live.arc
build/g3-payload.S: $(G3_KERNEL) $(G3_ARCHIVE) tools/embed_g3.py | build
	$(PYTHON) tools/embed_g3.py $(G3_KERNEL) $(G3_ARCHIVE) $@
build/g3-payload.o: build/g3-payload.S
	$(CC) $(FLAGS) -c $< -o $@
build/boot-resident.o: src/boot.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_USB -DHB_BOOT_EHCI -DHB_BOOT_PHYSICAL_DIAG -DHB_BOOT_RESIDENT -c $< -o $@
build/resident-plan.o: src/native/resident.c src/native/resident.h src/native/plan.h | build
	$(CC) $(FLAGS) -c $< -o $@
build/resident-entry.o: src/native/resident_entry.S | build
	$(CC) $(FLAGS) -c $< -o $@
G3_COMMON = $(COMMON) build/boot-resident.o build/input.o build/diagnostics.o build/resident.o build/resident-plan.o build/resident-entry.o build/payload.o build/adapters.o build/g3-payload.o
build/resident.elf: $(G3_COMMON) build/uhci.o build/ehci.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/resident-qemu.elf: $(G3_COMMON) build/uhci-qemu.o build/ehci-qemu.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.resident: build/resident.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py --handoff $< $@
build/mach_kernel.resident-qemu: build/resident-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py --handoff $< $@

# Partition range gate (host only; no ATA access).
build/test_partition_io: test/test_partition_io.cpp src/partition_io.hpp | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $< -o $@
.PHONY: partition-check
partition-check: build/test_partition_io
	build/test_partition_io
check: partition-check

# Disposable QEMU IDE experiment; no physical build dependency.
build/ata-probe.o: test/ata_probe.cpp src/ata_pio.hpp src/partition_io.hpp src/gpt_slice.hpp | build
	$(CXX) $(FLAGS) $(CPP) -Isrc -c $< -o $@
build/ata-qemu.elf: build/entry.o build/ata-probe.o build/runtime.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.ata-qemu: build/ata-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
.PHONY: ata-emulator-test
ata-emulator-test: build/mach_kernel.ata-qemu
	$(PYTHON) test/qemu_ata.py

# Separate QEMU-only persistent G3 variant; never a dependency of physical builds.
build/persistent-qemu.o: src/persistent_qemu.cpp src/persistent_qemu.hpp src/ata_pio.hpp src/gpt_slice.hpp | build
	$(CXX) $(FLAGS) $(CPP) -c $< -o $@
build/resident-persistent.o: src/resident.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_PERSIST_QEMU -c $< -o $@
build/resident-persistent.elf: $(filter-out build/resident.o,$(G3_COMMON)) build/resident-persistent.o build/persistent-qemu.o build/uhci-qemu.o build/ehci-qemu.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.persistent-qemu: build/resident-persistent.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py --handoff $< $@

# QEMU-only read-only internal payload transport qualification.
build/internal-catalog-probe.o: test/internal_catalog_probe.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -Isrc -c $< -o $@
build/internal-catalog-qemu.elf: build/entry.o build/internal-catalog-probe.o build/runtime.o build/payload.o build/adapters.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.internal-catalog-qemu: build/internal-catalog-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@

# Internal catalog menu: emulator only, no physical build dependency.
build/uhci-internal-qemu.o: src/uhci.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_QEMU -DHB_BOOT_STORAGE_QEMU -DHB_BOOT_HANDOFF_QEMU -DHB_BOOT_INTERNAL_QEMU -c $< -o $@
build/internal-menu-qemu.elf: $(COMMON) build/boot-handoff.o build/input.o build/uhci-internal-qemu.o build/internal_qemu.o build/storage.o build/adapters.o build/payload.o build/native.o build/native-plan.o build/native-trampoline.o build/native-vega.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.internal-menu-qemu: build/internal-menu-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@

.PHONY: internal-menu-emulator-test
internal-menu-emulator-test: build/mach_kernel.internal-menu-qemu build/mach_kernel.handoff-qemu build/native-fixture.macho build/basic-fixture.macho build/mellivora-fixture.bin
	$(PYTHON) test/qemu_internal_menu.py

# Catalog-selected persistent G3, with the other native adapters, QEMU only.
build/boot-g3-multiboot.o: src/boot.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_USB -DHB_BOOT_EHCI -DHB_BOOT_PHYSICAL_DIAG -DHB_BOOT_RESIDENT -DHB_BOOT_HANDOFF_QEMU -DHB_BOOT_G3_MULTIBOOT_QEMU -c $< -o $@
build/resident-g3-multiboot.o: src/resident.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_PERSIST_QEMU -DHB_BOOT_G3_MULTIBOOT_QEMU -c $< -o $@
build/g3-multiboot-qemu.elf: $(COMMON) build/boot-g3-multiboot.o build/input.o build/diagnostics.o build/resident-g3-multiboot.o build/resident-plan.o build/resident-entry.o build/persistent-qemu.o build/uhci-internal-qemu.o build/ehci-qemu.o build/internal_qemu.o build/storage.o build/adapters.o build/payload.o build/native.o build/native-plan.o build/native-trampoline.o build/native-vega.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.g3-multiboot-qemu: build/g3-multiboot-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py --handoff $< $@

# Physical storage-controller discovery: no ATA/USB transport, DMA or handoff.
build/physical-probe.elf: build/entry.o build/bootargs.o build/console.o build/runtime.o build/physical_probe.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.physical-probe: build/physical-probe.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@

# Hardware ATA read-only diagnostic, deliberately separate from writable PIO.
build/ata-ro-physical.elf: build/entry.o build/bootargs.o build/console.o build/runtime.o build/ata_ro_probe.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.ata-ro-physical: build/ata-ro-physical.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/ata-ro-qemu.o: src/ata_ro_probe.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_ATA_RO_QEMU -c $< -o $@
build/ata-ro-qemu.elf: build/entry.o build/bootargs.o build/console.o build/runtime.o build/ata-ro-qemu.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.ata-ro-qemu: build/ata-ro-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@

build/test_ata_ro: test/test_ata_ro.cpp src/ata_ro.hpp | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $< -o $@
.PHONY: ata-ro-check
ata-ro-check: build/test_ata_ro
	build/test_ata_ro
check: ata-ro-check

# Read-only GPT discovery, no filesystem or executable handoff.
build/ata-gpt-physical.o: src/ata_ro_probe.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_ATA_GPT_PROBE -c $< -o $@
build/ata-gpt-qemu.o: src/ata_ro_probe.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_ATA_GPT_PROBE -DHB_ATA_RO_QEMU -c $< -o $@
build/ata-gpt-physical.elf: build/entry.o build/bootargs.o build/console.o build/runtime.o build/ata-gpt-physical.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/ata-gpt-qemu.elf: build/entry.o build/bootargs.o build/console.o build/runtime.o build/ata-gpt-qemu.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.ata-gpt-physical: build/ata-gpt-physical.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@
build/mach_kernel.ata-gpt-qemu: build/ata-gpt-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py $< $@

build/test_gpt_scan: test/test_gpt_scan.cpp src/gpt_scan.hpp src/gpt_slice.hpp | build
	$(HOST_CXX) -std=c++17 -O2 -Wall -Wextra -Werror -Isrc $< -o $@
.PHONY: gpt-scan-check
gpt-scan-check: build/test_gpt_scan
	build/test_gpt_scan
check: gpt-scan-check

# Separate physical internal catalog build: G3 RAM only, no ATA writes or legacy handoff.
build/boot-internal-physical.o: src/boot.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_USB -DHB_BOOT_EHCI -DHB_BOOT_PHYSICAL_DIAG -DHB_BOOT_RESIDENT -DHB_BOOT_INTERNAL_PHYSICAL -c $< -o $@
build/resident-internal-physical.o: src/resident.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_BOOT_INTERNAL_PHYSICAL -c $< -o $@
PHYSICAL_CATALOG_COMMON = $(COMMON) build/boot-internal-physical.o build/input.o build/diagnostics.o build/resident-internal-physical.o build/resident-plan.o build/resident-entry.o build/payload.o build/adapters.o
build/internal-physical.elf: $(PHYSICAL_CATALOG_COMMON) build/internal_physical.o build/uhci.o build/ehci.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.internal-physical: build/internal-physical.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py --handoff $< $@
build/internal-physical-qemu.o: src/internal_physical.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) $(CPP) -DHB_PHYSICAL_CATALOG_QEMU -c $< -o $@
build/internal-physical-qemu.elf: $(PHYSICAL_CATALOG_COMMON) build/internal-physical-qemu.o build/uhci-qemu.o build/ehci-qemu.o src/probe.ld
	$(LD) -m elf_i386 --build-id=none -T src/probe.ld -o $@ $(filter %.o,$^)
build/mach_kernel.internal-physical-qemu: build/internal-physical-qemu.elf src/pack_macho.py
	$(PYTHON) src/pack_macho.py --handoff $< $@
