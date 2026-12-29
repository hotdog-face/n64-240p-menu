/* ==================================================================
   v38 features, part 1 (included by themes.inc after theme_bold's helpers are known):
   game facts + badges, the back of the box, moving screenshots, the
   launch animation. Facts: sd:/menu/info/games.bin (tools/make_info.py).
   Clips: sd:/menu/video/<CODE>.m1v full screen, <CODE>s.m1v small.
   ================================================================== */
typedef struct __attribute__((packed)) {
    char code[4]; uint8_t players, genre, time, flags;      /* flags: 1 rumble, 2 Expansion Pak helps, 4 needs it, 8 Controller Pak */
    uint32_t off; uint16_t len, pad;
} gi_rec_t;
#define GI_RUMBLE 1
#define GI_EXP    2
#define GI_EXPREQ 4
#define GI_CPAK   8
static const char *const gi_genres[] = { "Any", "Racing", "Platform", "Adventure", "Action", "Shooter", "Fighting", "Sports", "Puzzle", "Party", "RPG", "Strategy", "Sim", "Tool" };
#define GI_GENRES (int)(sizeof gi_genres / sizeof gi_genres[0])
static gi_rec_t *gi_tab = NULL; static int gi_n = -1; static char gi_path[64];
static void gi_load(menu_t *menu) {
    if (gi_n >= 0) return;
    gi_n = 0;
    snprintf(gi_path, sizeof gi_path, "%s/menu/info/games.bin", menu->storage_prefix);
    if (!file_exists(gi_path)) return;
    FILE *f = fopen(gi_path, "rb"); if (!f) return;
    uint32_t h[2];
    if (fread(h, 4, 2, f) == 2 && h[0] == 0x4E474931 && h[1] > 0 && h[1] <= 1024 && (gi_tab = malloc(h[1] * sizeof(gi_rec_t)))) {
        if (fread(gi_tab, sizeof(gi_rec_t), h[1], f) == h[1]) gi_n = h[1]; else { free(gi_tab); gi_tab = NULL; }
    }
    fclose(f);
}
/* art code of a favourite without reading its ROM: a named special first, then the saved game code */
static const char *gi_code(menu_t *menu, int fi) {
    bookkeeping_item_t *bk = &menu->bookkeeping.favorite_items[fi];
    int s = bk->primary_path ? game_special_match(path_last_get(bk->primary_path)) : -1;
    const game_special_t *sp = s >= 0 ? game_special_get(s) : NULL;
    return sp && sp->art_code ? sp->art_code : bk->game_code;
}
static const gi_rec_t *gi_find(const char *c) {
    const gi_rec_t *near = NULL;
    for (int k = 0; k < gi_n; k++) { if (!memcmp(gi_tab[k].code, c, 4)) return &gi_tab[k]; if (!near && c[0] != 'H' && !memcmp(gi_tab[k].code, c, 3)) near = &gi_tab[k]; }
    return near;                                           /* same game, another region */
}
static const gi_rec_t *gi_sel(menu_t *menu) {
    static int last = -1; static const gi_rec_t *r = NULL;
    if (fav_count <= 0) return NULL;
    int fi = fav_indices[sel_fav]; gi_load(menu);
    if (fi != last) { last = fi; r = gi_n > 0 ? gi_find(gi_code(menu, fi)) : NULL; }
    return r;
}

/* ---- badges: little people (players), a buzzing pad (Rumble), a red-topped block (Expansion Pak) ---- */
static int bdg_people(int x, int y, int n, color_t c) {
    for (int k = 0; k < n; k++, x += 15) {
        ui_components_box_draw(x + 2, y - 9, x + 10, y - 6, c); ui_components_box_draw(x + 4, y - 10, x + 8, y - 5, c);   /* head */
        ui_components_box_draw(x, y - 3, x + 12, y, c); ui_components_box_draw(x + 2, y - 4, x + 10, y - 3, c);               /* shoulders, a gap below the head */
    }
    return x + 5;
}
static int bdg_rumble(int x, int y, color_t c) {
    ui_components_box_draw(x + 6, y - 9, x + 14, y, c);
    for (int s = -1; s <= 1; s += 2) { int m = x + 10 + s * 7; ui_components_box_draw(m - 1, y - 8, m + 1, y - 1, c); m += s * 4; ui_components_box_draw(m - 1, y - 6, m + 1, y - 3, c); }
    return x + 26;
}
static int bdg_exp(int x, int y, color_t c, bool need) {
    ui_components_box_draw(x, y - 7, x + 16, y, c); ui_components_box_draw(x + 1, y - 10, x + 15, y - 7, need ? RGB(0xF0, 0x20, 0x20) : RGB(0xD0, 0x50, 0x48));
    return x + 21;
}
static int bdg_cpak(int x, int y, color_t c) {
    ui_components_box_draw(x, y - 9, x + 14, y, c); ui_components_box_draw(x + 3, y - 2, x + 11, y, RGB(0xF0, 0xC0, 0x30));
    return x + 19;
}
static int bdg_width(const gi_rec_t *r) { return !r ? 0 : r->players * 15 + 5 + ((r->flags & GI_RUMBLE) ? 26 : 0) + ((r->flags & (GI_EXP | GI_EXPREQ)) ? 21 : 0); }
/* the home screens' version: no words. Skipped when it would pass xmax. */
static void bdg_home(menu_t *menu, int x, int y, int xmax, color_t c) {
    const gi_rec_t *r = gi_sel(menu); if (!r || !r->players) return;
    if (x + r->players * 15 > xmax) return;
    bool all = x + bdg_width(r) - 5 <= xmax;
    x = bdg_people(x, y, r->players > 4 ? 4 : r->players, c);
    if (!all) return;
    if (r->flags & GI_RUMBLE) x = bdg_rumble(x, y, c);
    if (r->flags & (GI_EXP | GI_EXPREQ)) bdg_exp(x, y, c, r->flags & GI_EXPREQ);
}

