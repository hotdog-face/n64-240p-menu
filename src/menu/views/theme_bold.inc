/* ==================================================================
   THE BOLD THEMES (v37). Each one is a different composition, not a
   different colour: see theme_fx.inc for the drawing kit.
   ================================================================== */

/* vertical list shared by Japan Box and Showcase */
static void bold_list(menu_t *menu, int lx, int lw, int ry0, int rows, int rh, int anchor, color_t ink, color_t bar, color_t bar_ink, float lean) {
    rdpq_set_scissor(0, ry0, DISPLAY_WIDTH, ry0 + rows * rh - 1);
    for (int pass = 0; pass < 2; pass++)
        for (int k = -anchor - 1; k <= rows - anchor; k++) {
            int i = (int)floorf(car_pos) + k;
            if (i < 0 || i >= fav_count) continue;
            int y = (int)(ry0 + (anchor + (i - car_pos)) * rh + .5f);
            char nb[64]; const char *nm = t_row_name(menu, i, nb, sizeof nb);
            char sb[64]; const char *co = pass ? strstr(nm, ": ") : NULL;
            if (co && p_text_w(t_fs, nm) > lw - 10) {   /* "The Legend of Zelda: Ocarina of Time" -> "Zelda: Ocarina of Time" */
                const char *q = co; int words = 0;
                while (q > nm) { q--; if (*q == ' ') { words++; if (co - q > 4 || words > 1) { q++; break; } } }
                if (co - q < (int)sizeof sb) { snprintf(sb, sizeof sb, "%s", q); nm = sb; }
            }
            if (i == sel_fav && pass == 0) fx_skew(lx - 16, y, lx + lw + 4, y + rh - 1, lean, bar);
            if (pass == 1) t_text(t_fs, lx, y + rh - 4, lw - 8, ALIGN_LEFT, i == sel_fav ? bar_ink : ink, T_NONE, nm);
        }
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
}
static const char *bold_count(char *b, int n) { snprintf(b, n, "%d / %d", sel_fav + 1, fav_count); return b; }
/* loading: a plain dark box with the name, in the same place as the real one */
static void bold_wait(menu_t *menu, float cx, float cy, float w, float h, color_t c) {
    char nb[64]; p_rbox(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, 6, c);
    t_para(t_fs, cx - w / 2 + 8, cy - 8, w - 16, 28, RGB(0xFF, 0xFF, 0xFF), t_row_name(menu, sel_fav, nb, sizeof nb));
}

/* 2. JAPAN BOX: a Japanese N64 box on a white shop shelf. Down the left runs the red paper band (obi) Japanese
   packages wear, with the console's nickname there, "roku-yon" (64); above the list, four cubes in the N64's colours. */
