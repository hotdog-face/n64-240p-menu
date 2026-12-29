#include <string.h>

#include <libdragon.h>

#include "ed64_vseries_ll.h"

#define REG_CFG             (0x08040000)
#define REG_KEY             (0x08040020)
#define REG_SAV_CFG         (0x08040024)
#define REG_VER             (0x0804002C)

#define KEY_OPEN            (0x1234)
#define KEY_CLOSED          (0)

/* The two "SRAM" bits together: 1 Mbit of plain memory. The size bit alone: a FlashRAM chip using that memory. */
#define SAV_EEPROM          (1 << 0)
#define SAV_SRAM            (1 << 1)
#define SAV_EEPROM_16K      (1 << 2)
#define SAV_SRAM_1M         (1 << 3)

#define SRAM_PI_ADDRESS     (0x08000000)

#define EEPROM_PORT         (4)
#define EEPROM_BLOCK        (8)

typedef struct {
    uint32_t lat, pwd, pgs, rls;
} dom2_t;

#define PI_DOM2             ((volatile dom2_t *) (0xA4600024))

static dom2_t dom2_old;

static void dom2_set (uint32_t lat, uint32_t pwd, uint32_t pgs, uint32_t rls) {
    dma_wait();
    PI_DOM2->lat = lat;
    PI_DOM2->pwd = pwd;
    PI_DOM2->pgs = pgs;
    PI_DOM2->rls = rls;
}

static void dom2_begin (uint32_t lat, uint32_t pwd, uint32_t pgs, uint32_t rls) {
    dma_wait();
    dom2_old.lat = PI_DOM2->lat;
    dom2_old.pwd = PI_DOM2->pwd;
    dom2_old.pgs = PI_DOM2->pgs;
    dom2_old.rls = PI_DOM2->rls;
    dom2_set(lat, pwd, pgs, rls);
}

static void dom2_end (void) {
    dom2_set(dom2_old.lat, dom2_old.pwd, dom2_old.pgs, dom2_old.rls);
}

static void reg_begin (void) {
    dom2_begin(0x04, 0x04, 0x07, 0x03);     /* the timing libcart uses for these registers */
    io_write(REG_KEY, KEY_OPEN);
}

static uint32_t sav_cfg (flashcart_save_type_t type) {
    switch (type) {
        case FLASHCART_SAVE_TYPE_EEPROM_4KBIT: return SAV_EEPROM;
        case FLASHCART_SAVE_TYPE_EEPROM_16KBIT: return SAV_EEPROM | SAV_EEPROM_16K;
        case FLASHCART_SAVE_TYPE_SRAM_256KBIT: return SAV_SRAM;
        case FLASHCART_SAVE_TYPE_SRAM_BANKED:
        case FLASHCART_SAVE_TYPE_SRAM_1MBIT: return SAV_SRAM | SAV_SRAM_1M;
        case FLASHCART_SAVE_TYPE_FLASHRAM_1MBIT:
        case FLASHCART_SAVE_TYPE_FLASHRAM_PKST2: return SAV_SRAM_1M;
        default: return 0;
    }
}

static void set_cfg (uint32_t cfg) {
    reg_begin();
    io_write(REG_SAV_CFG, cfg);
    dom2_end();
    wait_ms(10);
}

void ed64_vseries_ll_set_save_type (flashcart_save_type_t type) {
    set_cfg(sav_cfg(type));
}

bool ed64_vseries_ll_has_save_type (void) {
    reg_begin();
    uint32_t cfg = io_read(REG_SAV_CFG);
    dom2_end();
    return (cfg & (SAV_EEPROM | SAV_SRAM | SAV_EEPROM_16K | SAV_SRAM_1M)) != 0;
}

uint16_t ed64_vseries_ll_get_version (void) {
    reg_begin();
    uint16_t version = io_read(REG_VER) & 0xFFFF;
    dom2_end();
    return version;
}

void ed64_vseries_ll_lock (void) {
    reg_begin();
    io_write(REG_KEY, KEY_CLOSED);
    dom2_end();
}