/* ---- a cartridge, seen from the front: grey shell, rounded shoulders, grip lines, the cover as its label ---- */
static void fx_cart(const surface_t *img, float cx, float cy, float w, color_t body) {
    float hw = w / 2, hh = w * .165f, r = w * .09f;                          /* half height in rows */
    color_t dk = fx_dim(body, .62f), hi = fx_dim(body, 1.0f); hi.r = hi.r > 225 ? 255 : hi.r + 30; hi.g = hi.g > 225 ? 255 : hi.g + 30; hi.b = hi.b > 225 ? 255 : hi.b + 30;
    const float s[12] = { cx - hw + r, cy - hh, cx + hw - r, cy - hh, cx + hw, cy - hh + r * .6f, cx + hw, cy + hh, cx - hw, cy + hh, cx - hw, cy - hh + r * .6f };
    { float q[12]; for (int k = 0; k < 6; k++) { q[2 * k] = cx + (s[2 * k] - cx) * (1 + 6 / w); q[2 * k + 1] = s[2 * k + 1] + (s[2 * k + 1] > cy ? 1.5f : -1.5f); } fx_poly(q, 6, fx_dim(body, .3f)); }
    fx_poly(s, 6, body);
    { const float t[8] = { cx - hw + r, cy - hh, cx + hw - r, cy - hh, cx + hw - r * 1.2f, cy - hh + 2.5f, cx - hw + r * 1.2f, cy - hh + 2.5f }; fx_poly(t, 4, hi); }
    for (int k = 0; k < 4; k++) for (int e = -1; e <= 1; e += 2) { float x = cx + e * (hw - w * .035f - k * w * .025f); fx_skew(x - 1, cy - hh * .35f, x + 1, cy + hh * .8f, 0, dk); }
    float lw = w * .72f, lh = hh * 2 * .80f, lx = cx - lw / 2, ly = cy - hh + hh * 2 * .11f;
    ui_components_box_draw(lx - 2, ly - 1, lx + lw + 2, ly + lh + 1, dk);
    if (!img) { ui_components_box_draw(lx, ly, lx + lw, ly + lh, RGB(0x40, 0x40, 0x4C)); return; }
    /* the middle of the cover, cropped to the label's shape */
    float ph = (img->height < 90 && img->width > 100) || (insp_is_hero && insp_boxart && img == insp_boxart->image) ? 2 : 1, want = lw / (lh * 2), iw = img->width, ih = img->height * ph, uw = iw, uh = iw / want;
    if (uh > ih) { uh = ih; uw = ih * want; }
    int s0 = (iw - uw) / 2, t0 = (ih - uh) * .35f / ph, sw = uw, sh = uh / ph; if (sw < 1 || sh < 1) return;
    rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR);
    rdpq_tex_blit(img, lx, ly, &(rdpq_blitparms_t){ .s0 = s0, .t0 = t0, .width = sw, .height = sh, .scale_x = lw / sw, .scale_y = lh / sh });
    rdpq_mode_pop();
}

/* ======================================================================================
   MOVING SCREENSHOTS. A second after the cursor rests on a game that has a small clip, the
   still starts to play. Silent; loops. One decoder, closed on every move.
   ====================================================================================== */
static video_t *lv_v = NULL; static int lv_fav = -1, lv_miss = -1; static uint32_t lv_next = 0, lv_t0 = 0; static video_info_t lv_info; static bool lv_have = false;
/* CLIPS PLAY FROM THE CARTRIDGE'S OWN MEMORY. On an EverDrive V-series the console reads the card byte by
   byte (~200 KB/s): every refill of the decoder's buffer froze the picture for 0.6 s. The cart can copy card -> its
   ROM memory by itself, quickly (that is how games load), so a clip is copied there first, a piece per frame, and
   played as "clip:/<name>". The menu sits in the first 2 MB; games overwrite this area when they load. */
#define CF_BASE 0x03000000u                 /* 48 MB in */
#define CF_MAX  (12u * 1024 * 1024)
#define CF_STEP (64u * 1024)
extern int cart_type;                       /* libcart: 2 = EverDrive V-series */
static char cf_name[100] = ""; static uint32_t cf_size = 0, cf_got = 0, cf_t0 = 0; static bool cf_busy = false, cf_ok = false; static struct { uint32_t pos; bool used; } cf_h[2];
/* Reads from cart memory. The PI can only copy to an 8-byte aligned place in RAM from an even address, and the decoder
   asks for any place and length (v40 stopped the console on that), so whatever does not line up goes through bb. */