static void draw_theme_japan(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since();
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), RED = RGB(0xE4, 0x18, 0x24), INK = RGB(0x14, 0x14, 0x1C), BLU = RGB(0x10, 0x30, 0xB8), GREY = RGB(0x4C, 0x4C, 0x58);
    fx_grad(0, 0, 640, 172, RGB(0xEC, 0xEE, 0xF4), RGB(0xB4, 0xBC, 0xCE));   /* cool grey, so white boxes stand out */ ui_components_box_draw(0, 172, 640, 240, WHITE);
    ui_components_box_draw(0, 0, 104, 240, RED); ui_components_box_draw(108, 0, 111, 240, RED);
    if (fonts_have_kana) {
        static const char *const K[4] = { "\xE3\x83\xAD", "\xE3\x82\xAF", "\xE3\x83\xA8", "\xE3\x83\xB3" };
        for (int k = 0; k < 4; k++) fx_put(FNT_KANA, 66 - p_text_w(FNT_KANA, K[k]) / 2, 66 + k * 43, WHITE, K[k], 3);
    }
    char b[64], c[24];
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 128, 37, INK, u, strlen(u)); int w = p_text_w(FNT_HEAD, u); bold_count(c, sizeof c); fx_put(FNT_LIST, 142 + w, 37, GREY, c, strlen(c)); }
    {   /* a wave runs through the cubes on every move */
        const color_t C[4] = { RGB(0x18, 0x40, 0xE0), RGB(0x10, 0xA0, 0x40), RGB(0xFF, 0xC4, 0x00), RGB(0xF0, 0x24, 0x24) };
        for (int k = 0; k < 4; k++) fx_cube(506 + k * 29, 32, 9, get_ticks_ms() * .0012f + k * .35f + 3.14159f * fx_ease(t > k * 60u ? t - k * 60 : 0, 500) * fx_dir, -.5f, C[k]);
    }

    /* The Japanese box is read a moment after the cursor rests. Until then the last box stays, turned
       away; the new one swings in when it is ready -- never the US cover first. */
    static int in_fav = -1; static uint32_t in_t0 = 0;
    bool ready = insp_boxart_fav == sfi, have = insp_is_hero && insp_boxart && !insp_boxart->loading && insp_boxart->image;
    if (!ready) in_fav = -1; else if (in_fav != sfi) { in_fav = sfi; in_t0 = get_ticks_ms(); }
    surface_t *img = have ? insp_boxart->image : ready ? fx_cover(sel_fav) : NULL;
    float w, h, bx = 238, by = 106, idle = -.30f + .05f * sinf(get_ticks_ms() * .0011f), away = t > 140 ? 1 : t / 140.f;
    fx_fit(!img ? t_aspect(sel_fav) : have ? (float)img->width / (img->height * 2) : (float)img->width / img->height, 216, 114, &w, &h);
    float yaw = ready ? idle - 1.2f * fx_ease(get_ticks_ms() - in_t0, 380) * fx_dir : idle + 1.2f * away * fx_dir;
    if (img) {
        float sw = w * cosf(yaw);
        const float s[8] = { bx - sw / 2 + 14, by + h / 2 + 2, bx + sw / 2 + 26, by + h / 2 - 1, bx + sw / 2 + 6, by + h / 2 + 7, bx - sw / 2 + 2, by + h / 2 + 7 }; fx_poly(s, 4, RGBA32(0, 0, 0, 0x38));
        fx_box_edge(bx, by, w, h, yaw, .05f, 0, RGB(0x50, 0x58, 0x70));
        fx_box(img, bx, by, w, h, yaw, .05f, 0, 1, false);
    } else if (ready) bold_wait(menu, bx, by, w, h, RGB(0xB0, 0xB0, 0xB8));

    bold_list(menu, 384, 222, 50, 7, 15, 3, GREY, BLU, WHITE, 0);
    int xe, off = (int)(26 * fx_ease(t, 260)) * fx_dir;
    fx_title(FNT_DISP, 128 + off, 204, 460, 1, 28, ALIGN_LEFT, INK, T_NONE, car_title(menu, ec, sfi), &xe);
    t_star_at(xe + 18 > 602 ? 602 : xe + 18, 191);
    char y[8]; t_year(y, sizeof y); fx_dev(b, sizeof b, 218);
    fx_put(fx_devf, 128, 221, RED, b, strlen(b)); int mx = 128 + (b[0] ? p_text_w(fx_devf, b) + 12 : 0);
    if (mx + p_text_w(FNT_HEAD, y) < 380) { fx_put(FNT_HEAD, mx, 221, INK, y, strlen(y)); mx += y[0] ? p_text_w(FNT_HEAD, y) + 14 : 0; }
    bdg_home(menu, mx, 221, 406, GREY);
    fx_btns(606, 221, "A:PLAY|R:MENU", BLU, WHITE, INK, WHITE, INK);
}

