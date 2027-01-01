# HB Anarchy | SP7 cold boot, 27 December 2026

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

> Historical research record. The current project is Honey Badger Computer, a two-OS system. See [current status](validation.md) and [installation policy](installer.md); this record is not deployment guidance.

The private Acer test used Windows 2000 Professional on an isolated IDE
overlay. The owner supplies Windows, installation media, licensing and
all required private inputs. Never distribute the disk or the recovery USB.

## Reproduction and scope

1. Start with the completed private hybrid fixture and a fresh overlay.
   Select Brassyn through the HB Anarchy test menu. Use the private SP7
   toolkit. Stage Python and Perl under C:\PHXTOOLS and copy the toolkit
   into C:\HBSP7. Adapt the test paths to the local copies and reuse the
   installed Perl runtime. Do not rerun the MSI extraction on an existing tree.
2. Remove the virtual CD. Run C:\HBSP7\LOCAL.BAT and check C:\HBLOCAL.LOG.
   The initial TCG test used 320 MiB. Shut Windows down, check the QCOW2
   and boot a fresh child of that overlay without any optical media.
3. Cold test used QEMU i386, 256 MiB, no NIC, an emulated IDE disk and USB
   keyboard. Select Brassyn and log in. Run the local test again. Both runs
   reached PASS. Both overlays passed qemu-img check.

The local log recorded Python, 20/20 GNU tests, Perl 5.12.3, PHXJS, Lua
including 8/8 extended checks, 14/14 hardware API checks and three kernel
driver load/unload cycles. This covers the SP7 kit. It does not establish
GCC, Git, Bash, networking, real driver compatibility or bare-metal boot.

## Physical test order

Use separate expendable USB media. Keep the original disk unchanged.
The GPT read-only probe should report both copies valid, stock partitions,
no HB catalog and a safe halt. Capture the screen. Stop on any discrepancy.
For a separate RAM test, use the diskless resident G3 build documented
in physical.md. Select Mellivora, open details and press Enter. Record
the display and keyboard response at the shell with help, mem and ls.
This RAM test cannot launch Windows. Never flash the QEMU hybrid fixture.
