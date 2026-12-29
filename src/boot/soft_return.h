/**
 * @file soft_return.h
 * @brief TEST BUILDS ONLY (-DSOFT_RETURN): L + R + Z + D-pad down in a game starts the console again without RESET.
 *
 * For unattended save tests on the EverDrive V series. The cheat engine's hook watches the first controller; on the
 * buttons it switches the cart back to its own start-up program and starts that, as power-on does. The cart's save
 * memory keeps its content. Needs the Expansion Pak, a game under 63 MB with Nintendo's own start-up code.
 */
#ifndef SOFT_RETURN_H__
#define SOFT_RETURN_H__

#include <stdbool.h>
#include <stdint.h>

/* Games clear the memory they find, all of it (Ocarina of Time), so only the button check lives in memory, in the unused
   words after the exception vectors. The rest waits near the end of the cart's 64 MB, in front of the save area:
   0x800 bytes of code, then the settings and the reboot code. */
/* Not at 0x190: games with 64DD code (Ocarina of Time) read the bytes at 0x10, 0x90, 0x110 and 0x190 as a country code,
   and wait for ever when it does not fit the drive. */
#define SOFT_RETURN_HOOK    (0x800001A0)
#define SOFT_RETURN_ROM     (0x13FD0000)
#define SOFT_RETURN_SIZE    (0xA00)
#define SOFT_RETURN_CODE    (0xA0000400)    /* where the hook loads it, over the game's first instructions */
#define SOFT_RETURN_STACK   (0xA0002000)
#define SOFT_RETURN_BUTTONS (0x2430)

typedef struct {
    uint32_t everdrive;     /* 1: switch the cart back to its start-up program first */
    uint32_t cic_seed;
    uint32_t tv_type;
    uint32_t version;
    uint32_t warm;          /* 1: do not reset the memory (only for the menu's own start-up code, in the emulator) */
    uint32_t reboot_words;
    uint32_t reboot[];
} soft_return_data_t;

extern bool soft_return_wanted;             /* the buttons were pressed in the menu */
extern uint32_t soft_return_note[4];        /* for the test screen: found, first word, CIC, save register at start */
extern int soft_return_rom;                 /* test screen: 1 when the end of the cart's memory kept what was written */

/** Read the cart's start-up program (EverDrive V series). Before anything else uses the cart's ROM. */
bool soft_return_find (void);
/** Put the code in place, just before a game starts. False: no way back for this game. */
bool soft_return_place (uint32_t tv_type);
/** Start again right now: only after the menu was shut down. */
void soft_return_now (uint32_t tv_type);

#endif
