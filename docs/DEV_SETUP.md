# Palm Bible+ Local Build & Emulator Setup

This workspace is configured with a Linux Palm OS 5 build and simulator workflow modeled on `palm-markdown`.

## Toolchain & Simulator

`Makefile` and `scripts/run_sim.sh` auto-detect a local `tools/` directory first and fall back to `/home/aaw/Projects/Balatro/tools`:

- **Compiler & PRC packaging (`SYSROOT`):** `prc-tools-remix` (`m68k-palmos-gcc`, `m68k-palmos-multigen`, `arm-palmos-gcc`, `build-prc`)
- **Resource compiler (`PILRC`):** `$(PUMPKIN_DIR)/tools/pilrc` (falls back to `pilrc` on `PATH`; PumpkinOS's `pilrc` avoids a heap corruption bug in `sysroot/usr/bin/pilrc` on `PalmBible.rcp`)
- **SDKs (`SDK_DIR`, `PALMONE_DIR`):** Palm OS 5 SDK R4 (`sdk-5r4`) + PalmOne SDK (`PalmOne/Incs`), staged into `build/sdk_inc/` with LF line endings and case-normalized header symlinks via `scripts/gen_sdk_inc.py`
- **Simulator (`PUMPKIN_DIR`):** PumpkinOS (ROM-less Linux Palm OS 5 simulator)

Override any path via Make/environment variables:

```sh
make TOOLS_DIR=/path/to/tools
```

## Build & Verify

Build the English Palm Bible+ PRC variants (`prc/PalmBible_en.prc`, `prc/PalmBible_en_lite.prc`, `prc/PalmBible_en_xlite.prc`, `prc/PalmBible_en_big.prc`):

```sh
make
```

Validate the generated PRC headers and resource tables:

```sh
make verify-prc
```

Generate the bundled public-domain sample KJV Bible database (`build/SampleKJV.pdb`, containing Genesis 1, Psalm 23, and John 1):

```sh
make sample-bible
```

Clean generated build artifacts (preserving tracked `debug/README.TXT` and `prc/README.TXT`):

```sh
make clean
```

## Run in PumpkinOS

Launch directly into Palm Bible+ (320x320 hi-res, isolated VFS under `build/pumpkin_vfs/`, with `build/SampleKJV.pdb` installed automatically):

```sh
make run
```

Other simulator targets:

- `make run-t3` — 320x480 portrait mode
- `make run-t3-landscape` — 480x320 landscape mode
- `make run-launcher` — boot into the Palm OS Launcher with Palm Bible+ installed
- `./scripts/run_sim.sh --dia --scale 2` — 320x480 with Dynamic Input Area enabled
- `./scripts/run_sim.sh --pdb /path/to/your_bible.pdb` — launch with a custom Bible PDB

> **Note:** `make run` and `make screenshot` default to `prc/PalmBible_en_xlite.prc`, which uses Palm OS system fonts and runs cleanly in PumpkinOS. Variants that bundle custom `NFNT`/`nfnt` font resources (`PalmBible_en.prc`, `_lite.prc`, `_big.prc`) trigger a 68K heap read panic in PumpkinOS's `FntDefineFont` trap handler (`FntSysTrap.c`).

## Headless Screenshot Capture

Capture a crisp 320x320 PNG screenshot using PumpkinOS's `logscr` surface capture under `xvfb-run`:

```sh
make screenshot
```

This writes `screenshots/running.png`. You can pass a custom output path or extra simulator flags directly:

```sh
./scripts/capture_screenshot.sh screenshots/t3.png --t3
```

## Linux Portability Fixes Applied

- Fixed case-mismatched `#include` directives (`Palmbible_Res.h`, `hsext.h`) and `PalmBible.rcp` bitmap path (`bmp/note_6x8x8.bmp`) for case-sensitive Linux filesystems.
- Normalized backslash-CRLF line continuations (`\\\r\n` -> `\\\n`) in 5 C files for GCC 2.95.3 compatibility.
- Added missing `LONG_TAP_POPUP_XREF` flag bit (`3 7 false`) in `flags.in` referenced by `frmMain.c` and `prefsinterface.c`.
- Added `<stdlib.h>` and `<ctype.h>` includes to `mkcharmap.c` and replaced `TxtGlueLowerChar()` in generated `charmap.c` with direct CP1252/Latin-1 lowercasing so startup does not hit unmapped `IntlDispatch` selector 18 (`TxtTransliterate`) in PumpkinOS.
- Fixed `DWord` in `palmtypes.h` from `unsigned long` to `uint32_t` so host `fontconv` writes 32-bit fields on x86_64 Linux.