/* 1. PIKACHU: cut paper in the colours of the Pikachu console. An orange sun, one white bolt, a red cheek, a blue floor. */
static void draw_theme_pikachu(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since(); float now = get_ticks_ms() * .001f;
    const color_t YEL = RGB(0xFF, 0xD0, 0x10), INK = RGB(0x1C, 0x14, 0x10), RED = RGB(0xE8, 0x34, 0x28), BLUE = RGB(0x1C, 0x48, 0xC0), ORA = RGB(0xFF, 0x98, 0x08), WHITE = RGB(0xFF, 0xFF, 0xFF), CREAM = RGB(0xFF, 0xF8, 0xDC);
    ui_components_box_draw(0, 0, 640, 240, YEL);
    const float bx = 470, by = 104; float zap = fx_ease(t, 360);
    fx_cut(bx + 14, 92, 212 + 16 * zap, 104 + 8 * zap, 26, .06f, 3, .1f, ORA);
    { float j = 3 * (fx_rnd(fx_boil() + 7) - .5f), k = 14 * zap;                                                /* the bolt */
      const float a[8] = { 500 + j, -6, 632 + k, -6, 548 + k, 92, 330 - k, 122 + j }, b[6] = { 420, 98, 628 + k, 74 + j, 366 - k, 214 }; fx_poly(a, 4, CREAM); fx_poly(b, 3, CREAM); }
    fx_cut(20, 196, 74, 37, 18, .06f, 9, 0, RED);                                                              /* the cheek */
    fx_strip(194, 240, 2, .009f, 1, 3, 5, BLUE);
    fx_pop(bx, by, 176, 88, t, INK);

    surface_t *img = fx_cover(sel_fav); float w, h; fx_fit(img ? (float)img->width / img->height : t_aspect(sel_fav), 252, 128, &w, &h);
    float turn = fx_ease(t, 420), bob = sinf(now * 1.7f);
    if (img) {
        fx_box(img, bx + 9, by + 6, w, h, .30f - 1.3f * turn * fx_dir, 0, 0, 0, false);          /* hard shadow */
        fx_box(img, bx, by + bob, w, h, .30f - 1.3f * turn * fx_dir, .04f, 0, 1, false);
    } else bold_wait(menu, bx, by, w, h, INK);

    char b[64], c[24]; int xe, off = (int)(-40 * fx_ease(t, 260)) * fx_dir;
    (void)fx_title(FNT_DISP, 40 + off, 112, 270, 2, 29, ALIGN_LEFT, INK, T_NONE, car_title(menu, ec, sfi), &xe);
    t_star_at(xe + 20, 100);
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); int uw = p_text_w(FNT_HEAD, u); p_rbox(38, 32, 38 + uw + 24, 47, 15, INK); fx_put(FNT_HEAD, 50, 43, YEL, u, strlen(u));
      bold_count(c, sizeof c); fx_put(FNT_HEAD, 38 + uw + 38, 43, INK, c, strlen(c)); }
    fx_dev(b, sizeof b, 210);
    int x = 41; if (b[0]) { fx_put(fx_devf, x, 132, RED, b, strlen(b)); x += p_text_w(fx_devf, b) + 12; }
    char y[8]; t_year(y, sizeof y); if (x + p_text_w(FNT_HEAD, y) < 300) fx_put(FNT_HEAD, x, 132, INK, y, strlen(y));
    /* what's next */
    for (int k = 1; k <= 3; k++) { surface_t *s = fx_cover(sel_fav + k); if (!s) continue; float sw, sh; fx_fit((float)s->width / s->height, 68, 34, &sw, &sh);
        float sx = 74 + (k - 1) * 80 + (car_pos - sel_fav) * -80; ui_components_box_draw(sx - sw / 2 - 2, 163 - sh / 2 - 1, sx + sw / 2 + 3, 163 + sh / 2 + 2, INK); p_art(s, sx - sw / 2, 163 - sh / 2, sw + 1, sh + 1, 0, NULL, NULL); }
    bdg_home(menu, 41, 217, 330, RGB(0xFF, 0xE4, 0x50));
    fx_btns(602, 217, "A:PLAY|R:MENU", RED, WHITE, YEL, INK, WHITE);
}

