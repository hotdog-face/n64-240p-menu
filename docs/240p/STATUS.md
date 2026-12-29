# Status and handoff

Where the project stands, what's open, and how to pick it up. Last updated 2026-12-29.

## Current build: v50

Confirmed on the console (EverDrive-64 V3):

- **Saving.** Super Mario 64 (EEPROM 4K), Donkey Kong 64 (EEPROM 16K), Ocarina of Time (SRAM) and Majora's Mask (FlashRAM)
  all saved and loaded again. After RESET the menu copies the save from the cart to the SD card
  (`src/flashcart/save_job.c`, `src/flashcart/ed64/ed64_vseries_ll.c`). Earlier builds, v33 included, never saved a game on this cart.
- **Switching off without RESET.** This V3 keeps its save memory without power, so the menu stores that save at the next start.
  The one it replaces goes to the `.bak` file.
- **RESET** brings the menu back after homebrew (v43) and after games that leave a graphics interrupt waiting (v45).
- **Menu Information** opens again (v49), and a quick double press no longer starts a game by accident in attract mode (v50).
- **ERROR:91** is most likely a menu file split into many pieces on the card: see the README.

Open:

- The black screen after RESET lasted from 2 to 27 seconds in builds up to v47. v48 looks for free space on the card far less
  often. The one time measured since then was about 4 seconds.
- VoidStrider64 stops with its own error screen when a round starts.
- The X-series driver still doesn't save.
- `SOFT_RETURN` (`src/boot/soft_return.c`) is a test-only way back to the menu without RESET. It is off in every release.
  Don't switch it on for normal play: Ocarina of Time froze with it.

### Up to v42

Ten themes (six redrawn in v37, three new in v38), box backs with controls and tips, a launch animation, attract mode,
moving screenshots, the Continue shelf, a proper Surprise me, badges, and original music and sounds per theme.
v34 to v36 fixed SD reads on the EverDrive-64 V3 (checksums and retries), the menu font and lost button presses.
v39 fixed clips freezing after attract mode (confirmed on the console). There, clips still ran at 80% speed with short
pauses, because the V3 reads its card slowly. v40 copies each clip into the cart's memory first and plays it from there.
v40 stopped on the console at the first clip (a read from an odd place in cart memory); v41 reads from any place.
v41 is
confirmed on the console: small clips run at their full 15 pictures a second. Full-screen clips ran at about 21, the most
a V3 decodes at 256x192, so v42 plays them at 20 (`clips.py` makes them that way).

How the pieces fit: `themes.inc` (picker, menus, attract mode), `theme_fx.inc` (drawing kit), `theme_bold.inc`,
`theme_extra.inc` and `theme_paint.inc` (the themes), `theme_info.inc` (game facts, badges, box back, launch animation,
moving screenshots). Facts come from `sd:/menu/info/games.bin`, built by `tools/240p/make_info.py`.
Everything also works on 4 MB; the moving screenshots start only when enough memory is free.

## v33 (themes)

v29 to v32 were card-only builds while the themes were made. v33 is the first public build since
v28: seven themes (Japan Box default, Showcase, Paint, Pikachu, Classic, iQue, Grape), shelves,
stars, screensaver, music and video, and romhack/translation entries with their own art.
1,998,848 bytes (`size_pad.txt` = 23,616 spaces). On the card Dec 20, not yet booted on hardware.

To check on hardware: the Expansion Pak shows in R → More → N64 information; Peach's Fury boots
(black screen in ares); GoldenEye X keeps its save (16K EEPROM is a guess).

## Older builds


| Build | Size (bytes) | State |
| --- | --- | --- |
| v25 | 1,982,464 | Long-running build. Rewrote `history.ini` on every launch, which corrupted the SD card on the ED64 V3. |
| v26 | 1,884,160 | **Verified on hardware:** in-place INI saves no longer touch the FAT; game title, 2-line description, SAVE tag. |
| v27 | 1,916,928 | Played on hardware. Fixed menu highlight drift and single-B exit from the file popup. Exposed the blank file-popup rows. |
| v28 | 1,933,312 | **Not yet run on hardware.** File-popup rows visible again, header rule under the text, Sports shelf removed, black-box log. |