static uint32_t cf_pi = 0x10000000u + CF_BASE;
static void cf_get(uint8_t *d, uint32_t at, int n) {
    static uint8_t bb[4096 + 16] __attribute__((aligned(16)));
    while (n > 0) {
        uint32_t pi = cf_pi + at; int k;
        if (!((uint32_t)d & 15) && !(pi & 1) && n >= 16) {
            k = n & ~15; data_cache_hit_writeback_invalidate(d, k); dma_read_raw_async(d, pi, k); dma_wait();
        } else {
            int odd = pi & 1; k = n > 4096 ? 4096 : n; int len = (k + odd + 15) & ~15;
            data_cache_hit_writeback_invalidate(bb, sizeof bb); dma_read_raw_async(bb, pi - odd, len); dma_wait(); memcpy(d, bb + odd, k);
        }
        d += k; at += k; n -= k;
    }
}
#ifdef EMU_SD
/* the emulator has no card and no cart memory: the clip is already in the ROM, and cf_get reads it from there */
static void cf_test(int fd) {               /* every kind of position and length, compared with an ordinary read */
    static uint8_t a[9100] __attribute__((aligned(16))), b[9100]; uint32_t r = 12345; int bad = 0;
    for (int k = 0; k < 400; k++) {
        r = r * 1103515245u + 12345u; int off = (r >> 8) & 31, n = k & 1 ? 1 + ((r >> 16) & 63) : 1 + ((r >> 14) % 9000);
        r = r * 1103515245u + 12345u; uint32_t at = (r >> 4) % (cf_size - n);
        memset(a, 0xA5, sizeof a); data_cache_hit_writeback_invalidate(a, sizeof a); lseek(fd, at, SEEK_SET); if (read(fd, b, n) != n) bad++;
        cf_get(a + off, at, n); if (memcmp(a + off, b, n)) bad++;
        for (int j = 0; j < off; j++) if (a[j] != 0xA5) { bad++; break; }
        for (int j = off + n; j < (int)sizeof a; j++) if (a[j] != 0xA5) { bad++; break; }
    }
    debugf("[CLIP] read test: %d bad of 400\n", bad);
}
static bool cf_src_open(const char *p) {
    static bool tested = false; char q[120]; const char *r = strip_fs_prefix((char *)p); while (*r == '/') r++; snprintf(q, sizeof q, "emu-sd/%s", r);
    int fd = open(p, O_RDONLY); if (fd < 0) return false;
    cf_size = lseek(fd, 0, SEEK_END); cf_pi = dfs_rom_addr(q); if (cf_pi && !tested) { tested = true; cf_test(fd); }
    close(fd); return cf_pi != 0; }