/* 3. CLASSIC: a dark stage lit in the game's own colour, the box turning slowly over a mirror floor. */
static void draw_theme_classic(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since(); float now = get_ticks_ms() * .001f;
    const color_t WHITE = RGB(0xF6, 0xF6, 0xFA), GREY = RGB(0xA4, 0xA4, 0xB0);
    surface_t *img = fx_cover(sel_fav);
    static float cr = 60, cg = 80, cb = 160; { color_t a = fx_avg(img, RGB(0x50, 0x60, 0xA0)); cr += (a.r - cr) * .07f; cg += (a.g - cg) * .07f; cb += (a.b - cb) * .07f; }
    color_t K = RGB((int)cr, (int)cg, (int)cb);
    const int fy = 142;
    fx_grad(0, 0, 640, fy, fx_dim(K, .05f), fx_dim(K, .42f));                 /* back wall, brighter at the floor */
    fx_grad(0, fy, 640, 240, fx_dim(K, .30f), RGB(4, 4, 8));                  /* floor */
    { color_t L = K; L.a = 0x2C; const float p[8] = { 268, 0, 372, 0, 560, fy + 8, 80, fy + 8 }; fx_poly(p, 4, L);
      L.a = 0x34; const float q[8] = { 296, 0, 344, 0, 470, fy + 8, 170, fy + 8 }; fx_poly(q, 4, L);
      L.a = 0x48; fx_oval(320, fy + 8, 270, 22, L); L.a = 0x50; fx_oval(320, fy + 8, 170, 13, L); }
    /* the neighbours wait in the wings */
    for (int k = 2; k >= 1; k--) for (int s = -1; s <= 1; s += 2) {
        surface_t *n = fx_cover(sel_fav + s * k); if (!n) continue; float w, h, d = (sel_fav + s * k) - car_pos;
        fx_fit((float)n->width / n->height, 150, 70, &w, &h);
        fx_box(n, 320 + s * 70 + d * 112, fy - h / 2 - 6 + 0, w, h, s > 0 ? .95f : -.95f, 0, 0, k == 1 ? .55f : .3f, k == 1 && !fx_lite);
    }
    float w, h; fx_fit(img ? (float)img->width / img->height : t_aspect(sel_fav), 236, 106, &w, &h);
    float turn = fx_ease(t, 520);
    if (img) fx_box(img, 320, fy - h / 2 - 3, w, h, .42f * sinf(now * .8f) - 1.35f * turn * fx_dir, 0, 0, 1, true);
    else bold_wait(menu, 320, fy - h / 2 - 3, w, h, fx_dim(K, .3f));
    fx_grad(0, 150, 640, 240, RGBA32(4, 4, 8, 0x30), RGBA32(4, 4, 8, 0xFF));

    char b[64], c[24]; int xe = 320;
    fx_title(FNT_DISP, 40, 197, 560, 1, 28, ALIGN_CENTER, WHITE, RGBA32(0, 0, 0, 0xFF), car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 184);
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 36, WHITE, u, strlen(u)); }
    bold_count(c, sizeof c); fx_put(FNT_HEAD, 600 - p_text_w(FNT_HEAD, c), 36, GREY, c, strlen(c));
    char y[8]; t_year(y, sizeof y); fx_dev(b, sizeof b, 244);
    fx_put(fx_devf, 40, 218, GREY, b, strlen(b)); fx_put(FNT_HEAD, 40 + (b[0] ? p_text_w(fx_devf, b) + 12 : 0), 218, WHITE, y, strlen(y));
    bdg_home(menu, 40 + (b[0] ? p_text_w(fx_devf, b) + 12 : 0) + (y[0] ? p_text_w(FNT_HEAD, y) + 14 : 0), 218, 412, GREY);
    fx_btns(602, 218, "A:PLAY|R:MENU", RGB(0x28, 0x58, 0xE0), WHITE, RGB(0x50, 0x50, 0x5C), WHITE, WHITE);
}

