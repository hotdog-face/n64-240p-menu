/* ==================================================================
   v38 features, part 2: the "Surprise me" machine and three themes.
   Needs tm_pals (included after it).
   ================================================================== */

/* ---------- SURPRISE ME (Z): pick how many play, what kind, how long; the names spin like a reel ---------- */
static bool sp_on = false; static int sp_row = 3, sp_players = 0, sp_kind = 0, sp_time = 0, sp_n = 0; static uint32_t sp_roll = 0, sp_open_t = 0; static int sp_pick = -1; static uint16_t *sp_list = NULL; static uint32_t sp_seed = 1;
#define SP_ROLL_MS 1500
static const char *const sp_plab[] = { "Any", "1 player", "2 players", "3-4 players" };
static const char *const sp_tlab[] = { "Any", "A quick go", "An hour or so", "A long journey" };
static void sp_filter(menu_t *menu) {
    sp_n = 0; if (!sp_list) return;
    for (int i = 0; i < fav_count; i++) {
        if (i == sel_fav && fav_count > 1) continue;
        const gi_rec_t *r = gi_find(gi_code(menu, fav_indices[i]));
        if (sp_players || sp_kind || sp_time) {
            if (!r) continue;
            if (sp_players == 2 && r->players < 2) continue;
            if (sp_players == 3 && r->players < 3) continue;
            if (sp_kind && r->genre != sp_kind) continue;
            if (sp_time && r->time != sp_time) continue;
        }
        if (r && r->genre == GI_GENRES - 1) continue;              /* never land on a test tool */
        sp_list[sp_n++] = i;
    }
}
static bool sp_open(menu_t *menu) {
    gi_load(menu);
    if (gi_n <= 0) return false;
    if (shelves[active_shelf].on_path >= 2) shelf_cycle(menu, -active_shelf);      /* Continue and Starred are too small: pick from everything */
    if (fav_count < 3) return false;
    if (!(sp_list = malloc(fav_count * sizeof *sp_list))) return false;
    sp_on = true; sp_row = 3; sp_roll = 0; sp_pick = -1; sp_open_t = get_ticks_ms(); sp_seed ^= get_ticks() | 1; sp_filter(menu); lv_stop();
    sound_play_effect(SFX_SETTING);
    return true;
}
static void sp_close(void) { sp_on = false; free(sp_list); sp_list = NULL; }
static uint32_t sp_rand(void) { sp_seed ^= sp_seed << 13; sp_seed ^= sp_seed >> 17; sp_seed ^= sp_seed << 5; return sp_seed; }
static int sp_step(uint32_t t) { float k = (float)t / SP_ROLL_MS; if (k > 1) k = 1; return (int)(22 * (1 - (1 - k) * (1 - k) * (1 - k)) + .001f); }   /* 22 names, slowing down */
static void sp_process(menu_t *menu) {
    if (sp_roll) {
        uint32_t t = get_ticks_ms() - sp_roll; static int last = -1; int s = sp_step(t);
        if (s != last) { last = s; if (t < SP_ROLL_MS) sound_play_effect(SFX_CURSOR); }
        if (t > SP_ROLL_MS + 350) { sel_fav = sp_pick; car_pos = sp_pick; ensure_visible(); sp_close(); sound_play_effect(SFX_GRID_ENTER); }
        return;
    }
    if (menu->actions.back || menu->actions.options) { sp_close(); sound_play_effect(SFX_EXIT); return; }
    if (menu->actions.go_up || menu->actions.go_down) { sp_row = (sp_row + (menu->actions.go_up ? 3 : 1)) % 4; sound_play_effect(SFX_CURSOR); return; }
    int d = menu->actions.go_left ? -1 : menu->actions.go_right ? 1 : 0;
    if (menu->actions.enter && sp_row < 3) d = 1;
    if (d && sp_row < 3) {
        int *v = sp_row == 0 ? &sp_players : sp_row == 1 ? &sp_kind : &sp_time, n = sp_row == 1 ? GI_GENRES - 1 : 4;
        *v = (*v + d + n) % n; sp_filter(menu);
        if (sp_row == 1) for (int g = 0; g < n && *v; g++) {        /* skip kinds nobody on this shelf has */
            bool any = false; for (int i = 0; i < fav_count && !any; i++) { const gi_rec_t *r = gi_find(gi_code(menu, fav_indices[i])); any = r && r->genre == *v; }
            if (any) break;
            *v = (*v + d + n) % n; sp_filter(menu); }
        sound_play_effect(SFX_SETTING); return;
    }
    if (menu->actions.lz_context || menu->actions.settings || menu->actions.enter) {
        if (!sp_n) { sound_play_effect(SFX_ERROR); return; }
        sp_pick = sp_list[sp_rand() % sp_n]; sp_roll = get_ticks_ms(); sound_play_effect(SFX_ENTER);
    }
}
static void sp_draw(menu_t *menu) {
    const tm_pal_t *p = &tm_pals[menu->settings.theme];
    float in = fx_ease(get_ticks_ms() - sp_open_t, 220); t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, 0x88));
    const int x0 = 130, x1 = 510, y0 = 34 + (int)(-60 * in), y1 = y0 + 172;
    t_rshade(x0 + 4, y0 + 4, x1 + 4, y1 + 4, 8, RGBA32(0, 0, 0, 0x90)); t_rshade(x0 - 2, y0 - 2, x1 + 2, y1 + 2, 9, p->edge); t_rshade(x0, y0, x1, y1, 8, p->panel);
    fx_put(FNT_DISPM, x0 + 18, y0 + 24, p->ink, "Surprise me", 11);
    char b[64]; snprintf(b, sizeof b, sp_n == 1 ? "1 game" : "%d games", sp_n); fx_put(FNT_LIST, x1 - 18 - p_text_w(FNT_LIST, b), y0 + 22, p->dim, b, strlen(b));
    /* the reel */
    int rx0 = x0 + 16, rx1 = x1 - 16, ry0 = y0 + 32, ry1 = y0 + 88; p_rbox(rx0, ry0, rx1, ry1, 6, RGB(0x10, 0x10, 0x16));
    rdpq_set_scissor(rx0 + 4, ry0 + 2, rx1 - 4, ry1 - 2);
    if (sp_roll) {
        uint32_t t = get_ticks_ms() - sp_roll; float k = (float)t / SP_ROLL_MS; if (k > 1) k = 1; float pos = 22 * (1 - (1 - k) * (1 - k) * (1 - k)); int c = (int)pos;
        for (int q = c - 1; q <= c + 2; q++) {
            int g = q >= 22 ? (q == 22 ? sp_pick : sp_list[(q * 7919 + sp_pick) % sp_n]) : sp_list[((uint32_t)(q + 2) * 2654435761u >> 8) % sp_n];
            char nb[64]; const char *nm = t_row_name(menu, g, nb, sizeof nb); int y = ry0 + 34 + (int)((q - pos) * 24); bool hit = k >= 1 && q == 22;
            if (hit) ui_components_box_draw(rx0 + 4, ry0 + 15, rx1 - 4, ry0 + 41, p->accent);
            const char *dn = p_text_w(FNT_DISPM, nm) <= rx1 - rx0 - 24 ? nm : NULL; int f = dn ? FNT_DISPM : FNT_LIST;
            t_text(f, rx0 + 10, y, rx1 - rx0 - 20, ALIGN_CENTER, hit ? p->accent_ink : RGB(0xFF, 0xFF, 0xFF), T_NONE, nm);
        }
        fx_grad(rx0, ry0, rx1, ry0 + 16, RGBA32(0x10, 0x10, 0x16, 0xFF), RGBA32(0x10, 0x10, 0x16, 0)); fx_grad(rx0, ry1 - 16, rx1, ry1, RGBA32(0x10, 0x10, 0x16, 0), RGBA32(0x10, 0x10, 0x16, 0xFF));
    } else {
        const char *q = sp_n ? "? ? ?" : "No game like that here"; t_text(sp_n ? FNT_DISPM : FNT_LIST, rx0 + 10, ry0 + 34, rx1 - rx0 - 20, ALIGN_CENTER, RGB(0xFF, 0xFF, 0xFF), T_NONE, q);
    }
    rdpq_set_scissor(0, 0, 640, 240);
    const char *lab[4] = { "Players", "Kind", "Time", "Roll!" }, *val[4] = { sp_plab[sp_players], gi_genres[sp_kind], sp_tlab[sp_time], "Z" };
    for (int r = 0; r < 4; r++) {
        int ry = y0 + 96 + r * 18; bool sel = r == sp_row; if (sel) t_rshade(x0 + 8, ry - 1, x1 - 8, ry + 15, 5, p->accent);
        t_text(t_fs, x0 + 20, ry + 11, 0, ALIGN_LEFT, sel ? p->accent_ink : p->ink, T_NONE, lab[r]);
        if (r < 3) snprintf(b, sizeof b, "<  %s  >", val[r]); else snprintf(b, sizeof b, "%s", val[r]);
        t_text(t_fs, x0 + 100, ry + 11, x1 - x0 - 120, ALIGN_RIGHT, sel ? p->accent_ink : p->dim, T_NONE, b);
    }
}

