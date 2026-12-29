#ifdef SOFT_RETURN

#include <string.h>
#include <libdragon.h>

#include "boot_io.h"
#include "cic.h"
#include "reboot.h"
#include "soft_return.h"

#define R(a)            (*(volatile uint32_t *) (a))
#define PI_WAIT()       do { while (R(0xA4600010) & 3); } while (0)

/* at most a quarter of a second, by the CPU's own clock */
#define WAIT_WHILE(c)   do { uint32_t t0 = C0_COUNT(); while ((c) && (C0_COUNT() - t0) < 46875000 / 4); } while (0)

#define ED_CFG          (0xA8040000)
#define ED_KEY          (0xA8040020)
#define ED_SAV_CFG      (0xA8040024)

#ifdef EMU_SD     /* emulator: no EverDrive, start the ROM itself again */
static bool everdrive = false, found = true;
#else
static bool everdrive = true, found = false;
#endif
static uint32_t seed = 0x3F;
uint32_t soft_return_note[4];
bool soft_return_wanted;
int soft_return_rom = -1;
static uint32_t image[SOFT_RETURN_SIZE / 4] __attribute__((aligned(16)));

bool soft_return_find (void) {
#ifndef EMU_SD
    static uint8_t head[0x1000] __attribute__((aligned(16)));
    uint32_t *w = (uint32_t *) head;
    disable_interrupts();
    dma_wait();
    uint32_t old[4];
    for (int i = 0; i < 4; i++) { old[i] = R(0xA4600024 + i * 4); }
    R(0xA4600024) = 0x04; R(0xA4600028) = 0x04; R(0xA460002C) = 0x07; R(0xA4600030) = 0x03;
    R(ED_KEY) = 0x1234; PI_WAIT();
    soft_return_note[3] = R(ED_SAV_CFG); PI_WAIT();
    R(ED_CFG) = 0; PI_WAIT();
    for (int i = 0; i < 0x400; i++) { w[i] = R(0xB0000000 + i * 4); PI_WAIT(); }
    R(ED_CFG) = 1; PI_WAIT();
    for (int i = 0; i < 4; i++) { R(0xA4600024 + i * 4) = old[i]; }
    enable_interrupts();
    cic_type_t cic = cic_detect(&head[0x40]);
    /* the cart's own program: the usual first word, and "ED64 SD boot" or "EverDrive bootloader" in its header */
    bool name = false;
    for (int i = 0x18; i < 0x38; i++) { name |= !memcmp(&head[i], "ED64", 4) || !memcmp(&head[i], "EverDrive", 9); }
    found = (w[0] >> 24) == 0x80 && name && cic != CIC_UNKNOWN;
    seed = cic_get_seed(cic);
    soft_return_note[0] = found;
    soft_return_note[1] = w[0];
    soft_return_note[2] = cic;
#endif
    return found;
}