/* 4. iQUE: a leaning wall of covers that slides as you move, against a bright slanted panel. */
static void draw_theme_ique(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since();
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x08, 0x1C, 0x48), BLU = RGB(0x08, 0x58, 0xE0), HI = RGB(0xFF, 0xD0, 0x18), SOFT = RGB(0x3C, 0x5C, 0x94);
    fx_grad(0, 0, 640, 240, RGB(0x04, 0x30, 0xA0), RGB(0x18, 0xA0, 0xF0));
    static float rowp = 0; { float want = sel_fav / IQUE_COLS, d = want - rowp; if (fabsf(d) > 5) rowp = want; else rowp += d * .18f; }
    const float th = -.12f, ct = cosf(th), st = sinf(th);
    rdpq_set_scissor(0, 0, 440, 240);
    for (int pass = 0; pass < 2; pass++) for (int r = (int)rowp - 2; r <= (int)rowp + 3; r++) for (int c = 0; c < IQUE_COLS; c++) {
        int i = r * IQUE_COLS + c; bool none = i < 0 || i >= fav_count; if ((i == sel_fav) != (pass == 1)) continue;
        float ux = (c - 1) * 120.f, uy = (r - rowp) * 110.f + 6;                                   /* square pixels, then lean */
        float x = 158 + ux * ct - uy * st, y = 124 + (ux * st + uy * ct) * .5f;
        if (y < -40 || y > 280) continue;
        surface_t *s = none ? NULL : fx_cover(i); float k = i == sel_fav ? 1.22f - .22f * fx_ease(t, 200) : 1.f, w, h;
        fx_fit(s ? fx_ar(s) : none ? 1.41f : t_aspect(i), 110 * k, 47 * k, &w, &h);
        float fr = i == sel_fav ? 5 : 0;
        for (int l = 0; l < 2; l++) {                                                               /* shadow, then card */
            if ((l == 1 && !fr && s) || (l == 0 && none)) continue;
            float o = l ? 0 : (fr ? 9 : 5), hw = w / 2 + fr, hh = h + fr, P[8]; const float sx[4] = { -1, 1, 1, -1 }, sy[4] = { -1, -1, 1, 1 };
            for (int q = 0; q < 4; q++) { P[2 * q] = x + o + sx[q] * hw * ct - sy[q] * hh * st; P[2 * q + 1] = y + o * .5f + (sx[q] * hw * st + sy[q] * hh * ct) * .5f; }
            fx_poly(P, 4, l ? (fr ? HI : none ? RGBA32(0x60, 0xB0, 0xFF, 0x28) : RGB(0x20, 0x68, 0xD0)) : RGBA32(0, 8, 0x40, 0x70));
        }
        if (s) { rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR);
            if (pass == 0) { rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT); rdpq_set_prim_color(RGB(0xC0, 0xC8, 0xE0)); }
            float sc = w / s->width; rdpq_tex_blit(s, x, y, &(rdpq_blitparms_t){ .cx = s->width / 2, .cy = s->height / 2, .scale_x = sc, .scale_y = h / s->height, .theta = -th }); rdpq_mode_pop(); }
    }
    rdpq_set_scissor(0, 0, 640, 240);
    { const float a[8] = { 382, 0, 640, 0, 640, 240, 324, 240 }, p[8] = { 392, 0, 640, 0, 640, 240, 334, 240 }; fx_poly(a, 4, HI); fx_poly(p, 4, WHITE); }
    char b[64], c[24];
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 402, 36, BLU, u, strlen(u)); }
    bold_count(c, sizeof c); fx_put(FNT_LIST, 604 - p_text_w(FNT_LIST, c), 36, SOFT, c, strlen(c));
    {   /* gameplay shot; the last one stays (dimmed) until the new one is read, and a game without one shows its box */
        bool ok = insp_boxart && !insp_is_hero && !insp_is_key && insp_boxart->image; surface_t *cv = fx_cover(sel_fav);
        ui_components_box_draw(399, 41, 603, 105, INK);
        if (lv_draw(menu, 399, 41, 204, 64)) { }
        else if (ok) { t_snap(399, 41, 204, 64, INK); if (insp_boxart_fav != sfi) t_shade(399, 41, 603, 105, RGBA32(0x08, 0x1C, 0x48, 0x70)); }
        else if (cv && insp_boxart_fav == sfi) { float cw, ch; fx_fit(fx_ar(cv), 200, 61, &cw, &ch); rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_tex_blit(cv, 501 - cw / 2, 73 - ch / 2, &(rdpq_blitparms_t){ .scale_x = cw / cv->width, .scale_y = ch / cv->height }); rdpq_mode_pop(); }
    }
    int xe, n = fx_title(FNT_DISP, 378 + (int)(20 * fx_ease(t, 220)), 170, 226, 2, 27, ALIGN_LEFT, INK, T_NONE, car_title(menu, ec, sfi), &xe); (void)n;
    t_star_at(594, 49);
    char y[8]; t_year(y, sizeof y); fx_dev(b, sizeof b, 228);
    fx_put(fx_devf, 374, 186, BLU, b, strlen(b)); if (374 + p_text_w(fx_devf, b) + 10 + p_text_w(FNT_HEAD, y) < 610) fx_put(FNT_HEAD, 374 + (b[0] ? p_text_w(fx_devf, b) + 10 : 0), 186, SOFT, y, strlen(y));
    bdg_home(menu, 370, 199, 606, SOFT);
    int x = 366; x = fx_btn(x, 215, 'A', BLU, WHITE, "PLAY", INK); (void)fx_btn(x, 215, 'R', INK, WHITE, "MENU", INK);
}