/* 8. ICE BLUE: a paper winter. A coral sun, white peaks, a navy ridge, and the boxes standing on the ice with long flat shadows. */
static void ice_peak(float x, float y, float w, float h, int seed, color_t c, color_t snow) {
    float j = 1.5f * (fx_rnd(seed * 7 + fx_boil()) - .5f), n = w * .12f;
    const float p[6] = { x - w / 2, y, x + n + j, y - h, x + w / 2, y }; fx_poly(p, 3, c);
    const float q[8] = { x + n + j - (w / 2 + n) * .38f, y - h * .62f, x + n + j, y - h, x + n + j + (w / 2 - n) * .38f, y - h * .62f, x + n * .6f, y - h * .50f }; fx_poly(q, 4, snow);
}
static void draw_theme_ice(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since(); float now = get_ticks_ms() * .001f;
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x0C, 0x28, 0x5C), DEEP = RGB(0x10, 0x60, 0xB0), SOFT = RGB(0x2C, 0x60, 0x90), SKY = RGB(0x7C, 0xD0, 0xF0), MID = RGB(0x34, 0x98, 0xD0), CORAL = RGB(0xFF, 0x6C, 0x58), ICE = RGB(0xE8, 0xF8, 0xFF), SH = RGB(0xA4, 0xD8, 0xF0);
    const float fy = 150;
    ui_components_box_draw(0, 0, 640, 240, SKY);
    fx_cut(414, 56 - 5 * fx_ease(t, 400), 78, 39, 24, .04f, 2, 0, CORAL);
    ice_peak(60, 118, 330, 88, 1, MID, WHITE); ice_peak(600, 118, 320, 78, 3, MID, WHITE); ice_peak(330, 118, 420, 98, 2, DEEP, WHITE);
    fx_strip(110, 240, 3, .011f, 2, 5, 4, INK); fx_strip(124, 240, 2, .008f, 0, 4, 8, ICE);
    for (int pass = 0; pass < 2; pass++) for (int k = 3; k >= 0; k--) for (int s = -1; s <= 1; s += 2) {
        if (!k && s > 0) continue;
        int i = sel_fav + s * k; if (i < 0 || i >= fav_count) continue;
        surface_t *g = fx_cover(i); float d = i - car_pos, ad = fabsf(d), f = ad > 1 ? 1 : ad, sg = d < 0 ? -1 : 1, w, h, sc = 1 - .42f * f - (ad > 1 ? .10f * (ad - 1) : 0);
        fx_fit(g ? (float)g->width / g->height : t_aspect(i), 236 * sc, 112 * sc, &w, &h);
        float x = 320 + sg * (f * 188 + (ad > 1 ? (ad - 1) * 104 : 0)), ft = fy - 12 * f - (ad > 1 ? 4 * (ad - 1) : 0);
        if (!pass) { const float p[8] = { x - w * .47f, ft - 1, x + w * .47f, ft - 1, x + w * .47f - 60 * sc, ft + 22 * sc, x - w * .47f - 60 * sc, ft + 22 * sc }; fx_poly(p, 4, SH); continue; }
        if (g) fx_box(g, x, ft - h / 2, w, h, k ? sg * -.30f * f : .20f * sinf(now * .7f), 0, 0, 1, false);
        else if (!k) bold_wait(menu, x, ft - h / 2, w, h, DEEP);
    }
    if (!fx_lite) for (int k = 0; k < 12; k++) { float x = fmodf(k * 131 + 14 * sinf(now * .6f + k), 640), y = fmodf(k * 47 + now * (9 + k % 4 * 4), 124) - 4, r = 4 + k % 3 * 2; if (x > 196 && x < 444 && y > 30) continue; fx_cut(x, y, r, r / 2, 7, .08f, k + 60, 0, WHITE); }   /* snow, never over the art in the middle */
    char b[64], c[24]; int xe;
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 36, INK, u, strlen(u)); }
    bold_count(c, sizeof c); fx_put(FNT_HEAD, 600 - p_text_w(FNT_HEAD, c), 36, INK, c, strlen(c));
    fx_title(FNT_DISP, 40, 203, 560, 1, 28, ALIGN_CENTER, INK, T_NONE, car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 190);
    char yr[8]; t_year(yr, sizeof yr); fx_dev(b, sizeof b, 190); int x = 40;
    fx_put(fx_devf, x, 220, DEEP, b, strlen(b)); x += b[0] ? p_text_w(fx_devf, b) + 10 : 0; fx_put(FNT_HEAD, x, 220, SOFT, yr, strlen(yr)); x += yr[0] ? p_text_w(FNT_HEAD, yr) + 14 : 0;
    bdg_home(menu, x, 220, 408, DEEP);
    fx_btns(602, 220, "A:PLAY|R:MENU", DEEP, WHITE, INK, WHITE, INK);
}

