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

/* 8. ICE BLUE: the clear blue console. Your games are the cartridges: they stand in a rack, the chosen one
   lifts out over the slot of an ice-blue see-through console. */
static void draw_theme_ice(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since(); float now = get_ticks_ms() * .001f;
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x04, 0x2C, 0x50), DEEP = RGB(0x08, 0x60, 0xA0), SOFT = RGB(0x2C, 0x60, 0x88), ICE = RGB(0x90, 0xE0, 0xF8);
    fx_grad(0, 0, 640, 150, RGB(0xF4, 0xFD, 0xFF), RGB(0x88, 0xD8, 0xF4)); fx_grad(0, 150, 640, 240, RGB(0x88, 0xD8, 0xF4), RGB(0x40, 0xA8, 0xD8));
    { const float a[8] = { 60, 0, 170, 0, 20, 240, -90, 240 }, b[8] = { 420, 0, 460, 0, 310, 240, 270, 240 }; fx_poly(a, 4, RGBA32(255, 255, 255, 0x50)); fx_poly(b, 4, RGBA32(255, 255, 255, 0x40)); }
    /* the rack: neighbours stand behind, smaller and paler with distance */
    for (int k = 3; k >= 1; k--) for (int s = -1; s <= 1; s += 2) {
        int i = sel_fav + s * k; if (i < 0 || i >= fav_count) continue; float d = i - car_pos, ad = fabsf(d);
        float x = 320 + (d < 0 ? -1 : 1) * (76 + ad * 104), w = 170 - 18 * ad; if (x < -90 || x > 730) continue;
        fx_cart(fx_cover(i), x, 112 - 4 * ad, w, fx_dim(RGB(0x9C, 0xB4, 0xC4), 1 - .06f * ad));
        t_shade(x - w / 2 - 2, 112 - 4 * ad - w * .165f - 2, x + w / 2 + 2, 112 - 4 * ad + w * .165f + 2, RGBA32(0xC0, 0xF0, 0xFF, (int)(0x28 + 0x22 * (ad > 3 ? 3 : ad))));
    }
    /* console, back half */
    const float top = 146;
    { const float c[8] = { 150, top - 12, 490, top - 12, 530, top + 10, 110, top + 10 }; fx_poly(c, 4, RGBA32(0x50, 0xB8, 0xE4, 0xE0)); const float sl[8] = { 196, top - 8, 444, top - 8, 456, top + 2, 184, top + 2 }; fx_poly(sl, 4, INK); }
    /* the chosen cartridge: drops in from above on a move, then hovers */
    float y = 92 + 2.2f * sinf(now * 1.9f) - 64 * fx_ease(t, 360); surface_t *img = fx_cover(sel_fav);
    rdpq_set_scissor(0, 0, 640, (int)top + 1);
    fx_oval(320, top - 4, 110, 5, RGBA32(0, 0x20, 0x40, 0x60)); fx_cart(img, 320, y, 262, RGB(0xA4, 0xA8, 0xB4));
    if (!img) { char nb[64]; t_para(t_fs, 236, y - 14, 168, 28, WHITE, t_row_name(menu, sel_fav, nb, sizeof nb)); }
    rdpq_set_scissor(0, 0, 640, 240);
    /* console, front half: see-through, with the board's shadow inside, a gloss line and the four-colour jewel */
    { const float c[8] = { 110, top + 10, 530, top + 10, 660, 250, -20, 250 }; fx_poly(c, 4, RGBA32(0x20, 0x90, 0xCC, 0xD0));
      for (int k = 0; k < 6; k++) { float x = 170 + k * 56; const float q[8] = { x, top + 14, x + 34, top + 14, x + 30 + (x - 320) * .12f, top + 24, x - 6 + (x - 320) * .12f, top + 24 }; fx_poly(q, 4, RGBA32(0x04, 0x48, 0x78, 0x60)); }
      const float g[8] = { 110, top + 10, 530, top + 10, 534, top + 12, 106, top + 12 }; fx_poly(g, 4, RGBA32(255, 255, 255, 0xD0));
      const float f[8] = { 58, 186, 582, 186, 606, 206, 34, 206 }; (void)f; fx_grad(0, 176, 640, 240, RGBA32(0xE8, 0xFA, 0xFF, 0), RGBA32(0xE8, 0xFA, 0xFF, 0xF0)); }
    char b[64], c[24]; int xe;
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 36, INK, u, strlen(u)); }
    bold_count(c, sizeof c); fx_put(FNT_HEAD, 600 - p_text_w(FNT_HEAD, c), 36, DEEP, c, strlen(c)); (void)ICE;
    fx_title(FNT_DISP, 40, 203, 560, 1, 28, ALIGN_CENTER, INK, T_NONE, car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 190);
    char yr[8]; t_year(yr, sizeof yr); fx_dev(b, sizeof b, 190); int x = 40;
    fx_put(fx_devf, x, 220, DEEP, b, strlen(b)); x += b[0] ? p_text_w(fx_devf, b) + 10 : 0; fx_put(FNT_HEAD, x, 220, SOFT, yr, strlen(yr)); x += yr[0] ? p_text_w(FNT_HEAD, yr) + 14 : 0;
    bdg_home(menu, x, 220, 408, DEEP);
    fx_btns(602, 220, "A:PLAY|R:MENU", DEEP, WHITE, INK, WHITE, INK);
}

