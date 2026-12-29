/**
 * @file game_special.c
 * @brief Filename-keyed special-edition overrides (see game_special.h).
 */

#include <stdbool.h>
#include <string.h>
#include "game_special.h"

/* The full original Ocarina of Time blurb, reused as the tail of the Master Quest text. */
#define OOT_FULL_DESC \
    "Journey across Hyrule as the young hero Link, wielding sword, shield and the magical " \
    "Ocarina to travel through time and stop Ganondorf's bid for the Triforce. Master the bow, " \
    "hookshot and bombs, raise stalwart allies and grow from boy to Hero of Time in one of " \
    "gaming's defining adventures."

static const game_special_t specials[] = {
    {   /* The Legend of Zelda: Ocarina of Time Master Quest -- ships under the regular OoT
           codes (CZLE in the US dump, NZLP in the EU dump); only the filename distinguishes it.
           Real product code NUS-ZMQ-USA -> art baked under rom:/boxart/ZMQE/. */
        .tokens     = { "master", "quest", NULL, NULL },
        .art_code   = "ZMQE",
        .title      = "The Legend of Zelda: Ocarina of Time Master Quest",
        .developer  = "Nintendo",
        .release_jp = "2002-11-28",
        .release_us = "2002-11-28",
        .release_eu = "2002-11-28",
        .description = "A new adventure awaits in a mirrored world. " OOT_FULL_DESC,
    },
    {   /* Smash Remix -- a gameplay mod of Super Smash Bros. 64; ships under the base game's
           codes (NALE/NALP/NALJ depending on the source ROM). Matched on the filename so any
           region/version works. Art baked under rom:/boxart/SMRX/. */
        .tokens     = { "smash", "remix", NULL, NULL },
        .art_code   = "SMRX",
        .title      = "Smash Remix",
        .developer  = "JSsixtyfour",
        .release_jp = "2019-05-13",
        .release_us = "2019-05-13",
        .release_eu = "2019-05-13",
        .description = "Smash Remix is a gameplay mod for Super Smash Bros. on the Nintendo 64. "
                       "The goal is to expand Smash 64 with new characters, stages, etc. while "
                       "staying true to its core gameplay. New mechanics from the other Smash Bros. "
                       "games, like wave dashing, are not added. The vision involves having "
                       "tournaments where the new characters are pitched against the old ones, all "
                       "the clones being viable against the originals.",
    },
    {   /* 19XX Tournament Edition -- the competitive Smash 64 mod (Cyjorg and team); ships under
           Smash's NALE code. Own art (built from its character select): H19X. */
        .tokens     = { "19xx", NULL, NULL, NULL },
        .art_code   = "H19X",
        .title      = "19XX Tournament Edition",
        .developer  = "Cyjorg & the 19XX team",
        .release_jp = "2021-09-30", .release_us = "2021-09-30", .release_eu = "2021-09-30",
        .description = "The competitive edition of Super Smash Bros. 64, built by the players who "
                       "run its tournaments. It boots straight to character select with stock "
                       "rules set, opens the tournament-legal stages, and adds training tools, "
                       "hazard toggles and quality-of-life fixes while keeping the original "
                       "game's feel intact.",
    },
    {   /* SM64 hack, ships as NSME. Art: its own box (romhacking.com). Needs Expansion Pak. */
        .tokens     = { "cursed", "mirror", NULL, NULL },
        .art_code   = "HBTC",
        .title      = "SM64: Beyond the Cursed Mirror",
        .developer  = "Rovertronic & RationaLess",
        .release_jp = "2023-05-18", .release_us = "2023-05-18", .release_eu = "2023-05-18",
        .description = "A full-length Super Mario 64 adventure: 120 stars across 15 new courses, a story told by a mysterious showrunner, and light RPG touches. One of the best-rated Mario 64 hacks, and built to run on a real N64 with the Expansion Pak.",
    },
    {   /* SM64 hack, homebrew header NEDE (SRAM). Needs Expansion Pak. */
        .tokens     = { "mario adventure 2", NULL, NULL, NULL },
        .art_code   = "HMA2",
        .title      = "Mario Adventure 2",
        .developer  = "aglab2",
        .release_jp = "2025-10-17", .release_us = "2025-10-17", .release_eu = "2025-10-17",
        .description = "Sonic Adventure 2's stages rebuilt for Mario: City Escape, Pumpkin Hill and the rest, with fast, smooth movement tuned for real N64 hardware. Long, polished and made for speed.",
    },
    {   /* SM64 hack by Kaze, ships as NSME. */
        .tokens     = { "peach", "fury", NULL, NULL },
        .art_code   = "HPFY",
        .title      = "Peach's Fury",
        .developer  = "Kaze & thelegendofzeina",
        .release_jp = "2022-02-05", .release_us = "2022-02-05", .release_eu = "2022-02-05",
        .description = "A Bowser's Fury-style open map on a rewritten, optimized Mario 64 engine: one big world, 25 stars to find, and detailed scenery that still runs on a real N64.",
    },
    {   /* Perfect Dark-engine hack, code NX7E. Needs Expansion Pak. */
        .tokens     = { "goldeneye x", NULL, NULL, NULL },
        .art_code   = "HGEX",
        .title      = "GoldenEye X",
        .developer  = "Wreck & the GoldenEye Vault",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "GoldenEye 007 rebuilt inside the Perfect Dark engine: the original missions with Perfect Dark's lighting and smoother play, and four-player multiplayer with bots.",
    },
    {   /* GoldenEye hack, code NGFE, EEP4K. Needs Expansion Pak. */
        .tokens     = { "goldfinger", NULL, NULL, NULL },
        .art_code   = "HGF6",
        .title      = "Goldfinger 64",
        .developer  = "SubDrag & team",
        .release_jp = "2017-09-15", .release_us = "2017-09-15", .release_eu = "2017-09-15",
        .description = "A complete 1964 Goldfinger campaign built in the GoldenEye 007 engine, from the gun-barrel intro to Fort Knox, with new levels, characters and music.",
    },
    {   /* 2001 JP Bomberman 64, English by Zoinkity; ships as NHAE. Art: the JP box. */
        .tokens     = { "bomberman", "arcade edition", NULL, NULL },
        .art_code   = "NHAJ",
        .title      = "Bomberman 64: Arcade Edition (English)",
        .developer  = "Hudson Soft / Zoinkity",
        .release_jp = "2001-12-20", .release_us = "2001-12-20", .release_eu = "2001-12-20",
        .description = "The Japan-only 2001 Bomberman 64, translated to English: classic top-down Bomberman built for four players, with a big battle mode and a single-player challenge.",
    },
    {   /* Puyo Puyo Sun 64, English by Zoinkity; ships as CPYE. Art: the JP box. */
        .tokens     = { "puyo", "t+eng", NULL, NULL },
        .art_code   = "NPYJ",
        .title      = "Puyo Puyo Sun 64 (English)",
        .developer  = "Compile / Zoinkity",
        .release_jp = "1997-10-31", .release_us = "1997-10-31", .release_eu = "1997-10-31",
        .description = "Compile's head-to-head falling-block puzzler, now in English: chain Puyo to bury your opponent, with the Sun Puyo twist that powers up every attack.",
    },
    {   /* Bangai-O English v2.0 (GammaTrove & Deadsnare) -- ships as NBNE. Art: the JP box (NBNJ). */
        .tokens     = { "bangai-o", NULL, NULL, NULL },
        .art_code   = "NBNJ",
        .title      = "Bangai-O (English)",
        .developer  = "Treasure / GammaTrove & Deadsnare",
        .release_jp = "1999-09-03", .release_us = "1999-09-03", .release_eu = "1999-09-03",
        .description = "Treasure's missile-storm shooter, the N64 original, now in English. Fly "
                       "the Bangai-O mech through 40-plus stages, fill the screen with homing "
                       "missiles, and chain explosions into huge combos.",
    },
    {   /* Shiren the Wanderer 2 English v1.02 (SharkSnack & ozidual) -- ships as NSIE, 256K SRAM.
           Art: the JP box (NSIJ). */
        .tokens     = { "shiren", "t+eng", NULL, NULL },
        .art_code   = "NSIJ",
        .title      = "Shiren the Wanderer 2 (English)",
        .developer  = "Chunsoft / SharkSnack & ozidual",
        .release_jp = "2000-09-27", .release_us = "2000-09-27", .release_eu = "2000-09-27",
        .description = "A Mystery Dungeon roguelike, translated to English: guide young Shiren "
                       "and Koppa through randomized dungeons to defend Napus Village, then "
                       "build Shiren Castle and raise over 160 monsters.",
    },
    {   /* Amped Up -- a Mario Kart 64 romhack; ships under MK64's code NKTE. Art: AMPE. */
        .tokens     = { "amped", "up", NULL, NULL },
        .art_code   = "AMPE",
        .title      = "Mario Kart 64: Amped Up",
        .developer  = "Litronom",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "A Mario Kart 64 romhack featuring new and remixed courses, restored "
                       "and expanded content, and quality-of-life improvements over the "
                       "original game.",
    },
    {   /* F-Zero X Climax -- fan expansion; ships under F-Zero X code CFZE. Art: FZLC. */
        .tokens     = { "f-zero", "climax", NULL, NULL },
        .art_code   = "FZLC",
        .title      = "F-Zero X: Climax",
        .developer  = "Philippe Brodier",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "A fan-made expansion for F-Zero X that adds a large selection of new "
                       "tracks, machines, and music drawn from across the F-Zero series.",
    },
    {   /* F-Zero X Expansion Kit (cart conversion) -- ships under CFZE. Art: FZLX. */
        .tokens     = { "f-zero", "expansion", NULL, NULL },
        .art_code   = "FZLX",
        .title      = "F-Zero X: Expansion Kit",
        .developer  = "Philippe Brodier",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "A cartridge conversion of the Japan-only F-Zero X Expansion Kit, bringing "
                       "its additional tracks and content to a standard N64 without the 64DD "
                       "add-on.",
    },
    {   /* SM64 Last Impact -- Kaze Emanuar romhack; ships under SM64 code NSME. Art: LIMP. */
        .tokens     = { "last", "impact", NULL, NULL },
        .art_code   = "LIMP",
        .title      = "SM64: Last Impact",
        .developer  = "Kaze Emanuar",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "An ambitious Super Mario 64 romhack featuring over 100 stars, all-new "
                       "worlds, custom music, new bosses, and additional gameplay mechanics.",
    },
    {   /* SM64 Star Road -- Skelux romhack; ships under SM64 code NSME. Art: STRD. */
        .tokens     = { "star", "road", NULL, NULL },
        .art_code   = "STRD",
        .title      = "SM64: Star Road",
        .developer  = "Skelux",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "A full-length Super Mario 64 romhack with a brand-new overworld and more "
                       "than 120 stars spread across original courses.",
    },
    /* ---- Homebrew (all share the libdragon "ED" code, so they're matched on the filename).
       Art made from the games' own screens by tools/make_homebrew_art.py. ---- */
    {   .tokens = { "junkrunner", NULL, NULL, NULL }, .art_code = "HJRN",
        .title = "Junk Runner 64", .developer = "James Lambert & team",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "A 3D action adventure built for the N64brew Game Jam, and its winner. "
                       "Explore a junk-strewn desert world, scavenge parts and keep your friend "
                       "Samson alive in a story told in cut-scenes and full 3D." },
    {   .tokens = { "megatextures", NULL, NULL, NULL }, .art_code = "HMGT",
        .title = "Megatextures", .developer = "Team Ultra Rare",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "A tech demo that streams huge, detailed textures from the cartridge "
                       "to paint a sunlit chapel the N64 was never supposed to manage." },
    {   .tokens = { "plug", "repair", NULL, NULL }, .art_code = "HPNR",
        .title = "Plug 'N' Repair", .developer = "Dr. Ludos",
        .release_jp = "", .release_us = "", .release_eu = "",
        .description = "You never press a button: you plug and unplug one controller between "
                       "the four ports to charge four laptops before their batteries run out. "
                       "Start with every controller unplugged." },
    {   .tokens = { "gamejam2024", NULL, NULL, NULL }, .art_code = "HJ24",
        .title = "N64brew Game Jam 2024", .developer = "The N64brew community",
        .release_jp = "2024-12-31", .release_us = "2024-12-31", .release_eu = "2024-12-31",
        .description = "A party pack of minigames made by the N64brew community for 1 to 4 "
                       "players, with CPU players filling empty seats. Coin rushes, rhythm "
                       "games, brawls and more." },
    {   .tokens = { "240psuite", NULL, NULL, NULL }, .art_code = "240P",
        .title = "240p Test Suite", .developer = "Artemio Urbina",
        .description = "Test patterns and tools for setting up your TV: sharpness, colour, "
                       "overscan, scrolling, lag and sound sync." },
    {   .tokens = { "pop-parade", NULL, NULL, NULL }, .art_code = "HPOP",
        .title = "Pop Parade", .developer = "n64-240p-menu",
        .release_jp = "2026-12-19", .release_us = "2026-12-19", .release_eu = "2026-12-19",
        .description = "Pop balloons for 60 seconds with up to four friends. Gold stars are "
                       "worth five, bombs cost three. Press A on the title to join; CPU "
                       "players fill the empty seats." },
    {   .tokens = { "pandemonium", NULL, NULL, NULL }, .art_code = "HPAN",
        .title = "Pandemonium", .developer = "Boxingbruin & team",
        .release_jp = "2026-02-02", .release_us = "2026-02-02", .release_eu = "2026-02-02",
        .description = "A dark-fantasy boss fight built from scratch for the N64. You are a knight bound to the De"
                       "mon King; dodge, lock on and strike your way past the Guardian of the Shackled Sun." },
    {   .tokens = { "botboy", NULL, NULL, NULL }, .art_code = "HBOT",
        .title = "BotBoy! 64", .developer = "cypressru & team",
        .release_jp = "2026-12-19", .release_us = "2026-12-19", .release_eu = "2026-12-19",
        .description = "BotBoy falls into a mine run by rogue machines and loses his limbs. Every part you win bac"
                       "k changes how he moves. Six levels, ranked times and two-player split screen." },
    {   .tokens = { "teeworlds", NULL, NULL, NULL }, .art_code = "HTEE",
        .title = "Teeworlds 64", .developer = "elohmeier",
        .release_jp = "2026-08-23", .release_us = "2026-08-23", .release_eu = "2026-08-23",
        .description = "The PC arena shooter with grappling hooks, on an N64 cartridge. Five modes including Captu"
                       "re the Flag, computer opponents, and split screen for up to four." },
    {   .tokens = { "blobby", NULL, NULL, NULL }, .art_code = "HBLB",
        .title = "Blobby 64", .developer = "Guido Scheffler",
        .release_jp = "2026-12-15", .release_us = "2026-12-15", .release_eu = "2026-12-15",
        .description = "Two blobs, one ball, one net. The classic Blobby Volley 2 brought to the N64, with a frien"
                       "d or against the computer at six difficulty levels." },
    {   .tokens = { "voidstrider", NULL, NULL, NULL }, .art_code = "HVST",
        .title = "VoidStrider64", .developer = "Amanda Hariette-Scott",
        .release_jp = "2026-07-03", .release_us = "2026-07-03", .release_eu = "2026-07-03",
        .description = "A neon arena shooter that floats over an endless tunnel. Fly with the stick, fire with the"
                       " C buttons, collect shards and keep your multiplier alive. Early version." },
    {   .tokens = { "capture-the-flag", NULL, NULL, NULL }, .art_code = "HCTF",
        .title = "Capture the Flag", .developer = "gmcnaught",
        .release_jp = "2026-10-19", .release_us = "2026-10-19", .release_eu = "2026-10-19",
        .description = "Red against blue in one small arena, for two to four players or the computer. Steal three "
                       "flags, carry them home, and kick anyone running off with yours." },
};