/* Runs from its copy at SOFT_RETURN_CODE, in the middle of a game, with interrupts off: no calls, no variables outside. */
__attribute__((section(".text.soft_return"), used, noinline, noclone, noreturn, optimize("Os", "no-tree-loop-distribute-patterns")))
static void soft_return_code (volatile soft_return_data_t *d) {
    asm volatile ("mtc0 $zero, $18 \n li $t0, 0x34000000 \n mtc0 $t0, $12 \n nop \n nop \n nop \n" ::: "t0");

    R(0xA430000C) = 0x555;                                  /* no interrupts from anywhere */
    /* Let the RSP and then the RDP finish what the game gave them (a quarter of a second at most each): stopped halfway,
       the RDP stays busy and the next game waits for it for ever. */
    WAIT_WHILE(!(R(0xA4040010) & 1));
    R(0xA4040010) = 0x2;
    WAIT_WHILE(R(0xA4040010) & 0xC);
    WAIT_WHILE(R(0xA410000C) & 0x160);
    while (R(0xA4800018) & 3);                              /* controllers and cart too */
    PI_WAIT();
    R(0xA4040010) = 0x00AAAAAE;                             /* RSP: halted, all signals and flags off */
    R(0xA404001C) = 0;
    R(0xA4080000) = 0;
    R(0xA4500008) = 0;                                      /* sound off */
    R(0xA4500004) = 0;
    WAIT_WHILE(R(0xA4400010) & ~1);
    R(0xA440000C) = 0x3FF;                                  /* picture off */
    R(0xA4400024) = 0;
    R(0xA4400010) = 0;
    R(0xA4800018) = 0;
    R(0xA4600010) = 3;
    R(0xA4300000) = 0x800;                                  /* no graphics interrupt left waiting */

    if (d->everdrive) {
        R(0xA4600024) = 0x04; R(0xA4600028) = 0x04; R(0xA460002C) = 0x07; R(0xA4600030) = 0x03;
        R(ED_KEY) = 0x1234; PI_WAIT();
        R(ED_CFG) = 0; PI_WAIT();
        (void) R(ED_CFG); PI_WAIT();
    }

    for (uint32_t i = 0; i < d->reboot_words; i++) { R(0xA4001000 + i * 4) = d->reboot[i]; }
    R(0xA4600014) = 0xFF; R(0xA4600018) = 0xFF; R(0xA460001C) = 0x0F; R(0xA4600020) = 0x03;
    uint32_t pi = R(0xB0000000); PI_WAIT();
    R(0xA4600014) = pi & 0xFF; R(0xA4600018) = (pi >> 8) & 0xFF; R(0xA460001C) = (pi >> 16) & 0xF; R(0xA4600020) = (pi >> 20) & 0x3;
    for (uint32_t i = 16; i < 1024; i++) { R(0xA4000000 + i * 4) = R(0xB0000000 + i * 4); PI_WAIT(); }

    register uint32_t skip asm ("a0") = d->warm;
    register uint32_t device asm ("s3") = 0;
    register uint32_t tv asm ("s4") = d->tv_type;
    register uint32_t reset asm ("s5") = 0;
    register uint32_t cic asm ("s6") = d->cic_seed;
    register uint32_t version asm ("s7") = d->version;
    asm volatile ("ctc1 $zero, $f31 \n li $t3, 0xA4001000 \n addu $t3, $t3, %[entry] \n jr $t3 \n nop"
        :: [entry] "r" (0), "r" (skip), "r" (device), "r" (tv), "r" (reset), "r" (cic), "r" (version) : "t3");
    __builtin_unreachable();
}

static void soft_return_image (uint32_t tv_type) {
    soft_return_data_t *d = (soft_return_data_t *) &image[0x800 / 4];
    memcpy(image, (const void *) soft_return_code, 0x800);
    d->everdrive = everdrive;
    d->cic_seed = seed;
    d->tv_type = tv_type & 3;
    d->version = tv_type == TV_PAL ? 6 : tv_type == TV_MPAL ? 4 : 1;
#if defined(EMU_SD) && !defined(EMU_RETURN_TEST)
    d->warm = 1;
#else
    d->warm = 0;
#endif
    d->reboot_words = (size_t) (&reboot_size) / 4;
    for (uint32_t i = 0; i < d->reboot_words; i++) { d->reboot[i] = (&reboot_start)[i]; }
    asm volatile ("" :: "r" (image) : "memory");         /* keep it, even where nothing here reads it (emulator) */
    /* Forget the last controller answer, or the buttons that brought us here would do it again. On the console each of
       these writes raises an SI interrupt (not in ares), and libdragon stops on one it did not ask for: acknowledge it. */
    disable_interrupts();
    for (int i = 0; i < 2; i++) {
        while (R(0xA4800018) & 3);
        R(0xBFC007C0 + i * 4) = 0;
        while (R(0xA4800018) & 3);
    }
    R(0xA4800018) = 0;
    MEMORY_BARRIER();
    (void) R(0xA4800018);
    enable_interrupts();
}

bool soft_return_place (uint32_t tv_type) {
    if (!found || get_memory_size() < 0x800000) {
        return false;
    }
    soft_return_image(tv_type);
#ifndef EMU_SD      /* the emulator cannot write to a ROM: the test packer puts it there */
    data_cache_hit_writeback(image, sizeof image);
    dma_wait();
    dma_write_raw_async(image, SOFT_RETURN_ROM, sizeof image);
    dma_wait();
    for (int i = 0; i < SOFT_RETURN_SIZE / 4; i++) {
        uint32_t w = R((SOFT_RETURN_ROM | 0xA0000000) + i * 4); PI_WAIT();
        if (w != image[i]) { soft_return_rom = 0; return false; }
    }
#endif
    soft_return_rom = 1;
    return true;
}

void soft_return_now (uint32_t tv_type) {
    if (!found) {
        return;
    }
    disable_interrupts();
    soft_return_image(tv_type);
    data_cache_hit_writeback_invalidate(image, sizeof image);
    uint32_t base = (uint32_t) image | 0x20000000;
    asm volatile ("move $a0, %0 \n move $t0, %1 \n li $sp, %2 \n jr $t0 \n nop"
        :: "r" (base + 0x800), "r" (base), "i" (0xA07F0000) : "a0", "t0");
    __builtin_unreachable();
}

#endif