/* 9. ATOMIC PURPLE: the lid is clear, so you look at the circuit board. The chosen game is the big chip in the
   socket; copper tracks run to the small chips (its neighbours) and light races along them on every move. */
static void at_track(float x0, float y0, float xm, float y1, float x1, color_t c, float w) {      /* out, down/up, out */
    float a = y0 < y1 ? y0 : y1, b = y0 < y1 ? y1 : y0;
    ui_components_box_draw(x0 < xm ? x0 : xm, y0 - w / 2, (x0 < xm ? xm : x0) + w, y0 + w / 2 + .5f, c);
    ui_components_box_draw(xm, a - w / 2, xm + w * 2, b + w / 2 + .5f, c);
    ui_components_box_draw(xm < x1 ? xm : x1, y1 - w / 2, (xm < x1 ? x1 : xm) + w, y1 + w / 2 + .5f, c);
}
static void at_chip(const surface_t *img, float cx, float cy, float w, float h, int pins, color_t metal, float lit) {
    for (int k = 0; k < pins; k++) { float x = cx - w / 2 + (k + .5f) * w / pins; ui_components_box_draw(x - 3, cy - h / 2 - 7, x + 3, cy + h / 2 + 7, metal); }
    for (int k = 0; k < pins / 2; k++) { float y = cy - h / 2 + (k + .5f) * h / (pins / 2); ui_components_box_draw(cx - w / 2 - 14, y - 1, cx + w / 2 + 14, y + 1.5f, metal); }
    ui_components_box_draw(cx - w / 2 - 5, cy - h / 2 - 3, cx + w / 2 + 5, cy + h / 2 + 3, RGB(0x10, 0x0C, 0x18));
    if (!img) return;
    float iw, ih; fx_fit(fx_ar(img), w, h, &iw, &ih);
    rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR);
    if (lit < 1) { rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT); int v = 255 * lit; rdpq_set_prim_color(RGB(v, v * .9f, v)); }
    rdpq_tex_blit(img, cx - iw / 2, cy - ih / 2, &(rdpq_blitparms_t){ .scale_x = iw / img->width, .scale_y = ih / img->height }); rdpq_mode_pop();
}
static void draw_theme_atomic(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since();
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), LIL = RGB(0xD8, 0xC0, 0xFF), CU = RGB(0xA8, 0x74, 0x3C), CUD = RGB(0x58, 0x3A, 0x5C), HOT = RGB(0x70, 0xFF, 0xD8), GOLD = RGB(0xE8, 0xC8, 0x70);
    ui_components_box_draw(0, 0, 640, 240, RGB(0x1A, 0x2C, 0x34));                         /* solder mask */
    /* background tracks: buses with bends, and vias */
    for (int k = 0; k < 9; k++) { at_track(-4, 14 + k * 7, 40 + k * 9, 150 + k * 7, 230, CUD, 2); at_track(644, 150 + k * 7, 600 - k * 9, 10 + k * 7, 400, CUD, 2); }
    for (int k = 0; k < 14; k++) { int vx = 24 + (k * 97) % 600, vy = 20 + (k * 53) % 190; p_rbox(vx - 5, vy - 3, vx + 5, vy + 3, 5, CU); p_rbox(vx - 2, vy - 1, vx + 2, vy + 1, 2, RGB(0x10, 0x18, 0x1C)); }
    const float cx = 226, cy = 104; float p = t / 420.f;                                    /* light on the tracks */
    static const float SX[4] = { 440, 548, 440, 548 }, SY[4] = { 70, 70, 134, 134 };
    for (int k = 0; k < 4; k++) {
        float yo = cy - 24 + k * 16, xm = 366 + (k & 1 ? 14 : 0) + (k > 1 ? 7 : 0), ty = SY[k] + (k & 1 ? -24 : 0) + (k & 1 && k > 1 ? 48 : 0), tx = SX[k] - (k & 1 ? 0 : 40);
        at_track(cx, yo, xm, ty, tx, GOLD, 2.5f);
        if (k & 1) ui_components_box_draw(tx - 2, SY[k] < ty ? SY[k] : ty, tx + 3, SY[k] < ty ? ty : SY[k], GOLD);
        if (p < 1.6f) {   /* a bright dash travels chip -> neighbour or back */
            float q = fx_dir > 0 ? 1 - p + k * .12f : p - k * .12f; if (q > 0 && q < 1) { float L = (xm - cx) + fabsf(ty - yo) * 2 + (tx - xm), s = q * L, bx, by;
                if (s < xm - cx) { bx = cx + s; by = yo; } else if (s < xm - cx + fabsf(ty - yo) * 2) { bx = xm + 2; by = yo + (ty > yo ? 1 : -1) * (s - (xm - cx)) / 2; } else { bx = xm + s - (xm - cx) - fabsf(ty - yo) * 2; by = ty; }
                fx_oval(bx, by, 22, 9, RGBA32(0x70, 0xFF, 0xD8, 0x60)); fx_oval(bx, by, 9, 4, WHITE); }
        }
    }
    for (int k = 0; k < 4; k++) { int i = sel_fav + (k < 2 ? k - 2 : k - 1); if (i < 0 || i >= fav_count) continue; at_chip(fx_cover(i), SX[k], SY[k], 78, 38, 8, GOLD, .72f); }
    surface_t *img = fx_cover(sel_fav); float w, h, pop = 1 + .10f * fx_ease(t, 260); fx_fit(img ? fx_ar(img) : t_aspect(sel_fav), 248, 108, &w, &h);
    ui_components_box_draw(cx - w / 2 - 22, cy - h / 2 - 11, cx + w / 2 + 22, cy + h / 2 + 11, RGBA32(0, 0, 0, 0xFF)); ui_components_box_draw(cx - w / 2 - 20, cy - h / 2 - 10, cx + w / 2 + 20, cy + h / 2 + 10, RGB(0x34, 0x30, 0x40));   /* socket */
    at_chip(img, cx, cy, w * pop, h * pop, 16, GOLD, 1); if (!img) bold_wait(menu, cx, cy, w, h, RGB(0x30, 0x18, 0x58));
    { static float led = 0; led += .05f; for (int k = 0; k < 3; k++) { bool on = ((int)led + k) % 3 == 0; ui_components_box_draw(590, 38 + k * 9 + 12, 604, 43 + k * 9 + 12, on ? HOT : RGB(0x18, 0x50, 0x50)); } }
    /* the clear purple lid over the board: tint at the edges, one curved highlight, a seam with screws */
    fx_grad(0, 0, 640, 60, RGBA32(0x70, 0x18, 0xD0, 0xE0), RGBA32(0x70, 0x18, 0xD0, 0x50)); fx_grad(0, 60, 640, 150, RGBA32(0x70, 0x18, 0xD0, 0x50), RGBA32(0x60, 0x10, 0xC0, 0x58)); fx_grad(0, 150, 640, 184, RGBA32(0x60, 0x10, 0xC0, 0x58), RGBA32(0x48, 0x0C, 0x98, 0xF4)); fx_grad(0, 184, 640, 240, RGBA32(0x48, 0x0C, 0x98, 0xF4), RGBA32(0x28, 0x06, 0x60, 0xFF));
    { const float a[8] = { 0, 8, 640, 2, 640, 8, 0, 20 }; fx_poly(a, 4, RGBA32(255, 255, 255, 0x38)); const float s[8] = { 470, 0, 540, 0, 420, 184, 350, 184 }; fx_poly(s, 4, RGBA32(255, 255, 255, 0x14)); }
    if (img) { float iw, ih; fx_fit(fx_ar(img), w * pop, h * pop, &iw, &ih); rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_tex_blit(img, cx - iw / 2, cy - ih / 2, &(rdpq_blitparms_t){ .scale_x = iw / img->width, .scale_y = ih / img->height }); rdpq_mode_pop(); }   /* the art itself stays un-tinted */
    char b[64], c[24]; int xe;
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 36, WHITE, u, strlen(u)); int uw = p_text_w(FNT_HEAD, u); bold_count(c, sizeof c); fx_put(FNT_LIST, 54 + uw, 36, LIL, c, strlen(c)); }
    fx_title(FNT_DISP, 40 + (int)(26 * fx_ease(t, 260)) * fx_dir, 203, 540, 1, 28, ALIGN_LEFT, WHITE, RGBA32(0x18, 0x04, 0x40, 0xFF), car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 190);
    char yr[8]; t_year(yr, sizeof yr); fx_dev(b, sizeof b, 200); int x = 40; fx_put(fx_devf, x, 220, HOT, b, strlen(b)); x += b[0] ? p_text_w(fx_devf, b) + 10 : 0; fx_put(FNT_HEAD, x, 220, WHITE, yr, strlen(yr)); x += yr[0] ? p_text_w(FNT_HEAD, yr) + 14 : 0;
    bdg_home(menu, x, 220, 408, LIL);
    fx_btns(602, 220, "A:PLAY|R:MENU", HOT, RGB(0x20, 0x08, 0x48), WHITE, RGB(0x48, 0x0C, 0x98), WHITE);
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
