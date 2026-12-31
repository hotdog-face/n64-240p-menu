# N64 240p Menu

<p align="center"><img src="docs/images/240p/hero.gif" width="640" alt="The menu cycling through its ten themes, then a box turning round to show its back, and a green card saying the game is saved"></p>

A game-picking front end for the Nintendo 64, built to run in **true 240p progressive scan**
on a CRT. It replaces the EverDrive's stock file list with cover art, key art, gameplay
screenshots, descriptions and mood shelves in ten themes, all readable from the couch.

Built for an **EverDrive-64 V3** (2014 bootloader v4) on a Sony Trinitron. It's a fork of
[N64ever](https://github.com/bjerreman/N64FlashcartMenu-N64ever), the cover-art front end for
[N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu).

Case study: [mitchellv.me/work/n64-240p-menu](https://www.mitchellv.me/work/n64-240p-menu)

## What's different from N64ever

- **240p output.** 640×240, non-interlaced, 16-bit, no filtering. Every vertical layout budget
  is halved, art is drawn at half height so the CRT's tall pixels make it look right, and the
  fonts are pre-stretched to double width so text keeps its shape.
- **Ten themes**, picked from the R menu and saved on the card. Each has its own layout, music and menu sounds:
  - **Japan Box** (default): the Japanese box on a red obi band, with a list of games beside it.
  - **Showcase**: full-screen key art with the game's logo.
  - **Paint**: chunky toolbox icons for shelves and a framed screenshot canvas.
  - **Pikachu**: a big lightning bolt that flashes when you move.
  - **Atomic Purple**: your game in the middle of an atom, with its neighbors in orbit.
  - **Classic**, **iQue**, **Grape** and **Ice Blue**.
  - **Kiosk**: a shop demo stand. The TV shows snow, then the game.
- **Box backs.** C-Left spins the box round so you can read the back, with pages for the controls and tips.
- **Saves you can see.** After a game, a card with its box tells you whether it was saved. Games with a save on the card get a green check.
- **Attract mode.** Left alone, the menu plays your clips full screen like an arcade cabinet. Any button wakes it.
- **Moving screenshots.** Rest on a game with a clip and its screenshot starts to move.
- **Continue shelf.** Once you've played three games, the menu opens on the last ones you played.
- **Surprise me** (Z): choose players, kind and time, then roll.
- **Badges** for players, Rumble Pak, Controller Pak and Expansion Pak.
- **Shelves.** Continue, All, Starred, Homebrew, Party, Racing, Action, Adventure, Chill and Mech. Starred only
  appears once a game has a star.
- **Stars.** C-Right stars or un-stars a game. Stars are kept in `config.ini`, edited in place.
- **Screensaver.** After a while idle, full Japanese box illustrations drift past.
- **Original music and sounds.** Ten synthesized tunes ([make_music.py](tools/240p/make_music.py)) and a small set of
  sounds per theme ([make_sfx.py](tools/240p/make_sfx.py)). Both can be switched off in the R menu.
- **Your own clips.** `sd:/menu/video/<GAMECODE>.m1v` for full screen and `<GAMECODE>s.m1v` for the small one, made from
  your recordings with [clips.py](tools/240p/clips.py). None are included.
- **Romhacks and translations** get their own titles, credits, dates and art through
  [src/menu/game_special.c](src/menu/game_special.c), so a hack never shows the base game's cover.
- **Small ROM, art on the SD card.** Covers, screenshots, logos and key art load from one indexed
  file (`sd:/menu/boxart.pak`), so the menu itself stays under the V3 bootloader's size limit.
- **Starts on the last game played**, with player and accessory badges and a pinned 240p test suite tile.

## Controls

| Button | Action |
| --- | --- |
| A | Play |
| B | Back out of a shelf to All |
| C-Right | Star / un-star |
| C-Left | Back of the box, controls and tips |
| L | Next shelf |
| Z | Surprise me |
| R | Menu: play, back of the box, star, theme, shelf, music, sounds, video, more options |

The Original v28 carousel is still in the code, but it can no longer be picked from the menu.

## Saving games

On the EverDrive-64 V3 the menu now stores your saves on the SD card. Releases up to v33 did not.

1. Save in the game.
2. Press **RESET** to go back to the menu and wait for the green **Saved** card at the top of the screen.

- Let the menu start once before you take the card out: that is when the save is written.
- The save it replaces is kept next to it as a `.bak` file.
- Switched off without RESET? The V3 this was tested on keeps the last save in the cart, and the menu stores it at the next
  start. RESET first is still the safest way.
- EEPROM, SRAM and FlashRAM games work: each type was saved and loaded again on a real V3. On the X5 and X7 this menu does not save yet.

## Quick start

1. Download `OS64.v64` from the [latest release](https://github.com/hotdog-face/n64-240p-menu/releases).
2. Back up your SD card, including the stock `ED64` folder.
3. Copy `OS64.v64` to `ED64/OS64.v64` on a FAT32 card (32 GB or smaller is safest on the V3).
   If the console then shows **ERROR:91**, see [ERROR:91](#error91).
4. Make a folder called `Favorites` at the top of the card and put the games you want on the shelf in it.
5. Boot. Press B to close the credits, Start to leave the file list, and Start again to import those games.
   You can also press R on the empty shelf for the file browser and hold B on a game to add it.
   (Needs v54 or newer. In v50 and older, games added on the console never showed up on the shelf.)

Already have a favorites list from N64ever? Create an empty file `menu/n64ever/.migrated.v1` first, or the
menu clears the list on its first boot. You can also generate a shelf on a computer with
[tools/240p/curate_grid.py](tools/240p/curate_grid.py) (set `ROOT` to the card's mount point and edit the
`CURATED` title list).

Optional: copy the `menu` folder from the release's `menu-extras.zip` to the card for the music and the
controls, tips and badges (`menu/info/games.bin`). Those facts were written by hand for 158 games and may contain mistakes;
the source is in [tools/240p/gameinfo](tools/240p/gameinfo), and corrections are welcome.

Cover art is optional. With no art file on the card, each game shows a plain tile with its name. Once there is an
art file, games it has no cover for are left off the shelf and stay in the file browser.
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
pip install fonttools numpy pillow
python3 tools/240p/theme_fonts.py /tmp/fonts    # the themes' fonts
python3 tools/240p/make_sfx.py /tmp/sfx         # the themes' sounds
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
3. **Keep the file in one piece on the card.** See below.

### ERROR:91

If the file is small enough and you still get ERROR:91, it is probably split into many pieces on the SD card.
That happens when a card is well filled and its free space is scattered. A computer reads a split file without
trouble, so comparing the copy finds nothing wrong. On our V3 the same build failed at every start as a normal copy (one was in 28 pieces)
and started once it was in one piece. A build in two pieces also started.

The fix: back up the whole card, format it as FAT32, copy the `ED64` folder back first and everything else after it.

The full investigation is in [docs/240p/ed64-v3-bootloader-writeup.md](docs/240p/ed64-v3-bootloader-writeup.md).

### libdragon patches

[patches/libdragon-fat-int-err.patch](patches/libdragon-fat-int-err.patch) makes FatFS's
`FR_INT_ERR` an `EIO` error instead of an assertion, so a bad read fails one file instead of
crashing the menu.

[patches/libdragon-joypad-latch.patch](patches/libdragon-joypad-latch.patch) keeps button presses
made during a slow frame, so they are not lost while a theme loads.

[patches/libdragon-ed64-sd-retry.patch](patches/libdragon-ed64-sd-retry.patch) checks each SD
block's checksum on EverDrive-64 V2/V3 carts and reads it again if it is bad or times out.
Writes wait for the card properly, are always stopped cleanly and are retried too.

[patches/libdragon-rspq-rewake.patch](patches/libdragon-rspq-rewake.patch) wakes the RSP again when
it fell asleep before the end of the sound queue; without it the menu can stop with "RSP CRASH".

[patches/libdragon-clip-stream.patch](patches/libdragon-clip-stream.patch) lets the video player read clips
straight from the cart's memory. The menu copies each clip there first, because the V3 reads its SD card too
slowly to play one directly.

Apply all five before building libdragon:

```
cd libdragon && for p in ../patches/libdragon-*.patch; do git apply "$p"; done
```

## Art and games

**No ROMs, box art or screenshots are included.** The scripts in [tools/240p](tools/240p)
build the SD-side art pak, bake screenshots, make the custom romhack covers and generate the
curated shelf from your own card. `bps_apply.py` applies a BPS romhack patch and checks all
three of its CRCs.

## Credits and licence

N64FlashcartMenu by NetworkFusion and Polprzewodnikowy, N64ever by bjerreman, built on
[libdragon](https://github.com/DragonMinded/libdragon). Licensed under the GNU AGPL v3, like
upstream; the theme fonts (Bebas Neue, Barlow Condensed, M PLUS 1p) are under the SIL Open Font License. See [LICENSE.md](LICENSE.md), [README-upstream.md](README-upstream.md) and
[README-n64ever.md](README-n64ever.md) for third-party licences.