/* EEPROM: straight joybus commands. libdragon's own functions keep a cache for one chip size. */
static bool eeprom_ready (flashcart_save_type_t type) {
    uint16_t want = (type == FLASHCART_SAVE_TYPE_EEPROM_16KBIT) ? 0x00C0 : 0x0080;
    for (int tries = 0; tries < 200; tries++) {
        uint8_t in[64] __attribute__((aligned(8))) = { 0, 0, 0, 0, 1, 3, 0x00, 0xFF, 0xFF, 0xFF, 0xFE };
        uint8_t out[64] __attribute__((aligned(8))) = { 0 };
        in[63] = 1;
        joybus_exec(in, out);
        if ((out[EEPROM_PORT + 1] & 0xC0) || (((out[EEPROM_PORT + 3] << 8) | out[EEPROM_PORT + 4]) != want)) {
            return false;
        }
        if (!(out[EEPROM_PORT + 5] & 0x80)) {
            return true;
        }
        wait_ms(1);
    }
    return false;
}

static bool eeprom_read_block_raw (uint8_t block, uint8_t *data) {
    uint8_t in[64] __attribute__((aligned(8))) = { 0, 0, 0, 0, 2, 8, 0x04, block };
    uint8_t out[64] __attribute__((aligned(8))) = { 0 };
    memset(&in[8], 0xFF, EEPROM_BLOCK);
    in[16] = 0xFE;
    in[63] = 1;
    joybus_exec(in, out);
    if (out[EEPROM_PORT + 1] & 0xC0) {
        return false;
    }
    memcpy(data, &out[8], EEPROM_BLOCK);
    return true;
}

static bool eeprom_write_block_raw (uint8_t block, const uint8_t *data) {
    uint8_t in[64] __attribute__((aligned(8))) = { 0, 0, 0, 0, 10, 1, 0x05, block };
    uint8_t out[64] __attribute__((aligned(8))) = { 0 };
    memcpy(&in[8], data, EEPROM_BLOCK);
    in[16] = 0xFF;
    in[17] = 0xFE;
    in[63] = 1;
    joybus_exec(in, out);
    return !(out[EEPROM_PORT + 1] & 0xC0);
}

static bool is_eeprom (flashcart_save_type_t type) {
    return type == FLASHCART_SAVE_TYPE_EEPROM_4KBIT || type == FLASHCART_SAVE_TYPE_EEPROM_16KBIT;
}

static bool is_flashram (flashcart_save_type_t type) {
    return type == FLASHCART_SAVE_TYPE_FLASHRAM_1MBIT || type == FLASHCART_SAVE_TYPE_FLASHRAM_PKST2;
}

static void sram_transfer (flashcart_save_type_t type, uint32_t offset, void *data, size_t length, bool write) {
    /* FlashRAM needs commands; as plain memory the same 1 Mbit is read and written directly */
    if (is_flashram(type)) {
        set_cfg(SAV_SRAM | SAV_SRAM_1M);
    }
    dom2_begin(0x05, 0x0C, 0x0D, 0x02);
    if (write) {
        data_cache_hit_writeback(data, length);
        dma_write_raw_async(data, SRAM_PI_ADDRESS + offset, length);
    } else {
        data_cache_hit_writeback_invalidate(data, length);
        dma_read_raw_async(data, SRAM_PI_ADDRESS + offset, length);
    }
    dma_wait();
    dom2_end();
    if (is_flashram(type)) {
        set_cfg(sav_cfg(type));
    }
}

bool ed64_vseries_ll_save_read (flashcart_save_type_t type, uint32_t offset, void *data, size_t length) {
    if (is_eeprom(type)) {
        if (!eeprom_ready(type)) {
            return false;
        }
        for (size_t i = 0; i < length; i += EEPROM_BLOCK) {
            if (!eeprom_read_block_raw((offset + i) / EEPROM_BLOCK, (uint8_t *) (data) + i)) {
                return false;
            }
        }
        return true;
    }
    sram_transfer(type, offset, data, length, false);
    return true;
}

bool ed64_vseries_ll_save_write (flashcart_save_type_t type, uint32_t offset, const void *data, size_t length) {
    if (is_eeprom(type)) {
        for (size_t i = 0; i < length; i += EEPROM_BLOCK) {
            uint8_t now[EEPROM_BLOCK], block = (offset + i) / EEPROM_BLOCK;
            const uint8_t *want = (const uint8_t *) (data) + i;
            if (!eeprom_ready(type) || !eeprom_read_block_raw(block, now)) {
                return false;
            }
            /* a write takes about 8 ms, a read hardly anything */
            if (memcmp(now, want, EEPROM_BLOCK) && !eeprom_write_block_raw(block, want)) {
                return false;
            }
        }
        return eeprom_ready(type);
    }
    sram_transfer(type, offset, (void *) (data), length, true);
    return true;
}
