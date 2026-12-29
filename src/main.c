#include <libdragon.h>

#include "boot/boot.h"
#include "menu/menu.h"
#ifdef EMU_SAVE_TEST
#include "flashcart/ed64/ed64_vseries_ll.h"
#endif

#ifdef EMU_RETURN_TEST
#include "restore.h"  /* made by the test script */
#endif

int main (void) {
    boot_params_t boot_params;

#ifdef EMU_SD
    debug_init_isviewer();   /* emulator only: debugf -> ares log */
#endif
#ifdef EMU_SAVE_TEST
    /* emulator only: the EverDrive's save memory functions against the emulator's own EEPROM (3: 16 Kbit) or SRAM */
    {
        static uint8_t w[4096] __attribute__((aligned(16))), r[4096] __attribute__((aligned(16)));
        int type = EMU_SAVE_TEST, bad = 0, failed = 0; size_t size = type == FLASHCART_SAVE_TYPE_EEPROM_4KBIT ? 512 : type == FLASHCART_SAVE_TYPE_EEPROM_16KBIT ? 2048 : 32768;
        joypad_init();
        for (int round = 0; round < 3; round++) {
            for (size_t at = 0; at < size; at += sizeof w) { size_t n = size - at < sizeof w ? size - at : sizeof w; for (size_t i = 0; i < n; i++) w[i] = (at + i) * 31 + (at >> 8) * 7 + round * 85; failed += !ed64_vseries_ll_save_write(type, at, w, n); }
            for (size_t at = 0; at < size; at += sizeof w) { size_t n = size - at < sizeof w ? size - at : sizeof w; failed += !ed64_vseries_ll_save_read(type, at, r, n); for (size_t i = 0; i < n; i++) bad += r[i] != (uint8_t) ((at + i) * 31 + (at >> 8) * 7 + round * 85); }
        }
        debugf("SAVE_TEST type=%d size=%u wrong bytes=%d failed calls=%d in %lu ms\n", type, size, bad, failed, (unsigned long) get_ticks_ms());
        debugf("SAVE_TEST other eeprom size refused=%d\n", type <= 2 ? !ed64_vseries_ll_save_read(3 - type, 0, r, 512) : 1);
    }
#endif
#ifdef EMU_RETURN_TEST
    /* emulator only: this program starts the game packed in the same ROM; the buttons should bring us back here */
    debugf("RETURN_TEST here, memsize=%d MI=%02lx SP=%lx DP=%lx\n", get_memory_size(), *MI_INTERRUPT, *SP_STATUS, *(volatile uint32_t *) 0xA410000C);
    wait_ms(1000);
    boot_params = (boot_params_t) { .device_type = BOOT_DEVICE_TYPE_ROM, .tv_type = BOOT_TV_TYPE_PASSTHROUGH, .detect_cic_seed = true, .cheat_list = restore_codes };
#elif defined(EMU_REBOOT_TEST)
    /* emulator only: start this ROM again through boot() and log what the EverDrive would find */
    debugf("REBOOT_TEST memsize@318=%08lx ram=%d\n", *(volatile uint32_t *) 0xA0000318, get_memory_size());
    wait_ms(1500);
    boot_params = (boot_params_t) { .device_type = BOOT_DEVICE_TYPE_ROM, .tv_type = BOOT_TV_TYPE_PASSTHROUGH, .detect_cic_seed = true, .cheat_list = NULL };
#else
    menu_run(&boot_params);
#endif

    disable_interrupts();

    boot(&boot_params);

    assertf(false, "Unexpected return from 'boot' function");

    while (true) {
        // Shouldn't get here
    }
}