#define N_SPECIAL ((int)(sizeof(specials) / sizeof(specials[0])))

int game_special_match(const char *filename) {
    if (!filename || !filename[0]) return -1;

    /* Lowercase copy of the basename (drop any directory prefix). */
    const char *slash = strrchr(filename, '/');
    const char *base = slash ? slash + 1 : filename;
    char low[256];
    int n = 0;
    for (const char *s = base; *s && n < (int)sizeof(low) - 1; s++) {
        char c = *s;
        low[n++] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
    }
    low[n] = '\0';

    for (int i = 0; i < N_SPECIAL; i++) {
        bool all = true;
        for (int t = 0; t < 4 && specials[i].tokens[t]; t++) {
            if (!strstr(low, specials[i].tokens[t])) { all = false; break; }
        }
        if (all) return i;
    }
    return -1;
}

const game_special_t *game_special_get(int index) {
    if (index < 0 || index >= N_SPECIAL) return NULL;
    return &specials[index];
}

game_platform_t game_platform_classify(const char *filename) {
    if (!filename || !filename[0]) return GAME_PLATFORM_N64;
    const char *slash = strrchr(filename, '/');
    const char *base = slash ? slash + 1 : filename;
    char low[256];
    int n = 0;
    for (const char *s = base; *s && n < (int)sizeof(low) - 1; s++) {
        char c = *s;
        low[n++] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
    }
    low[n] = '\0';
    if (strstr(low, "aleck"))                          return GAME_PLATFORM_ALECK64;
    if (strstr(low, "ique") || strstr(low, "(china)")) return GAME_PLATFORM_IQUE;
    return GAME_PLATFORM_N64;
}

