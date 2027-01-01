# HB Brassyn — Windows 2000 Compatibility & Modernization Research

<!-- hbu-portfolio-badges -->
[![Release](https://img.shields.io/github/v/release/James-HoneyBadger/Project_Brassyn?include_prereleases)](https://github.com/James-HoneyBadger/Project_Brassyn/releases) [![License](https://img.shields.io/github/license/James-HoneyBadger/Project_Brassyn)](https://github.com/James-HoneyBadger/Project_Brassyn/blob/main/LICENSE-CC-BY-4.0)
<!-- /hbu-portfolio-badges -->

[Project Wiki](https://github.com/James-HoneyBadger/Project_Brassyn/wiki) · [My Windows 2000 history](https://github.com/James-HoneyBadger/Project_Brassyn/wiki/History)

My independent, noncommercial historical computing experiment for **Microsoft Windows 2000 Professional (32-bit, NT 5.0)**, formerly known as Operation Honey Bee.

**What if 32-bit Windows 2000 Professional had continued to evolve?** I want to see how useful it can still be as a programming workstation, while keeping the original operating system and its applications intact. Local first, offline by default. No need to turn it into another operating system.

[Latest SP7 source release](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction) · [Get started](docs/sp7/INSTALL.md) · [Test results](docs/sp7/QUALIFICATION.md) · [Licensing](docs/LICENSING.md)

## Quick start

You don't need to build or install anything to see what Brassyn does. If you're curious, start with the [SP7 showcase video](https://youtu.be/sG0MQ_wI6y8) or the [recorded test results](docs/sp7/QUALIFICATION.md). If you want to reproduce my lab, start with your own licensed SP4 media and the following steps. There is no ready-made Windows image to download.

1. **Prepare the guest.** Start with your own licensed English Windows 2000 Professional SP4 installation in a disposable offline VM. Take a clean, powered-off snapshot. Follow my [SP5 reconstruction guide](docs/INSTALL.md) and its [external prerequisites](inputs/README.md).
2. **Build the toolkit.** Obtain my [SP6 R6 developer preview](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp6-r6-dev-preview-20261223) and build the two temporary driver-test files. Download the [SP7 source release](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction), verify its published checksums, and obtain the five separately licensed input packages. Follow the [SP7 build guide](docs/sp7/INSTALL.md) on a modern Linux host.
3. **Install and verify.** Build the local SP7 ISO, mount it in the offline guest, and run `D:\SP7RUN.BAT` as administrator (adjust the CD drive letter if necessary). Look for `SP7_COMBINED_EXIT=0`. If anything fails, keep the log and restore the snapshot rather than rerunning over a partially installed system.

I distribute source, scripts and documentation, not a prebuilt Windows image or third-party installer pack. Read the full installation guides before making changes.

### Tested system configuration

This is the configuration I qualified for the SP5 reconstruction, which provides the starting point for SP7. It is **not a minimum hardware specification**.

| Component | My tested SP5 configuration |
| --- | --- |
| Guest OS | Licensed English Windows 2000 Professional SP4, x86 (NT 5.0) |
| Virtualization | Debian Linux, QEMU/KVM (i440fx) |
| CPU | 1 virtual CPU |
| RAM | 1 GiB |
| Virtual disk | 12 GiB, IDE |
| CD-ROM | IDE |
| Graphics | Cirrus VGA |
| Networking | No network adapter (offline) |

My [SP5 installation guide](docs/INSTALL.md) and [qualification record](docs/sp5/QUALIFICATION.md) document this setup. I have not qualified installation directly over Windows 2000 RTM, earlier service packs, an existing modified installation, or arbitrary physical hardware. Do not mix this recipe with UURollup, USP5 or a different extended kernel.

**[Watch the SP7 showcase on YouTube](https://youtu.be/sG0MQ_wI6y8)** · **[Download the SP7 video showcase (MP4, 8:30, 1080p)](https://github.com/James-HoneyBadger/Project_Brassyn/releases/download/sp7-20261224-licensing-correction/Project-Brassyn-SP7-Showcase.mp4)** — the direct MP4 download is ad-free; I recorded the showcase on actual offline Windows 2000, featuring Lua terrain, standalone JavaScript, Python ray tracing, numerical models, fractals, image processing and GNU tools. I built the original demonstration programs separately for the showcase; they are not bundled SP7 features. No account required.
![HB Brassyn desktop with the HB/3090 operator station, native Win32 Mandelbrot Explorer, file utility and system panel](docs/sp7/screenshots/desktop-applications.png)

*HB Brassyn in action on December 24, 2026: live HB utilities and a native Win32 graphics demo running on Windows 2000.*

## What is HB Brassyn?

I'm a retired client/server application developer who still enjoys tinkering with old computers. In 1981 I wrote a PILOT editor and interpreter for my father's KIM-1. Brassyn follows the same general idea as my other projects: keep old computing environments usable, and see what else they could have become.

Brassyn is one of my [personal projects](https://github.com/James-HoneyBadger), alongside the operating systems, classic language tools and local-first applications in the wider [Honey Badger Universe](https://honeybadgeruniverse.com/). It is not an LLC product. Each project has its own scope, ownership and licensing.

I start with a licensed Windows 2000 Professional SP4 installation, independently obtained community compatibility updates and BlackWingCat's extended kernel. I add my own compatibility research, small native utilities and a toolkit of separately licensed programming languages and Unix-style tools.

**HB Brassyn is my personal hobby and historical preservation/research project. I will always keep it free and noncommercial.** I will never sell the project, charge for its source releases or documentation, offer paid editions or subscriptions, or provide paid support.

I keep videos and other educational material about Brassyn separate from the software project. They may earn YouTube advertising revenue or other platform-provided creator revenue. That does not commercialize Brassyn itself, change its licensing, or place any of the project's source, documentation or releases behind a paywall.

I do not intend Brassyn to be a replacement Windows distribution, an official Microsoft service pack or an attempt to make an unsupported operating system safe for modern internet use.

## How the pieces fit together

I build on Windows 2000 rather than replace it. The diagram shows the published SP5–SP7 path, the separate SP6 research and where SP8 fits. The SP7 smoke test uses a temporary SP6 telemetry probe; SP6 is not a replacement kernel. This is a conceptual overview.

```mermaid
flowchart TD
    A["Licensed Windows 2000 Professional SP4 (x86)"] --> B["SP5: compatibility updates and BlackWingCat extended kernel"]
    B --> C["SP7: offline development toolkit"]
    H["Modern Linux build host + separately obtained inputs"] --> I["Locally built SP7 ISO"]
    I --> C
    B -.-> D["SP6 R6: separate Phoenix runtime and driver research"]
    D -.-> C
    C --> E["Python, Perl, Lua and standalone JavaScript"]
    C --> F["20 GNU-style command-line utilities"]
    C --> G["Hardware API inventory and test utilities"]
    B -.-> J["SP8 multimedia and web compatibility research (unreleased)"]
```

My [original native Win32 utilities](tools/hive/) and [earlier Phoenix prototypes](extensions/README.md) are separate research and demonstrations; they are not all bundled in the SP7 local ISO. SP8 is experimental and is not part of the published SP7 release.

## What's available

| Milestone | What it does | Release |
| --- | --- | --- |
| SP5 | Reconstructs the experimental compatibility baseline on a licensed SP4 guest, including the separately obtained extended kernel and a Python 3.7.9 compatibility probe | [v0.1.0 source recipe](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/v0.1.0) |
| SP6 | Original Phoenix runtime and compatibility research, synchronization and clock prototypes, API inventory, diagnostics and temporary telemetry driver | [R6 source-only developer preview](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp6-r6-dev-preview-20261223) |
| SP7 | A practical offline development toolkit: Python, Perl, Lua, standalone JavaScript, Unix-style utilities and hardware API research | [SP7 source release](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction) |

I use the SP numbers for my HB Brassyn research milestones, not Microsoft service packs. SP7 completes the original experimental toolkit milestone. SP6 remains a developer preview; neither is a production-grade operating system or a complete kernel replacement.

### Where I'm going next

SP8 is multimedia and web compatibility research; SP9 is planned for further application and hardware compatibility. SP10 is the planned golden release: an integrated offline workstation, followed by bug fixes and necessary corrections rather than an endless feature list. These are separate development milestones, not features of SP7. See the [roadmap](docs/ROADMAP.md) for planned work and the [status record](docs/STATUS.md) for recorded results.

## SP7: a programming toolbox for NT 5.0

| Component | What works in the test guest |
| --- | --- |
| Python 2.7.3 | x86 MSI installation and administrative extraction; both runtimes execute language assertions |
| Strawberry Perl 5.12.3.0 | Runtime extraction; arithmetic, arrays, regular expressions and hashes |
| Lua 5.5.1 | Cross-built native executable; arithmetic, tables, closures and pattern matching |
| Duktape 2.7.0 / PHXJS | Standalone bounded JavaScript evaluation with JSON, arrays, closures, regex and typed arrays |
| GNU-style command-line tools | 20 selected utilities, checked for representative output or file operations |
| Hardware and driver research | 14 selected API checks and three temporary SP6 telemetry-driver lifecycle cycles |

Duktape provides a standalone JavaScript API, **not a browser or a modern HTML engine**. Its resource bounds are experimental, not an untrusted-code security sandbox.

The GNU utility set is `cat`, `cut`, `diff`, `find`, `grep`, `head`, `ls`, `mkdir`, `mv`, `rm`, `sed`, `sort`, `tail`, `tee`, `tr`, `uniq`, `wc`, `xargs`, `gzip` and `tar`. Use explicit paths alongside native Windows commands rather than overwriting system utilities.

I selected these historical, separately licensed tools for compatibility; I did not write new ports of the languages themselves.

## Other experiments worth exploring

- **Native Win32 programming:** I ran historical MSYS Bash, GCC 4.6.3 prerelease, GNU Make and nano 2.5.3 on Windows 2000. I built a native 32-bit executable from Bash and ran it from CMD.
- **Multiple shells:** in earlier demonstrations I used native CMD, MSYS and separately installed Cygwin, with isolated search paths and a native launcher. See [tools and test notes](tools/hive/README.md), including the unresolved historical Cygwin installation error.
- **Honey Bee desktop utilities:** file search, size ranking, verified copying, shell launcher, version reporting and a little simulated JES console called HB/3090. [Source and build instructions](tools/hive/).
- **Git over COM1:** I cloned a repository with Git 1.7.9 on an offline guest using a serial relay to a Linux host that handled HTTPS. No guest network card required. [Serial relay experiment](tools/hive/serial-clone/).
- **Phoenix prototypes:** app-local synchronization and monotonic clock APIs, along with native API inventory. [Historical source](extensions/README.md).

I keep these earlier demonstrations separate from the SP7 installation. I do not bundle them in its local toolkit ISO or claim that every GNU or Win32 application works.

## Build and install — detailed steps

Follow the quick start above. You need a **licensed English Windows 2000 Professional SP4 installation**, an offline disposable VM with a clean snapshot, and a modern Linux build host.

1. Obtain the SP5 source recipe and its separately supplied [prerequisites](inputs/README.md). Follow the [SP5 installation guide](docs/INSTALL.md) to establish the compatibility baseline.
2. Download the [SP6 R6 source preview](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp6-r6-dev-preview-20261223) and build its temporary telemetry driver and test utility using the included instructions.
3. Download the [SP7 source ZIP](https://github.com/James-HoneyBadger/Project_Brassyn/releases/download/sp7-20261224-licensing-correction/Project-Brassyn-SP7-source.zip) and [SHA256SUMS](https://github.com/James-HoneyBadger/Project_Brassyn/releases/download/sp7-20261224-licensing-correction/SHA256SUMS). Verify the archive, then extract it.
4. Obtain the five external SP7 inputs listed in the [SP7 installation guide](docs/sp7/INSTALL.md). Install the documented host build tools.
5. Build your local toolkit ISO, attach it to the offline guest, and run the provided batch file. The guide explains each step, where the tools are installed and how to use them.

On the Linux host:

```sh
sha256sum -c SHA256SUMS
# From the extracted SP7 source directory, after obtaining the inputs:
./sp7/build-local.sh /path/to/inputs /path/to/sp6/build /path/to/brassyn-sp7.iso
```

In the guest, run `D:\SP7RUN.BAT` (adjust the CD drive letter if necessary) on a clean snapshot. Look for `SP7_COMBINED_EXIT=0`.

Follow the full instructions rather than installing onto a live or previously modified system. Do not redistribute the locally assembled ISO.

## What did I actually test?

I ran the combined SP7 smoke test on actual 32-bit Windows 2000 Professional in an offline KVM guest hosted by my Acer Debian machine. The results were:

- Python installation, extraction and runtime assertions: **PASS**
- GNU utilities: **20/20 PASS**
- Perl installation/extraction and runtime checks: **PASS**
- Bounded standalone JavaScript: **PASS**
- Extended Lua assertions: **8/8 PASS**
- Hardware API probes: **14/14 PASS**
- Three temporary telemetry-driver lifecycle cycles: **PASS**
- Combined exit status: **0**

[Combined smoke-test screenshot](docs/sp7/screenshots/combined-pass.png) · [GNU utility checks](docs/sp7/screenshots/gnu.png)

## A little life on the desktop

![Windows 2000 WordPad alongside a zoomed native Win32 Mandelbrot rendering](docs/sp7/screenshots/wordpad-fractal.png)

*WordPad alongside the native Mandelbrot Explorer demonstration. I built the graphics demo separately to illustrate live Win32 applications; it is not part of the SP7 source package.*

I also exercised the source build recipe successfully. Compiler-dependent binaries may differ from the original lab payload; I do not claim reproducibility or bit-identical output. The rebuilt media was not subjected to a second guest test. I keep the host build results separate from guest execution results, and keep demonstrations separate from bundled features.

If you're reproducing my lab, please record the source revision, input checksums, VM configuration and the final smoke-test log, including any failures. Restore a clean snapshot before retrying. A useful report doesn't need to be a long testing campaign.

[Full SP7 qualification and serial log](docs/sp7/QUALIFICATION.md) · [SP5 reconstruction and results](docs/sp5/QUALIFICATION.md) · [Detailed research status](docs/STATUS.md) · [Research roadmap](docs/ROADMAP.md)

## Limitations and safety

Windows 2000 is long unsupported. Use a disposable offline VM, keep snapshots, and do not use it for production, sensitive information or modern internet browsing.

- No modern browser engine, comprehensive driver pack, replacement kernel or broad bare-metal qualification.
- No guarantee of compatibility with contemporary applications or hardware.
- No claim that the historical tools meet current security standards.
- Keep the original Windows installation and application environment intact; test on copies.

## Licensing and distribution

I keep this a **source-only project**. My noncommercial commitment is not an added restriction on existing open-source grants.

- Original public lab scripts, tests and independently authored SP7 source: scoped **MIT** grant.
- Identified original historical Phoenix/SP6 source and the separate 67-file SP6 R6 source subset: **GPL-3.0-only**, as detailed in the inventory.
- Original explanatory documentation: **CC BY 4.0**, with documented exclusions.
- Screenshots, trademarks, third-party materials and historical artwork are not part of the project license grants.

See [NOTICE](NOTICE.md), the [file-level license and dependency inventory](docs/LICENSING.md), and [image provenance](docs/MEDIA-PROVENANCE.md).

**I do not distribute Microsoft Windows installation media images, product keys, Microsoft binaries, BlackWingCat patch payloads, third-party installers, generated binary media or VM disk images.** Obtain authorized copies separately under the relevant terms. The SP7 ZIP is deliberately curated to actual SP7 source and documentation; the original release tag is retained as historical reference.

## Community

For informal discussion of my independent personal project, join the [Honey Badger Universe Discord](https://discord.gg/Vu2sq8WYbN) and visit `#project-brassyn`. GitHub remains the source of record for issues, code and releases; the community server does not change project ownership or licensing.

## Acknowledgments

I build upon the work of the Windows 2000 preservation community. My thanks go to [BlackWingCat](https://win2k.org/blog/category/english-version/), [Tomasz W. (tomasz86)](https://twilczynski.com/windows/updates/), and the maintainers of the historical software and compatibility projects.

I also thank the Python, Perl, Lua, Duktape, GNU, MinGW-w64, MSYS and Cygwin developers. Their work makes this experiment possible; HB Brassyn is independent of, and not endorsed by, Microsoft or the upstream projects.

---

I'm doing this because it's fun. No more, no less.

**Because it works… ’nuff said.**

— James Temple, retired application developer and incurable computer tinkerer

## The Brassyn family

| Project | Hardware / environment | Download |
| --- | --- | --- |
| [Brassyn I / SP7](https://github.com/James-HoneyBadger/Project_Brassyn) | Windows 2000 x86 compatibility and offline programming toolkit, qualified in QEMU/KVM | [SP7 source recipe](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction) |
| [Brassyn Sr](https://github.com/James-HoneyBadger/Brassyn-Sr) | Native Windows 2000 on the first-generation Apple TV; two-OS integration remains experimental | [Apple TV source preview](https://github.com/James-HoneyBadger/Brassyn-Sr/releases/tag/v0.1.0-preview) |
| [Brassyn Jr](https://github.com/James-HoneyBadger/Brassyn-Jr) | Windows 3.1 on the ESP32 TTGO VGA32 v1.4 | [Firmware and source preview](https://github.com/James-HoneyBadger/Brassyn-Jr/releases/tag/v0.1.0-preview) |
| [Brassyn III](https://github.com/James-HoneyBadger/Brassyn-III) | Windows 2000 x86 guest on Pi Zero 2 W bare-metal ARM64 firmware | [Firmware and source preview](https://github.com/James-HoneyBadger/Brassyn-III/releases/tag/v0.1.0-preview) |

All projects are independent historical computing research. Bring your own licensed guest operating system and read the platform-specific setup and qualification notes before use.