static bool cf_src_step(uint32_t n) { return true; }
static void cf_src_close(void) { }
static bool cf_wanted(void) { return true; }
#else
static FIL cf_fil;
static bool cf_src_open(const char *p) { if (f_open(&cf_fil, strip_fs_prefix((char *)p), FA_READ) != FR_OK) return false; cf_size = f_size(&cf_fil); fatfs_fix_file_size(&cf_fil); return true; }
static bool cf_src_step(uint32_t n) { UINT br = 0; n = (n + 511) & ~511u; return f_read(&cf_fil, (void *)(0xB0000000u + CF_BASE + cf_got), n, &br) == FR_OK && br == n; }
static void cf_src_close(void) { f_close(&cf_fil); }
static bool cf_wanted(void) { return cart_type == 2; }
#endif
static void *cf_open(char *name, int flags) { for (int k = 0; k < 2; k++) if (cf_ok && !cf_h[k].used) { cf_h[k].used = true; cf_h[k].pos = 0; return &cf_h[k]; } return NULL; }
static int cf_read(void *h, uint8_t *d, int n) { uint32_t *p = &((typeof(&cf_h[0]))h)->pos; if (*p >= cf_size) return 0; if (n > (int)(cf_size - *p)) n = cf_size - *p; if (n > 0) { cf_get(d, *p, n); *p += n; } return n; }
static int cf_lseek(void *h, int off, int dir) { uint32_t *p = &((typeof(&cf_h[0]))h)->pos; int v = dir == SEEK_SET ? off : dir == SEEK_CUR ? (int)*p + off : (int)cf_size + off; if (v < 0) v = 0; if (v > (int)cf_size) v = cf_size; *p = v; return v; }
static int cf_fstat(void *h, struct stat *st) { memset(st, 0, sizeof *st); st->st_mode = S_IFREG; st->st_size = cf_size; return 0; }
static int cf_close(void *h) { ((typeof(&cf_h[0]))h)->used = false; return 0; }
static filesystem_t cf_fs = { .open = cf_open, .read = cf_read, .lseek = cf_lseek, .fstat = cf_fstat, .close = cf_close };
static void cf_drop(void) { if (cf_busy) { cf_src_close(); cf_busy = false; } if (!cf_ok) cf_name[0] = 0; }   /* stop copying; a finished clip stays */
/* one step of copying p; 1 = ready to play, 0 = still copying, -1 = play it from the card instead */
static int cf_step(const char *p) {
    static bool on = false;
    if (!cf_wanted()) return -1;
    if (strcmp(cf_name, p)) {
        cf_drop(); if (cf_h[0].used || cf_h[1].used) return -1;
        cf_ok = false; cf_got = 0; snprintf(cf_name, sizeof cf_name, "%s", p); cf_t0 = get_ticks_ms();
        if (!cf_src_open(p)) { cf_name[0] = 0; return -1; }
        cf_busy = true; if (!cf_size || cf_size > CF_MAX) { cf_drop(); return -1; }
        if (!on) { attach_filesystem("clip:/", &cf_fs); on = true; }
    }
    if (cf_ok) return 1;
    uint32_t n = cf_size - cf_got; if (n > CF_STEP) n = CF_STEP;
    if (!cf_src_step(n)) { debugf("[CLIP] copy failed\n"); cf_drop(); return -1; }
    cf_got += n; if (cf_got < cf_size) return 0;
    { uint8_t h[4]; cf_get(h, 0, 4);          /* every clip starts with the MPEG-1 sequence header */
      if (h[0] || h[1] || h[2] != 1 || h[3] != 0xB3) { debugf("[CLIP] bad copy\n"); cf_drop(); return -1; } }
    cf_src_close(); cf_busy = false; cf_ok = true; debugf("[CLIP] %s in cart memory, %d ms\n", p, (int)(get_ticks_ms() - cf_t0));
    return 1;
}
static bool vid_codec = false;
static void vid_codec_init(void) { if (!vid_codec) { video_register_codec(&mpeg1_codec); vid_codec = true; } }
static void lv_stop(void) {
    if (!lv_v) return;
    rspq_wait(); video_close(lv_v); yuv_close(); lv_v = NULL; lv_fav = -1; lv_have = false;
}
/* draws the current game's clip into the box (screen units); false = no clip (yet), draw the still */
static bool lv_draw(menu_t *menu, float x, float y, float w, float h) {
#ifdef EMU_NO_CLIPS
    return false;                                              /* for pictures of the menu without game footage */
#endif
    int fi = fav_indices[sel_fav];
    static int lv_try = 0, lv_last = -1; static uint32_t lv_wait = 0;
    if (lv_last != fi) { lv_last = fi; lv_try = 0; lv_wait = 0; if (!lv_v) cf_drop(); }
    if (lv_v && lv_fav != fi) lv_stop();
    if (!lv_v) {
        if (lv_miss == fi || get_ticks_ms() < lv_wait || fx_since() < 900 || car_settle_frames <= CAR_SETTLE || tm_active) return false;
        char p[80]; const char *gc = fav_art_code(fi); lv_miss = fi;
        if (!gc[0]) return false;
        snprintf(p, sizeof p, "%s/menu/video/%.4ss.m1v", menu->storage_prefix, gc);
        if (cf_name[0] ? strcmp(cf_name, p) != 0 : true) if (!file_exists(p)) return false;
        int cs = cf_step(p); if (cs == 0) { lv_miss = -1; return false; }        /* the still stays up while it copies */
        if (cs == 1) snprintf(p, sizeof p, "clip:/s.m1v");
        void *room = malloc(260 * 1024); if (!room) { debugf("[CLIP] no room\n"); if (lv_try++ < 3) { lv_miss = -1; lv_wait = get_ticks_ms() + 1500; } return false; }   /* covers may still be loading: try again shortly */ free(room);
        vid_codec_init(); yuv_init();
        lv_v = video_open(p, &(video_parms_t){ .buffered_pics = 0 });
        if (!lv_v) { yuv_close(); return false; }
        lv_info = video_get_info(lv_v); lv_fav = fi; lv_next = lv_t0 = get_ticks_ms(); lv_have = false; lv_miss = -1;
        { heap_stats_t hs; sys_get_heap_stats(&hs); debugf("[CLIP] %.4s %dx%d free %dK\n", gc, lv_info.width, lv_info.height, (hs.total - hs.used) / 1024); }
    }
    uint32_t now = get_ticks_ms();
    if (now >= lv_next || !lv_have) {
        if (!video_next_frame(lv_v)) { video_rewind(lv_v); if (!video_next_frame(lv_v)) { lv_stop(); lv_miss = fi; return false; } }
        lv_have = true; lv_next += 66 /* small clips: 15 pictures a second */; if (now > lv_next + 200) lv_next = now;
    }
    yuv_frame_t fr = video_get_frame(lv_v);
    rdpq_mode_push();
        yuv_tex_blit(&fr, x, y, &(rdpq_blitparms_t){ .scale_x = w / lv_info.width, .scale_y = h / lv_info.height }, &lv_info.colorspace);
    rdpq_mode_pop();
    if (now - lv_t0 < 300) t_shade(x, y, x + w, y + h, RGBA32(0xFF, 0xFF, 0xFF, 0xB0 - (int)(0xB0 * (now - lv_t0) / 300)));   /* the picture "switches on" */
    return true;
}

/* ======================================================================================
   THE BACK OF THE BOX (C-Left). The box turns round; beside it: About, Controls, Tips.
   ====================================================================================== */