game_build_t game_build_classify(const char *filename) {
    if (!filename || !filename[0]) return GAME_BUILD_RETAIL;
    const char *slash = strrchr(filename, '/');
    const char *base = slash ? slash + 1 : filename;
    char low[256];
    int n = 0;
    for (const char *s = base; *s && n < (int)sizeof(low) - 1; s++) {
        char c = *s;
        low[n++] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
    }
    low[n] = '\0';
    /* Match the No-Intro / GoodN64 dump-tag conventions. The leading '(' avoids false
       hits on real titles ("Demolition Racer" contains "demo"); "kiosk" is distinctive
       enough to match bare. Most specific first. "(proto" also covers "(Prototype)". */
    if (strstr(low, "(proto"))                       return GAME_BUILD_PROTO;
    if (strstr(low, "(beta") || strstr(low, "(alpha")) return GAME_BUILD_BETA;
    if (strstr(low, "(demo") || strstr(low, "(sample") ||
        strstr(low, "(preview") || strstr(low, "kiosk")) return GAME_BUILD_DEMO;
    return GAME_BUILD_RETAIL;
}

const char *game_build_label(game_build_t build) {
    switch (build) {
        case GAME_BUILD_DEMO:  return "Demo";
        case GAME_BUILD_PROTO: return "Prototype";
        case GAME_BUILD_BETA:  return "Beta";
        default:               return NULL;
    }
}