/* 5. GRAPE: cut paper again: a pink sun, a bunch of grapes, two strips of soda. The boxes hover in front of all of it,
   so nothing ever covers the art; their flat shadows ride the soda. */
static void draw_theme_grape(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t t = fx_since(); float now = get_ticks_ms() * .001f;
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), LIL = RGB(0xE4, 0xD0, 0xFF), HOT = RGB(0xFF, 0x8C, 0xC8), BG = RGB(0x5C, 0x24, 0xA8), DARK = RGB(0x34, 0x0C, 0x70), MID = RGB(0x8C, 0x48, 0xE0), LEAF = RGB(0x38, 0xC8, 0x80);
    ui_components_box_draw(0, 0, 640, 240, BG);
    float hop = 8 * fx_ease(t, 400);
    fx_cut(320, 92, 196 + 2 * hop, 98 + hop, 28, .04f, 2, 0, HOT);                                             /* the sun */
    {   static const int8_t G[9][2] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 }, { 0, 2 }, { 1, 2 } };      /* the grapes, each side */
        for (int s = 0; s < (fx_lite ? 1 : 2); s++) for (int k = 0; k < 9; k++) {
            float gx = 396 + (G[k][0] + G[k][1] * .5f) * 30 + 2 * sinf(now * 1.3f + k), gy = 16 + G[k][1] * 13 + cosf(now * 1.1f + k * 2); if (s) gx = 640 - gx;
            fx_cut(gx, gy, 17, 8.5f, 12, .05f, k + 20, 0, k % 3 == 1 ? LIL : k % 3 ? DARK : MID); }
        const float l[8] = { 424, 8, 446, -6, 496, -4, 464, 12 }, m[8] = { 216, 8, 194, -6, 144, -4, 176, 12 }; fx_poly(l, 4, LEAF); fx_poly(m, 4, LEAF); }
    fx_strip(126, 240, 4, .012f, now * .8f, 2, 4, MID);
    fx_strip(152, 240, 3, .016f, 1 - now * 1.1f, 2, 6, DARK);
    for (int k = 0; k < (fx_lite ? 4 : 10); k++) { float u = fmodf(k * .37f + now * (.10f + .02f * (k % 4)), 1), r = 5 + k % 3 * 3; fx_cut(fmodf(k * 173 + 40, 640) + 8 * sinf(now + k), 170 - u * 46, r, r / 2, 9, .05f, k + 40, 0, k & 1 ? HOT : LIL); }   /* fizz: stays above the words */
    for (int pass = 0; pass < 2; pass++) for (int k = 2; k >= 0; k--) for (int s = -1; s <= 1; s += 2) {
        if (!k && s > 0) continue;
        int i = sel_fav + s * k; if (i < 0 || i >= fav_count) continue;
        surface_t *g = fx_cover(i); float d = i - car_pos, ad = fabsf(d), f = ad > 1 ? 1 : ad, sg = d < 0 ? -1 : 1, w, h;
        fx_fit(g ? (float)g->width / g->height : t_aspect(i), 226 - 90 * f, 108 - 46 * f, &w, &h);
        float x = 320 + sg * (f * 208 + (ad > 1 ? (ad - 1) * 150 : 0)), ph = now * 1.5f + i * 1.9f, up = 2 * sinf(ph) + (k ? 0 : hop), cy = 147 - 6 * f - h / 2 - up;
        if (!pass) { fx_oval(x, 158 - 6 * f, w * .44f - up * 2, 5 - f, k ? BG : RGB(0x20, 0x04, 0x4C)); continue; }
        if (g) fx_box(g, x, cy, w, h, .16f * sinf(ph * .6f) + sg * f * .25f, 0, .025f * sinf(ph * .8f + 1), 1, false);
        else if (!k) bold_wait(menu, x, cy, w, h, DARK);
    }
    char b[64], c[24]; int xe;
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 35, WHITE, u, strlen(u)); }
    bold_count(c, sizeof c); fx_put(FNT_HEAD, 600 - p_text_w(FNT_HEAD, c), 35, LIL, c, strlen(c));
    fx_title(FNT_DISP, 40, 199, 560, 1, 28, ALIGN_CENTER, WHITE, T_NONE, car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 186);
    char y[8]; t_year(y, sizeof y); fx_dev(b, sizeof b, 244);
    fx_put(fx_devf, 40, 219, LIL, b, strlen(b)); fx_put(FNT_HEAD, 40 + (b[0] ? p_text_w(fx_devf, b) + 12 : 0), 219, HOT, y, strlen(y));
    bdg_home(menu, 40 + (b[0] ? p_text_w(fx_devf, b) + 12 : 0) + (y[0] ? p_text_w(FNT_HEAD, y) + 14 : 0), 219, 412, LIL);
    fx_btns(602, 219, "A:PLAY|R:MENU", WHITE, RGB(0x50, 0x18, 0x98), LIL, RGB(0x50, 0x18, 0x98), WHITE);
}