static bool bk_on = false, bk_out = false; static int bk_page = 0, bk_fav = -1; static uint32_t bk_t0 = 0, bk_pt = 0;
static component_boxart_t *bk_pic = NULL; static char bk_text[2400]; static char *bk_ctl = NULL, *bk_tip = NULL;
/* The box itself, now: Showcase keeps no covers, and a 4 MB console may not have this one yet. */
/* the selected game's cover as the theme shows it: Japan Box has its own Japanese one */
static surface_t *sel_front(float *ar) {
    int fi = fav_indices[sel_fav];
    if (insp_is_hero && insp_boxart_fav == fi && insp_boxart && !insp_boxart->loading && insp_boxart->image) { surface_t *s = insp_boxart->image; *ar = (float)s->width / (s->height * 2); return s; }
    surface_t *s = fx_cover(sel_fav); *ar = s ? fx_ar(s) : 1.4f; return s;
}
static void sel_cover_now(menu_t *menu, int fi) {
    if (insp_is_hero && insp_boxart_fav == fi && insp_boxart && !insp_boxart->loading && insp_boxart->image) return;
    if (boxart_cache[fi] || !fav_entry_cache[fi].game_code[0]) return;
    if (!art_can_fit()) { rspq_wait(); gm_free_inspect_boxart(); }
    if (art_can_fit()) gm_load_boxart(menu, fi);
}
static bool bk_wait = false; static uint32_t bk_t1 = 0;      /* the back still has to be read; when the turn starts */
static void bk_load(void) {
    if (!bk_wait || (!boxart_cache[bk_fav] && !boxart_cache_attempted[bk_fav] && !(insp_is_hero && insp_boxart) && get_ticks_ms() - bk_t0 < 700) || !art_can_fit()) return;      /* front cover first */
    bk_wait = false; bk_t1 = get_ticks_ms(); bk_pic = ui_components_boxart_load_pak_type(fav_art_code(bk_fav), 1);
}
static void bk_open(menu_t *menu) {
    if (fav_count <= 0 || bk_on) return;
    lv_stop();
    bk_on = true; bk_out = false; bk_page = 0; bk_fav = fav_indices[sel_fav]; bk_t0 = bk_pt = get_ticks_ms(); bk_ctl = bk_tip = NULL;
    const char *gc = fav_art_code(bk_fav);
    sel_cover_now(menu, bk_fav);
    if (gc[0] && !art_can_fit()) { rspq_wait(); gm_free_inspect_boxart(); sel_cover_now(menu, bk_fav); }       /* 4 MB: the big picture makes room for the back */
    bk_wait = gc[0] != 0; bk_t1 = bk_t0; bk_load();
    const gi_rec_t *r = gi_sel(menu); FILE *f = r && r->len ? fopen(gi_path, "rb") : NULL;
    if (f) {
        int n = r->len < sizeof bk_text - 1 ? r->len : (int)sizeof bk_text - 1;
        if (fseek(f, r->off, SEEK_SET) == 0 && (n = fread(bk_text, 1, n, f)) > 0) { bk_text[n] = 0; bk_ctl = bk_text; char *q = strchr(bk_text, '\f'); if (q) { *q = 0; bk_tip = q + 1; } }
        fclose(f);
    }
    sound_play_effect(SFX_ENTER);
}
static void bk_free(void) { if (bk_pic) { ui_components_boxart_free(bk_pic); bk_pic = NULL; } bk_on = false; }
static int bk_pages(void) { return bk_ctl && bk_tip ? 3 : 1; }
static bool la_start(menu_t *menu, int fi);
static void bk_process(menu_t *menu) {
    if (bk_out) { if (get_ticks_ms() - bk_t0 > 420) bk_free(); return; }
    bk_load();
    if (get_ticks_ms() - bk_t0 < 250) return;
    if (menu->actions.enter || menu->actions.settings) { bk_free(); la_start(menu, fav_indices[sel_fav]); return; }
    if (menu->actions.back || menu->actions.flip || menu->actions.options) { bk_out = true; bk_t0 = get_ticks_ms(); sound_play_effect(SFX_EXIT); return; }
    int d = menu->actions.go_left ? -1 : menu->actions.go_right || menu->actions.lz_context || menu->actions.alt ? 1 : 0, n = bk_pages();
    if (d && n > 1 && !menu->actions.star) { bk_page = (bk_page + d + n) % n; bk_pt = get_ticks_ms(); sound_play_effect(SFX_CURSOR); }
}
/* Text broken into lines once per page and drawn line by line: t_para's rows are too far apart for a manual page. */
static struct { const char *p; short n; } bk_ln[26]; static int bk_nl = 0; static const char *bk_lt = NULL; static uint32_t bk_lk = 0; static int bk_cut = -1;   /* bk_cut: a line that needs dots */
static int bk_wrap(const char *s, int w, int first, int max) {   /* appends the lines of s; returns the new count */
    int n = first;
    while (*s && n < first + max && n < 26) {
        const char *e = s, *best = s; bool cutoff = false;
        while (*e) { const char *q = e; while (*q == ' ') q++; while (*q && *q != ' ') q++; if (fx_wn(t_fs, s, q - s) > w && best != s) { cutoff = true; break; } best = e = q; }
        (void)cutoff; bk_ln[n].p = s; bk_ln[n].n = best - s; n++; s = best; while (*s == ' ') s++;
    }
    if (*s) {                                                   /* too long: stop at the last whole sentence, else at a word with dots */
        int m = n, l = m > first ? bk_ln[m - 1].n : 0; const char *q = m > first ? bk_ln[m - 1].p : s;
        while (m > first && !(l > 0 && q[l - 1] == '.')) { if (l > 0) l--; else if (--m > first) { q = bk_ln[m - 1].p; l = bk_ln[m - 1].n; } }
        if (m > first && n - m < 3) { n = m; bk_ln[n - 1].n = l; }
        else if (n > first) { bk_cut = n - 1; while (bk_ln[n - 1].n > 0 && fx_wn(t_fs, bk_ln[n - 1].p, bk_ln[n - 1].n) > w - 16) { int q2 = bk_ln[n - 1].n - 1; while (q2 > 0 && bk_ln[n - 1].p[q2] != ' ') q2--; bk_ln[n - 1].n = q2; } }
    }
    return n;
}
/* icon + words, wrapping onto a second row; returns nothing */
static void bk_badges(const gi_rec_t *r, int x0, int y, int xmax, color_t c, color_t dim) {
    if (!r) return;
    char b[24]; int x = x0;
    snprintf(b, sizeof b, r->players > 1 ? "1-%d players" : "1 player", r->players);
    x = bdg_people(x, y, r->players > 4 ? 4 : r->players, c); t_text(t_fs, x, y, 0, ALIGN_LEFT, dim, T_NONE, b); x += p_text_w(t_fs, b) + 16;
    #define BK_ROOM(W) if (x + (W) > xmax) { x = x0; y += 14; }
    if (r->flags & GI_RUMBLE) { BK_ROOM(26 + 60); x = bdg_rumble(x, y, c); t_text(t_fs, x, y, 0, ALIGN_LEFT, dim, T_NONE, "Rumble"); x += p_text_w(t_fs, "Rumble") + 16; }
    if (r->flags & (GI_EXP | GI_EXPREQ)) { const char *s = (r->flags & GI_EXPREQ) ? "Needs Expansion Pak" : "Expansion Pak"; int w = p_text_w(t_fs, s); BK_ROOM(21 + w); x = bdg_exp(x, y, c, r->flags & GI_EXPREQ); t_text(t_fs, x, y, 0, ALIGN_LEFT, dim, T_NONE, s); x += w + 16; }
    if (r->flags & GI_CPAK) { int w = p_text_w(t_fs, "Controller Pak"); BK_ROOM(19 + w); x = bdg_cpak(x, y, c); t_text(t_fs, x, y, 0, ALIGN_LEFT, dim, T_NONE, "Controller Pak"); }
}
static void bk_draw(menu_t *menu, const color_t pal[6]) {   /* panel, ink, dim, accent, accent ink, edge */
    int fi = bk_fav; uint32_t t = get_ticks_ms() - bk_t0; float far; surface_t *front = sel_front(&far), *back = bk_pic && !bk_pic->loading ? bk_pic->image : NULL;
    color_t K = fx_avg(front, RGB(0x60, 0x70, 0xB0));
    fx_grad(0, 0, 640, 240, fx_dim(K, .10f), fx_dim(K, .50f));
    { color_t L = K; L.a = 0x30; fx_oval(130, 184, 120, 13, L); }
    float open = bk_out ? fx_ease(t, 420) : 1 - fx_ease(get_ticks_ms() - bk_t1, 650), w, h;
    float yaw = .35f + (3.14159f - .35f + .22f + .05f * sinf(get_ticks_ms() * .0011f)) * (back || !front ? open : 0);
    bool rear = back && yaw > 1.5708f; surface_t *img = rear ? back : front;
    fx_fit(front ? far : back ? fx_ar(back) : 1.4f, 184, 132, &w, &h);
    if (rear) { float bw, bh; fx_fit(fx_ar(back), 184, 132, &bw, &bh); w = bw; h = bh; }
    if (img) fx_box(img, 130, 106, w, h, rear ? yaw - 3.14159f : yaw, .04f, 0, 1, true);
    float slide = bk_out ? 1 - open : fx_ease(t > 150 ? t - 150 : 0, 380);
    int ox = (int)(400 * slide), x0 = 246 + ox, x1 = 610 + ox, y0 = 26, y1 = 201;
    t_rshade(x0 + 4, y0 + 3, x1 + 4, y1 + 3, 8, RGBA32(0, 0, 0, 0x80)); t_rshade(x0 - 2, y0 - 1, x1 + 2, y1 + 1, 9, pal[5]); t_rshade(x0, y0, x1, y1, 8, pal[0]);
    static const char *const tab[3] = { "ABOUT", "CONTROLS", "TIPS" }; int n = bk_pages(), tx = x0 + 12;
    for (int k = 0; k < n; k++) { int tw = p_text_w(FNT_HEAD, tab[k]); if (k == bk_page) p_rbox(tx - 2, y0 + 6, tx + tw + 14, y0 + 21, 8, pal[3]); fx_put(FNT_HEAD, tx + 6, y0 + 17, k == bk_page ? pal[4] : pal[2], tab[k], strlen(tab[k])); tx += tw + 26; }
    int in = (int)(16 * fx_ease(get_ticks_ms() - bk_pt, 220));
    rdpq_set_scissor(x0 < 639 ? x0 : 639, y0, x1 < 640 ? x1 : 640, y1);
    static int tl[4]; const char *src = bk_page == 0 ? t_desc() : bk_tip;
    if (bk_page != 1 && (bk_lt != src || bk_lk != bk_pt)) {
        bk_lt = src; bk_lk = bk_pt; bk_nl = 0; bk_cut = -1;
        if (bk_page == 0) bk_nl = bk_wrap(src[0] ? src : "No description for this one yet.", 334, 0, 7);
        else {
            static char tip[3][200];
            for (int per = 5; per >= 3; per--) {                /* as many lines per tip as the panel can hold (9 in all) */
                int k = 0; bk_nl = 0; bk_cut = -1;
                for (const char *p = bk_tip; p && *p && k < 3; k++) { const char *e = strchr(p, '\n'); int l = e ? (int)(e - p) : (int)strlen(p); snprintf(tip[k], sizeof tip[k], "%.*s", l, p); p = e ? e + 1 : NULL; tl[k] = bk_nl; bk_nl = bk_wrap(tip[k], 304, bk_nl, per); }
                while (k < 4) tl[k++] = bk_nl;
                if (bk_nl <= 9) break;
            }
        }
    }
    if (bk_page == 0) {
        for (int k = 0; k < bk_nl; k++) fx_put(t_fs, x0 + 16 + in, y0 + 37 + k * 15, pal[1], bk_ln[k].p, bk_ln[k].n);
        if (bk_cut >= 0) fx_put(t_fs, x0 + 18 + in + fx_wn(t_fs, bk_ln[bk_cut].p, bk_ln[bk_cut].n), y0 + 37 + bk_cut * 15, pal[1], "...", 3);
        bk_badges(gi_sel(menu), x0 + 16 + in, y1 - 23, x1 - 8, pal[3], pal[2]);
    } else if (bk_page == 1) {
        int y = y0 + 38, lw = 40; char ln[96];
        for (const char *p = bk_ctl; p && *p; ) {               /* the button column is as wide as its longest name */
            const char *e = strchr(p, '\n'), *c = strstr(p, ": "); if (c && (!e || c < e)) { int q = fx_wn(t_fs, p, c - p); if (q > lw) lw = q; } p = e ? e + 1 : NULL;
        }
        if (lw > 134) lw = 134;
        for (const char *p = bk_ctl; p && *p && y < y1; y += 16) {
            const char *e = strchr(p, '\n'); int l = e ? (int)(e - p) : (int)strlen(p); snprintf(ln, sizeof ln, "%.*s", l, p); p = e ? e + 1 : NULL;
            char *c = strstr(ln, ": "); if (c) *c = 0;
            t_text(t_fs, x0 + 16 + in, y, lw + 2, ALIGN_LEFT, pal[3], T_NONE, ln);
            if (c) t_text(t_fs, x0 + 28 + lw + in, y, x1 - x0 - 34 - lw, ALIGN_LEFT, pal[1], T_NONE, c + 2);
        }
    } else for (int k = 0, y = y0 + 38; k < 3; k++) {
        if (tl[k] == tl[k + 1]) continue;
        char nn[2] = { '1' + k, 0 }; fx_put(FNT_DISPM, x0 + 16 + in, y + 3, pal[3], nn, 1);
        for (int q = tl[k]; q < tl[k + 1]; q++, y += 14) { fx_put(t_fs, x0 + 42 + in, y, pal[1], bk_ln[q].p, bk_ln[q].n); if (q == bk_cut) fx_put(t_fs, x0 + 44 + in + fx_wn(t_fs, bk_ln[q].p, bk_ln[q].n), y, pal[1], "...", 3); }
        y += 7;
    }
    rdpq_set_scissor(0, 0, 640, 240);
    int xe; grid_entry_t *ec = &fav_entry_cache[fi];
    fx_title(FNT_DISPM, 40, 218, 290, 1, 20, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), RGBA32(0, 0, 0, 0xFF), car_title(menu, ec, fi), &xe);
    fx_btns(606, 218, n > 1 ? "A:PLAY|>:PAGE|B:BACK" : "A:PLAY|B:BACK", RGB(0x28, 0x58, 0xE0), RGB(0xFF, 0xFF, 0xFF), RGB(0x50, 0x50, 0x5C), RGB(0xFF, 0xFF, 0xFF), RGB(0xFF, 0xFF, 0xFF));
}

