# N64 240p Menu

<p align="center"><img src="docs/images/240p/hero.gif" width="640" alt="The menu cycling through its themes: Japan Box, Showcase, Paint, Pikachu, Classic, iQue and Grape, then Bangai-O in Showcase and the screensaver"></p>

A game-picking front end for the Nintendo 64, built to run in **true 240p progressive scan**
on a CRT. It replaces the EverDrive's stock file list with cover art, key art, gameplay
screenshots, descriptions and mood shelves in seven themes, all readable from the couch.

Built for an **EverDrive-64 V3** (2014 bootloader v4) on a Sony Trinitron. It's a fork of
[N64ever](https://github.com/bjerreman/N64FlashcartMenu-N64ever), the cover-art front end for
[N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu).

Case study: [mitchellv.me/work/n64-240p-menu](https://www.mitchellv.me/work/n64-240p-menu)

## What's different from N64ever

- **240p output.** 640×240, non-interlaced, 16-bit, no filtering. Every vertical layout budget
  is halved, art is drawn at half height so the CRT's tall pixels make it look right, and the
  fonts are pre-stretched to double width so text keeps its shape.
- **Seven themes**, picked from the R menu and saved on the card:
  - **Japan Box** (default): a big, sharp Japanese box cover, an info card and a cover strip.
  - **Showcase**: full-screen key art behind the game list, with the game's logo.
  - **Paint**: chunky toolbox icons for shelves, a framed screenshot canvas and a die-cut cover sticker.
  - **Pikachu**, **Classic**, **iQue** and **Grape**.
- **Shelves.** All, Starred, Homebrew, Party, Racing, Action, Adventure and Chill. Starred only
  appears once a game has a star.
- **Stars.** C-Right stars or un-stars a game. Stars are kept in `config.ini`, edited in place.
- **Screensaver.** After a while idle, full Japanese box illustrations drift past.
- **Music and video.** Three original synthesized loops (`tools/240p/make_music.py`), and an optional
  gameplay clip per game (`sd:/menu/video/<GAMECODE>.m1v`, made with libdragon's videoconv64).
- **Romhacks and translations** get their own titles, credits, dates and art through
  [src/menu/game_special.c](src/menu/game_special.c), so a hack never shows the base game's cover.
- **Small ROM, art on the SD card.** Covers, screenshots, logos and key art load from one indexed
  file (`sd:/menu/boxart.pak`), so the menu itself stays under the V3 bootloader's size limit.
- **Starts on the last game played**, with save badges and a pinned 240p test suite tile.

## Controls

| Button | Action |
| --- | --- |
| A | Play |
| B | Back out of a shelf to All |
| C-Right | Star / un-star |
| L | Next shelf |
| Z | Surprise me (random game) |
| R | Menu: play, star, theme, shelf, music, video, more options |

The Original v28 carousel is still in the code, but it can no longer be picked from the menu.

## Quick start

1. Download `OS64.v64` from the [latest release](https://github.com/hotdog-face/n64-240p-menu/releases).
2. Back up your SD card, including the stock `ED64` folder.
3. Copy `OS64.v64` to `ED64/OS64.v64` on a FAT32 card (32 GB or smaller is safest on the V3).
4. Create an empty file `menu/n64ever/.migrated.v1`, or the menu clears your favorites on
   its first boot.
5. Boot. With no shelf yet, the menu opens on a greeting. Use B for the file browser and hold
   B on a game to add it to the shelf, or generate a shelf on a computer with
   [tools/240p/curate_grid.py](tools/240p/curate_grid.py) (set `ROOT` to the card's mount
   point and edit the `CURATED` title list).

Cover art is optional; without it, games appear in the file browser but not on the carousel.
Build the art pak with the scripts in [tools/240p](tools/240p) from art you own.

This build targets the **EverDrive-64 V3** and true 240p. On a SummerCart64, 64drive or X7,
use upstream [N64ever](https://github.com/bjerreman/N64FlashcartMenu-N64ever) or
[N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) instead.

Current state, open issues and the lessons behind each fix:
[docs/240p/STATUS.md](docs/240p/STATUS.md).

## Building

You need the libdragon toolchain (`N64_INST` set) and this repo's submodules:

```
git submodule update --init --recursive
make ed64 BOXART_PNGS=
```

The output is `output/OS64.v64`. Copy it to `ED64/OS64.v64` on the SD card.

### EverDrive-64 V3 rules

The V3's bootloader copies the menu into the cart's internal flash on boot. From testing:

1. **Keep the ROM at or under 2,048,000 bytes.** Larger files fail with ERROR:91.
2. **Every new build must differ in size from the one already flashed.** The bootloader skips
   same-size files. The ROM pads in 16 KB steps, so put a file of spaces at
   `filesystem/size_pad.txt` (big enough to cross a 16 KB boundary), `rm build/*.dfs`, and
   rebuild.
3. **ERROR:91 right after copying a new build is often transient.** Power-cycle a few times
   before changing anything.

The full investigation is in [docs/240p/ed64-v3-bootloader-writeup.md](docs/240p/ed64-v3-bootloader-writeup.md).

### libdragon patch

[patches/libdragon-fat-int-err.patch](patches/libdragon-fat-int-err.patch) makes FatFS's
`FR_INT_ERR` an `EIO` error instead of an assertion, so a bad read fails one file instead of
crashing the menu.

## Art and games

**No ROMs, box art or screenshots are included.** The scripts in [tools/240p](tools/240p)
build the SD-side art pak, bake screenshots, make the custom romhack covers and generate the
curated shelf from your own card. `bps_apply.py` applies a BPS romhack patch and checks all
three of its CRCs, and `make_music.py` synthesizes the menu music.

## Credits and licence

N64FlashcartMenu by NetworkFusion and Polprzewodnikowy, N64ever by bjerreman, built on
[libdragon](https://github.com/DragonMinded/libdragon). Licensed under the GNU AGPL v3, like
upstream; see [LICENSE.md](LICENSE.md), [README-upstream.md](README-upstream.md) and
[README-n64ever.md](README-n64ever.md) for third-party licences.