/* 9. ATOMIC PURPLE: an atom in cut paper. The chosen box is the nucleus on a purple blob, thick brushed orbits cross
   behind it, and two solid electrons race round. Lilac, purple, coral and mint, all flat. */
static void at_ring(float cx, float cy, float rx, float ry, float tilt, float wd, color_t c) {   /* rx, ry in square pixels */
    rdpq_mode_push(); fx_flat(c); float cs = cosf(tilt), sn = sinf(tilt); float p[2][2], q[2][2];
    for (int k = 0; k <= 44; k++) {
        float a = k * 6.2831853f / 44;
        for (int s = 0; s < 2; s++) { float x = (rx + s * wd) * cosf(a), y = (ry + s * wd) * sinf(a); q[s][0] = cx + x * cs - y * sn; q[s][1] = cy + (x * sn + y * cs) / 2; }
        if (k) { rdpq_triangle(&TRIFMT_FILL, p[0], p[1], q[1]); rdpq_triangle(&TRIFMT_FILL, p[0], q[1], q[0]); }
        memcpy(p, q, sizeof p);
    }
    rdpq_mode_pop();
}
static void at_electron(float cx, float cy, float rx, float ry, float tilt, float a, color_t c, color_t ink) {
    float x = rx * cosf(a), y = ry * sinf(a), ex = cx + x * cosf(tilt) - y * sinf(tilt), ey = cy + (x * sinf(tilt) + y * cosf(tilt)) / 2;
    fx_cut(ex, ey, 19, 9.5f, 14, .04f, 5, 0, ink); fx_cut(ex, ey, 14, 7, 14, .04f, 6, 0, c);
}
static void draw_theme_atomic(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since(); float now = get_ticks_ms() * .001f;
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x30, 0x0C, 0x68), PUR = RGB(0x7C, 0x3C, 0xDC), LIL = RGB(0xE0, 0xCC, 0xFF), HOT = RGB(0x70, 0xFF, 0xD8), CORAL = RGB(0xFF, 0x70, 0x60), MINT = RGB(0x30, 0xD8, 0xA8);
    const float cx = 320, cy = 100;
    ui_components_box_draw(0, 0, 640, 240, RGB(0xE8, 0xDC, 0xFF));
    fx_cut(596, 14, 120, 60, 20, .10f, 11, 0, MINT); fx_cut(30, 164, 110, 55, 20, .10f, 12, 0, CORAL);         /* scraps in the corners */
    fx_cut(cx, cy, 206 + 14 * fx_ease(t, 420), 92 + 7 * fx_ease(t, 420), 22, .10f, 4, now * .12f, PUR);
    static float ea = 0; ea += .022f + .10f * fx_ease(t, 500);                               /* the electrons speed up when you move */
    at_ring(cx, cy, 240, 76, .38f, 9, INK); at_ring(cx, cy, 240, 76, -.38f, 9, INK);
    at_electron(cx, cy, 244, 80, .38f, ea * fx_dir, MINT, INK); at_electron(cx, cy, 244, 80, -.38f, 2.4f - ea * fx_dir, CORAL, INK);
    for (int k = 2; k >= 0; k--) for (int s = -1; s <= 1; s += 2) {
        if (!k && s > 0) continue;
        int i = sel_fav + s * k; if (i < 0 || i >= fav_count) continue;
        surface_t *g = fx_cover(i); float d = i - car_pos, ad = fabsf(d), f = ad > 1 ? 1 : ad, sg = d < 0 ? -1 : 1, a = ad > 1 ? (ad - 1) * .85f : 0, w, h, sc = 1 - .56f * f - (ad > 1 ? .10f * (ad - 1) : 0);
        fx_fit(g ? (float)g->width / g->height : t_aspect(i), 236 * sc, 118 * sc, &w, &h);
        float x = cx + sg * f * 248 * cosf(a), y = cy + (ad < 1 ? 10 * sinf(ad * 3.1416f) : 0) - 32 * sinf(a) * f;
        if (g) fx_box(g, x, y, w, h, k ? sg * .35f * f : .24f * sinf(now * .9f), 0, 0, 1 - .12f * f, false);
        else if (!k) bold_wait(menu, x, y, w, h, PUR);
    }
    fx_strip(173, 240, 1.5f, .010f, 1, 3, 9, INK);
    char b[64], c[24]; int xe;
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 36, INK, u, strlen(u)); }
    bold_count(c, sizeof c); fx_put(FNT_HEAD, 600 - p_text_w(FNT_HEAD, c), 36, INK, c, strlen(c));
    fx_title(FNT_DISP, 40 + (int)(26 * fx_ease(t, 260)) * fx_dir, 204, 540, 1, 28, ALIGN_LEFT, WHITE, T_NONE, car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 191);
    char yr[8]; t_year(yr, sizeof yr); fx_dev(b, sizeof b, 200); int x = 40; fx_put(fx_devf, x, 220, HOT, b, strlen(b)); x += b[0] ? p_text_w(fx_devf, b) + 10 : 0; fx_put(FNT_HEAD, x, 220, WHITE, yr, strlen(yr)); x += yr[0] ? p_text_w(FNT_HEAD, yr) + 14 : 0;
    bdg_home(menu, x, 220, 408, LIL);
    fx_btns(602, 220, "A:PLAY|R:MENU", HOT, INK, WHITE, INK, WHITE);
}