/* ======================================================================================
   LAUNCH ANIMATION. The box comes forward, its lid opens, the cartridge rises out, drops
   into the console and the game starts. About 1.5 s; any button skips it.
   ====================================================================================== */
#define LA_MS 1550
static bool la_on = false; static uint32_t la_t0 = 0; static int la_fav = -1;
static bool la_start(menu_t *menu, int fi) {
    if (la_on) return true;
    if (menu->settings.theme == 7) { sound_play_effect(SFX_LAUNCH); launch_favorite(menu, fi, true); return true; }
    lv_stop(); sel_cover_now(menu, fi); la_on = true; la_t0 = get_ticks_ms(); la_fav = fi; sound_music_level(0.25f); sound_play_effect(SFX_LAUNCH);
    return true;
}
static bool la_dark(void) { return get_ticks_ms() - la_t0 > 260; }   /* the theme underneath is covered */
static bool la_process(menu_t *menu) {
    if (!la_on) return false;
    uint32_t t = get_ticks_ms() - la_t0;
    if (la_fav < 0) { if (t > LA_MS + 1500) la_on = false; return true; }      /* handed over: stay black until the loader has the screen */
    bool skip = t > 200 && (menu->actions.enter || menu->actions.settings || menu->actions.back);
    if (t >= LA_MS || skip) { int fi = la_fav; la_fav = -1; if (skip) la_t0 = get_ticks_ms() - LA_MS; launch_favorite(menu, fi, true); if (menu->next_mode == MENU_MODE_GAMES_GRID) la_on = false; }
    return true;
}
static float la_k(uint32_t t, int a, int b) { return t <= (uint32_t)a ? 0 : t >= (uint32_t)b ? 1 : (float)(t - a) / (b - a); }
static float la_s(float k) { return k * k * (3 - 2 * k); }
static void la_draw(menu_t *menu) {
    uint32_t t = get_ticks_ms() - la_t0; float ar; surface_t *img = sel_front(&ar); color_t K = fx_avg(img, RGB(0x50, 0x70, 0xD0));
    float in = la_s(la_k(t, 0, 260));
    fx_grad(0, 0, 640, 240, (color_t){ K.r / 12, K.g / 12, K.b / 12, (int)(255 * in) }, (color_t){ K.r / 3, K.g / 3, K.b / 3, (int)(255 * in) });
    float w, h; fx_fit(ar, 250, 120, &w, &h); float g = .75f + .25f * in; w *= g; h *= g;
    float drop = la_k(t, 820, 1080), by = 128 + 190 * drop * drop, lid = la_s(la_k(t, 240, 460)), rise = la_s(la_k(t, 420, 800)), sink = la_k(t, 1130, 1290), cw = 210;
    float cy = by - h / 2 + 34 - rise * 78 - 0; if (drop > 0) cy = 128 - h / 2 + 34 - 78 + (84 - (128 - h / 2 + 34 - 78)) * la_s(drop);
    if (sink > 0) cy = 84 + 74 * sink * sink;
    float hit = la_k(t, 1290, 1420), jolt = t > 1290 && t < 1400 ? 2 * sinf((t - 1290) * .12f) : 0;
    /* the console slides up from below */
    float up = la_s(la_k(t, 880, 1120)), top = 250 - 82 * up + jolt;
    if (t > 400) {
        rdpq_set_scissor(0, 0, 640, drop > 0 ? (int)(top < 240 ? (top < 1 ? 1 : top + 3) : 240) : (int)(by - h / 2 + 2 < 1 ? 1 : by - h / 2 + 2));
        fx_cart(img, 320, cy, cw, RGB(0x8E, 0x8E, 0x96)); rdpq_set_scissor(0, 0, 640, 240);
    }
    if (drop < 1) {
        /* lid: the top flap swings up and back */
        if (lid > 0) { float a = lid * 2.2f, fy = by - h / 2, up_ = sinf(a) * 24, wd = cosf(a) * 10; const float p[8] = { 320 - w / 2, fy, 320 + w / 2, fy, 320 + w / 2 + wd, fy - up_, 320 - w / 2 - wd, fy - up_ };
            if (rise < .05f || 1) { fx_poly(p, 4, fx_dim(K, .55f)); const float q[8] = { 320 - w / 2 + 5, fy - 1, 320 + w / 2 - 5, fy - 1, 320 + w / 2 + wd - 5, fy - up_ + 1.5f, 320 - w / 2 - wd + 5, fy - up_ + 1.5f }; fx_poly(q, 4, RGB(0xD8, 0xD0, 0xC0)); }
            if (rise > 0) { rdpq_set_scissor(0, 0, 640, fy + 2 < 1 ? 1 : (int)fy + 2); fx_cart(img, 320, cy, cw, RGB(0x8E, 0x8E, 0x96)); rdpq_set_scissor(0, 0, 640, 240); } }
        if (img) fx_box(img, 320, by, w, h, .30f * (1 - in), 0, 0, 1, false); else p_rbox(320 - w / 2, by - h / 2, 320 + w / 2, by + h / 2, 4, fx_dim(K, .5f));
    }
    if (up > 0) {   /* console: charcoal shell, slot, the four-colour jewel */
        const float b[8] = { 96, top + 22, 544, top + 22, 600, 262, 40, 262 }; fx_poly(b, 4, RGB(0x2A, 0x2A, 0x30));
        const float c[8] = { 150, top, 490, top, 544, top + 22, 96, top + 22 }; fx_poly(c, 4, RGB(0x44, 0x44, 0x4C));
        const float s[8] = { 202, top + 3, 438, top + 3, 446, top + 11, 194, top + 11 }; fx_poly(s, 4, RGB(0x0C, 0x0C, 0x10));
        const color_t C[4] = { RGB(0x18, 0x40, 0xE0), RGB(0x10, 0xA0, 0x40), RGB(0xFF, 0xC4, 0x00), RGB(0xF0, 0x24, 0x24) };
        for (int k = 0; k < 4; k++) ui_components_box_draw(296 + k * 12, top + 36, 306 + k * 12, top + 41, hit > 0 ? C[k] : fx_dim(C[k], .35f));
        ui_components_box_draw(470, top + 36, 484, top + 40, hit > 0 ? RGB(0xFF, 0x30, 0x20) : RGB(0x50, 0x18, 0x14));   /* power light */
        if (sink > 0) { rdpq_set_scissor(0, 0, 640, (int)(top + 8 > 239 ? 239 : top + 8)); fx_cart(img, 320, cy, cw, RGB(0x8E, 0x8E, 0x96)); rdpq_set_scissor(0, 0, 640, 240); fx_skew(194, top + 9, 446, top + 11, 0, RGB(0x44, 0x44, 0x4C)); }
    }
    if (hit > 0) { color_t L = RGB(0xFF, 0xFF, 0xFF); L.a = (int)(200 * (1 - hit)); if (L.a > 4) fx_grad(0, 0, 640, 240, RGBA32(L.r, L.g, L.b, 0), L); }
    float out = la_k(t, 1400, LA_MS - 30); if (out > 0) t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, (int)(255 * out)));
}