/* 6. SHOWCASE: the game's own art, full screen, with halftone, a gold bar and a big name. */
static void draw_theme_showcase(menu_t *menu) {
    int sfi = fav_indices[sel_fav]; grid_entry_t *ec = car_prepare(menu); uint32_t ts = fx_since();
    const color_t BG = RGB(0x0C, 0x0C, 0x10), WHITE = RGB(0xFF, 0xFF, 0xFF), GREY = RGB(0xB4, 0xB4, 0xBE), HI = RGB(0xFF, 0xC4, 0x00), INK = RGB(0x10, 0x10, 0x10);
    static int shown_fav = -1; static uint32_t in_t0 = 0; component_boxart_t *kb = insp_boxart;
    if (insp_is_key && kb && !kb->loading && kb->image) {
        if (insp_boxart_fav != shown_fav) { shown_fav = insp_boxart_fav; in_t0 = get_ticks_ms(); }
        uint32_t t = get_ticks_ms() - in_t0; int sl = insp_boxart_fav == sfi ? (int)(28 * fx_ease(t, 420)) : 0;
        if (sl) ui_components_box_draw(0, 0, sl, 240, BG);
        rdpq_mode_push(); rdpq_set_mode_copy(false); rdpq_tex_blit(kb->image, sl, 0, NULL); rdpq_mode_pop();
        int dim = insp_boxart_fav != sfi ? 0x90 : t < 220 ? 0xE0 - (int)(0xE0 * t / 220) : 0;
        if (dim) t_shade(0, 0, 640, 240, RGBA32(0x0C, 0x0C, 0x10, dim));
    } else {
        ui_components_box_draw(0, 0, 640, 240, BG);
        if (kb && kb->image && !insp_is_key && insp_boxart_fav == sfi) {
            float w, h; fx_fit(fx_ar(kb->image), 262, 130, &w, &h); color_t K = fx_avg(kb->image, GREY);
            fx_grad(0, 0, 640, 240, fx_dim(K, .1f), fx_dim(K, .5f));
            fx_box(kb->image, 468, 116, w, h, .34f + .06f * sinf(get_ticks_ms() * .0011f), 0, 0, 1, false);
        }
    }
    fx_halftone(0, 0, 360, 240, -1, 0, -350, 20, RGB(0x06, 0x06, 0x0A));
    fx_grad(0, 164, 640, 240, RGBA32(6, 6, 10, 0), RGBA32(6, 6, 10, 0xE8));
    char b[64], c[24];
    { char u[40]; fx_up(u, sizeof u, shelves[active_shelf].name); fx_put(FNT_HEAD, 40, 36, WHITE, u, strlen(u)); int w = p_text_w(FNT_HEAD, u); bold_count(c, sizeof c); fx_put(FNT_LIST, 54 + w, 36, GREY, c, strlen(c)); }
    t_rshade(388, 21, 612, 41, 10, RGBA32(6, 6, 10, 0xC0));
    fx_btns(602, 36, "A:PLAY|R:MENU", HI, INK, GREY, INK, WHITE);
    bold_list(menu, 44, 262, 48, 7, 15, 3, WHITE, HI, INK, 0);
    int xe = 40;
    if (sel_logo && sel_logo_fav == sfi && sel_logo->image) {
        surface_t *lg = sel_logo->image; float k = lg->height > 46 ? 46.f / lg->height : 1;
        rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_alphacompare(1); rdpq_tex_blit(lg, 40, 207 - (int)(lg->height * k), &(rdpq_blitparms_t){ .scale_x = k, .scale_y = k }); rdpq_mode_pop();
        fx_sub[0] = k_src[0] = 0; t_star_at(56 + (int)(lg->width * k), 188);
    } else if (sel_logo_fav == sfi) { fx_title(FNT_DISP, 40 + (int)(26 * fx_ease(ts, 260)) * fx_dir, 203, 550, 1, 28, ALIGN_LEFT, WHITE, RGBA32(0, 0, 0, 0xFF), car_title(menu, ec, sfi), &xe); t_star_at(xe + 20, 190); }
    char y[8]; t_year(y, sizeof y); fx_dev(b, sizeof b, 340); fx_put(fx_devf, 40, 221, HI, b, strlen(b));
    int mx = 40 + (b[0] ? p_text_w(fx_devf, b) + 14 : 0); fx_put(FNT_HEAD, mx, 221, WHITE, y, strlen(y)); mx += y[0] ? p_text_w(FNT_HEAD, y) + 14 : 0;
    bdg_home(menu, mx, 221, 610, GREY);
    if (ts > 900 && lv_draw(menu, 412, 142, 192, 66)) { t_frame(408, 140, 608, 210, 4, WHITE); }
}