Every build must be ≤ 2,048,000 bytes and a different size from the build already flashed
(see the README). `filesystem/` is generated and git-ignored; pad the ROM by putting a file of
spaces at `filesystem/size_pad.txt` (v28 used 40,960 bytes), then `rm build/*.dfs` and rebuild.

## Open issues

1. **C-down acts like B, and B moves the cursor in menus.** The menu never maps C-down to back
   (`src/menu/actions.c`), so the likely cause is the BlueRetro Bluetooth adapter's button map.
   v28's black box logs raw button presses; press each button once in order
   (A, B, Z, L, R, Start, C-up, C-down, C-left, C-right, D-pad up/down/left/right) and read
   the `btn` lines.
2. **Mario Kart 64: Amped Up v2.92 doesn't start.** (v33: replaced by v3.30, which needs the
   Expansion Pak and a 16K EEPROM; the homebrew header now sets both.) The menu loads it and hands off (it's in
   `history.ini`), and it has a save from earlier play. v28 logs a `launch:` line with CIC,
   save type and Expansion Pak flags. Suspects: save type from the MK64 game code (`NKTE`),
   Expansion Pak requirement.
3. **v28 is untested.** Check: status line says v28, file popup shows names, the All shelf
   shows all 90 games (the stale art index was deleted so it rebuilds from the pak).

## Black-box log (v28+)

The console logs only if `sd:/menu/blackbox.txt` already exists. Create it on a computer as a
fixed-size file of newlines:

```
python3 -c "open('/Volumes/E64/menu/blackbox.txt','wb').write(b'\n'*65536)"
```

Each boot overwrites it from the start, in place, without growing it, so the FAT is never
touched. It records boot directory probes, art pak/index results, file-popup folder reads,
every launch, and the first 300 button presses. Delete the file to turn logging off.

## Rules learned the hard way (ED64 V3)

- **Never let the console grow or create files during normal use.** FAT allocation from the
  console cross-linked `history.ini` into `/ED64` and wiped the OS file. INI saves now rewrite
  in place at a fixed size (`ini_save` in `src/menu/ini_parser.c`); files are pre-sized to
  32 KB of trailing newlines. A save file is still created the first time each game runs.
- **Text boxes must be at least 15 px tall** with PixelMplus 12 (ascent 11, descent 3).
  libdragon silently skips a line that doesn't fully fit its `.height`.
- **ERROR:91 after flashing** is usually transient: power-cycle a few times.
- **Card writes from macOS must be serial**, and the card must be unmounted with
  `diskutil unmount` (not just `sync`) before it's pulled.
- **Keep `sd:/menu/n64ever/.migrated.v1`** on the card, or the menu wipes favorites on boot.

## Card layout this build expects

```
ED64/OS64.v64                 the menu (this repo's output/OS64.v64)
menu/config.ini               settings (pre-sized 32 KB)
menu/n64ever/favorites.ini    the curated shelf (pre-sized 32 KB)
menu/n64ever/history.ini      recently played (pre-sized 32 KB)
menu/n64ever/.migrated.v1     0-byte marker, required
menu/boxart.pak               indexed cover/screenshot art (tools/240p/build_pak.py)
menu/boxart/<shard>/<CODE>/   per-game art fallback
menu/blackbox.txt             optional diagnostic log (see above)
00_playing/, Extras/          homebrew, hacks, translations (the Homebrew shelf)
Games A-M/, Games N-Z/        retail library
```

## Picking it up

- Toolchain: libdragon's `tools/build-toolchain.sh` (GCC 14.2, needs Homebrew on macOS), then
  build and install the `libdragon` submodule with `patches/libdragon-fat-int-err.patch`
  applied: `make -j && make install && make tools && make tools-install`.
- Build: `make ed64 -j BOXART_PNGS=` → `output/OS64.v64`.
- Shelf edits are card-side data (`favorites.ini`), no rebuild needed; shelf categories are
  keyword lists near `SHELF_*` in `src/menu/views/games_grid.c`.