/* 10. KIOSK: the demo unit in a 1997 game store. A lit sign, a television that plays the game (snow while you
   change channel), and boxes on the shelf beside it with a price-tag strip. */
static void draw_theme_kiosk(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since();
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x14, 0x14, 0x1A), RED = RGB(0xE8, 0x20, 0x24), YEL = RGB(0xFF, 0xC8, 0x08), GREY = RGB(0xB0, 0xB0, 0xBC), GRN = RGB(0x10, 0x98, 0x48), BLU = RGB(0x18, 0x40, 0xD8);
    /* store wall: pegboard */
    fx_grad(0, 0, 640, 240, RGB(0x30, 0x34, 0x58), RGB(0x14, 0x14, 0x28));
    for (int y = 52; y < 180; y += 12) for (int x = 400 + ((y / 12) & 1) * 12; x < 640; x += 24) ui_components_box_draw(x, y, x + 3, y + 2, RGB(0x1A, 0x1C, 0x38));
    /* unit: charcoal cabinet, lit header in four colours */
    { const float c[8] = { 24, 40, 384, 40, 396, 240, 12, 240 }; fx_poly(c, 4, RGB(0x2C, 0x2C, 0x34)); const float e[8] = { 24, 40, 30, 40, 18, 240, 12, 240 }; fx_poly(e, 4, RGB(0x58, 0x58, 0x64)); }
    { const color_t C[4] = { BLU, GRN, YEL, RED }; for (int k = 0; k < 4; k++) fx_skew(20 + k * 92, 24, 116 + k * 92, 44, 8, C[k]);
      fx_grad(20, 24, 392, 32, RGBA32(255, 255, 255, 0x60), RGBA32(255, 255, 255, 0)); ui_components_box_draw(18, 44, 398, 46, RGB(0x08, 0x08, 0x0C)); }
    { char u[48]; char s[40]; fx_up(s, sizeof s, shelves[active_shelf].name); snprintf(u, sizeof u, shelves[active_shelf].on_path == 3 ? "KEEP PLAYING!" : active_shelf ? "NOW PLAYING: %s" : "PLAY IT HERE!", s); int uw = p_text_w(FNT_HEAD, u); if (uw > 340) uw = 340; fx_put(FNT_HEAD, 206 - uw / 2 + 2, 40, INK, u, strlen(u)); fx_put(FNT_HEAD, 206 - uw / 2, 39, WHITE, u, strlen(u)); }
    /* television */
    p_rbox(44, 50, 364, 168, 12, RGB(0x0A, 0x0A, 0x0E)); p_rbox(47, 51, 361, 166, 11, RGB(0x46, 0x46, 0x50)); p_rbox(58, 55, 350, 160, 10, RGB(0x08, 0x08, 0x0A));
    const int sx0 = 66, sy0 = 58, sx1 = 342, sy1 = 157; bool pic = false;
    if (t > 260) {
        if (lv_draw(menu, sx0, sy0, sx1 - sx0, sy1 - sy0)) pic = true;
        else if (insp_boxart && insp_boxart_fav == sfi && !insp_boxart->loading && insp_boxart->image) { surface_t *s = insp_boxart->image; rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_tex_blit(s, sx0, sy0, &(rdpq_blitparms_t){ .scale_x = (float)(sx1 - sx0) / s->width, .scale_y = (float)(sy1 - sy0) / s->height }); rdpq_mode_pop(); pic = true; }
        else if (insp_boxart_fav == sfi && fx_cover(sel_fav)) { surface_t *s = fx_cover(sel_fav); float w, h; fx_fit(fx_ar(s), 270, 97, &w, &h); ui_components_box_draw(sx0, sy0, sx1, sy1, fx_dim(fx_avg(s, GREY), .4f)); p_art(s, 204 - w / 2, 107 - h / 2, w + 1, h + 1, 0, NULL, NULL); pic = true; }
    }
    if (!pic) {   /* snow: a few dozen random dashes per frame, and a rolling bar */
        static uint32_t r = 99; ui_components_box_draw(sx0, sy0, sx1, sy1, RGB(0x50, 0x50, 0x58));
        for (int c = 0; c < 3; c++) { rdpq_mode_push(); rdpq_set_mode_fill(c == 0 ? RGB(0xD0, 0xD0, 0xD8) : c == 1 ? RGB(0x18, 0x18, 0x1C) : RGB(0x90, 0x90, 0x9C));
            for (int k = 0; k < 90; k++) { r = r * 1664525u + 1013904223u; int x = sx0 + (r >> 8) % (sx1 - sx0 - 16), y = sy0 + (r >> 20) % (sy1 - sy0 - 1); rdpq_fill_rectangle(x, y, x + 6 + (r & 7), y + 1); } rdpq_mode_pop(); }
        int by = sy0 + (get_ticks_ms() / 5) % (sy1 - sy0); t_shade(sx0, by, sx1, by + 14 > sy1 ? sy1 : by + 14, RGBA32(255, 255, 255, 0x50));
        fx_put(FNT_DISPM, 300, 76, RGB(0x60, 0xFF, 0x60), "CH 3", 4);
    } else if (t < 420) t_shade(sx0, sy0, sx1, sy1, RGBA32(255, 255, 255, (int)(0xC0 * (420 - t) / 160 > 255 ? 255 : 0xC0 * (420 - t) / 160)));
    { const float g[8] = { 66, 58, 170, 58, 118, 157, 66, 157 }; fx_poly(g, 4, RGBA32(255, 255, 255, 0x12)); }                       /* glass */
    for (int k = 0; k < 4; k++) { static const color_t C[4] = { { 0x18, 0x40, 0xE0, 255 }, { 0x10, 0xA0, 0x40, 255 }, { 0xFF, 0xC4, 0, 255 }, { 0xF0, 0x24, 0x24, 255 } }; ui_components_box_draw(182 + k * 12, 162, 190 + k * 12, 164, C[k]); }
    ui_components_box_draw(328, 162, 336, 164, (get_ticks_ms() / 700) & 1 || pic ? RGB(0xFF, 0x30, 0x20) : RGB(0x50, 0x10, 0x10));
    /* shelf: the boxes, one on every board, the chosen one in the middle and larger */
    rdpq_set_scissor(398, 48, 640, 180);
    for (int k = -2; k <= 2; k++) {
        int i = (int)floorf(car_pos + .5f) + k; if (i < 0 || i >= fav_count) continue; float d = i - car_pos, ad = fabsf(d) > 1 ? 1 : fabsf(d), y = 113 + d * 58 + (d > 0 ? 8 : d < 0 ? -4 : 0) * ad, w, h; surface_t *s = fx_cover(i);
        fx_fit(s ? fx_ar(s) : t_aspect(i), 190 - 60 * ad, 74 - 30 * ad, &w, &h);
        float base = y + h / 2 + 1; ui_components_box_draw(402, base, 640, base + 5, RGB(0x90, 0x94, 0xB0)); ui_components_box_draw(402, base + 5, 640, base + 7, RGB(0x08, 0x08, 0x14)); bool me = i == sel_fav;
        ui_components_box_draw(500, base, 548, base + 5, me ? YEL : WHITE);                          /* price tag */
        if (s) { ui_components_box_draw(520 - w / 2 + 6, y - h / 2 + 3, 520 + w / 2 + 6, base, RGBA32(0, 0, 0, 0xFF)); if (me) ui_components_box_draw(520 - w / 2 - 4, y - h / 2 - 2, 520 + w / 2 + 4, base, YEL); p_art(s, 520 - w / 2, y - h / 2, w + 1, h + 1, 0, NULL, NULL); if (!me) t_shade(520 - w / 2, y - h / 2, 520 + w / 2, y + h / 2, RGBA32(0x10, 0x10, 0x24, (int)(0x68 * ad))); }
        else if (me) bold_wait(menu, 520, y, w, h, RGB(0x40, 0x44, 0x68));
    }
    rdpq_set_scissor(0, 0, 640, 240);
    char b[64], c[24]; int xe; bold_count(c, sizeof c); fx_put(FNT_HEAD, 604 - p_text_w(FNT_HEAD, c), 40, WHITE, c, strlen(c));
    ui_components_box_draw(0, 178, 640, 240, RGB(0x10, 0x10, 0x18)); ui_components_box_draw(0, 178, 640, 180, YEL);
    fx_title(FNT_DISP, 40 + (int)(26 * fx_ease(t, 260)) * fx_dir, 207, 540, 1, 28, ALIGN_LEFT, WHITE, T_NONE, car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 194);
    char yr[8]; t_year(yr, sizeof yr); fx_dev(b, sizeof b, 200); int x = 40; fx_put(fx_devf, x, 222, YEL, b, strlen(b)); x += b[0] ? p_text_w(fx_devf, b) + 10 : 0; fx_put(FNT_HEAD, x, 222, WHITE, yr, strlen(yr)); x += yr[0] ? p_text_w(FNT_HEAD, yr) + 14 : 0;
    bdg_home(menu, x, 222, 408, GREY);
    fx_btns(602, 222, "A:PLAY|R:MENU", RED, WHITE, WHITE, INK, WHITE);
}

/* The save card: after a game it drops in from the top with that game's box, and a tick (or a cross) is brushed onto a
   memory card. Green = stored, yellow = your old save was kept as well, red = not on the SD card yet. */
static void sv_stroke(float x0, float y0, float x1, float y1, float k, float wd, color_t c) {
    if (k <= 0) return;
    if (k > 1) k = 1;
    x1 = x0 + (x1 - x0) * k; y1 = y0 + (y1 - y0) * k; float dx = x1 - x0, dy = (y1 - y0) * 2, l = sqrtf(dx * dx + dy * dy); if (l < .5f) return;
    dx *= wd / l; dy *= wd / l; const float p[8] = { x0 - dx * .5f - dy, y0 - dy * .25f + dx / 2, x0 - dx * .5f + dy, y0 - dy * .25f - dx / 2, x1 + dx * .5f + dy, y1 + dy * .25f - dx / 2, x1 + dx * .5f - dy, y1 + dy * .25f + dx / 2 }; fx_poly(p, 4, c);
}
static void save_card(menu_t *menu, uint32_t t) {
    const color_t INK = RGB(0x14, 0x14, 0x20), WHITE = RGB(0xFF, 0xFF, 0xFF); int kd = menu_save_kind;
    const color_t C = kd == 4 ? RGB(0xFF, 0x60, 0x50) : kd == 1 ? RGB(0x34, 0xD0, 0x7C) : RGB(0xFF, 0xCC, 0x20);
    const char *big = kd == 4 ? "NOT SAVED" : kd == 2 ? "OLD SAVE KEPT" : "SAVED", *sm = kd == 4 ? "Press RESET again" : kd == 3 ? "Old save kept too" : kd == 2 ? "No new save made" : NULL;
    float in = fx_ease(t, 320), out = t > TOAST_SAVE_MS - 260 ? (t - (TOAST_SAVE_MS - 260)) / 260.f : 0, dy = -92 * (in + out * out);
    const float x0 = 76, x1 = 564, y0 = 20 + dy, y1 = y0 + 56, j = 2 * (fx_rnd(fx_boil() + 3) - .5f);
    const float s[8] = { x0 + 8, y0 + 5, x1 + 10, y0 + 3, x1 + 6, y1 + 5, x0 + 6, y1 + 4 }, p[8] = { x0 + j, y0 + 1, x1 + 3, y0 - 1 + j / 2, x1 - 2 + j, y1, x0 - 3, y1 - 1 }; fx_poly(s, 4, INK); fx_poly(p, 4, C);
    component_boxart_t *b = save_fav >= 0 ? boxart_cache[save_fav] : NULL; int tx = x0 + 24;
    if (b && !b->loading && b->image) { float w, h; fx_fit(fx_ar(b->image), 124, 54, &w, &h); fx_box(b->image, x0 + 74, y0 + 28, w, h, .22f - 1.2f * fx_ease(t > 160 ? t - 160 : 0, 420), 0, -.05f, 1, false); tx = x0 + 150; }
    fx_put(FNT_DISP, tx, y0 + (sm || save_fav >= 0 ? 33 : 40), INK, big, strlen(big));
    char nb[64]; if (!sm && save_fav >= 0) for (int k = 0; k < fav_count; k++) if (fav_indices[k] == save_fav) sm = t_row_name(menu, k, nb, sizeof nb);
    if (sm) t_text(FNT_LIST, tx, y0 + 48, x1 - 76 - tx, ALIGN_LEFT, INK, T_NONE, sm);
    const float mx = x1 - 44, my = y0 + 28; float pop = 1 + .25f * fx_ease(t > 420 ? t - 420 : 0, 300) * (t > 420);     /* the memory card */
    { float a = 25 * pop, q = 21 * pop; const float m[10] = { mx - a, my - q, mx + a - 12, my - q, mx + a, my - q + 6, mx + a, my + q, mx - a, my + q }; fx_poly(m, 5, INK); ui_components_box_draw(mx - 14, my - q + 2, mx + 8, my - q + 6, C); }
    if (kd == 4) { sv_stroke(mx - 11, my - 5, mx + 11, my + 10, (t - 420.f) / 130, 4, WHITE); sv_stroke(mx + 11, my - 5, mx - 11, my + 10, (t - 550.f) / 130, 4, WHITE); }
    else { sv_stroke(mx - 14, my + 3, mx - 4, my + 10, (t - 420.f) / 110, 4, WHITE); sv_stroke(mx - 4, my + 10, mx + 15, my - 6, (t - 530.f) / 160, 4, WHITE); }
}
