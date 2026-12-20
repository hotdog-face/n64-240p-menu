#include <video_sync.h>
/* ==================================================================
   Home-screen THEMES (v29). Included from games_grid.c after theme_paint.inc
   (reuses its p_rbox / p_obox / p_art / p_text_w / p_sprite helpers).
   settings.theme: 0 Paint (default), 1 Pikachu, 2 Japan box, 3 Classic,
   4 iQue, 5 Grape, 6 64DD, 7 Original (the v28 carousel).
   640x240, pixels 1:2 tall: every vertical size is half the square size.
   Safe area on the user's CRT: x 32..608, y 30..216.
   ================================================================== */

#define THEME_PAINT     0
#define THEME_PIKACHU   1
#define THEME_JAPAN     2
#define THEME_CLASSIC   3
#define THEME_IQUE      4
#define THEME_GRAPE     5
#define THEME_DD        6
#define THEME_ORIGINAL  7
#define THEME_COUNT     8

static const char *theme_names[THEME_COUNT] = {
    "Paint", "Pikachu", "Japan Box", "Classic", "iQue", "Grape", "Showcase", "Original",
};
#define THEME_PICK      7   /* themes the user can pick (Original is retired: no way back into it) */

#define RGB(r, g, b)  RGBA32((r), (g), (b), 0xFF)
#define T_NONE        RGBA32(0, 0, 0, 0)

/* Text in any colour: restyles slot STL_INK of that font just before printing.
   Every theme sets colours per print, so no theme leaks colours into another. */
static void t_text(int font, int x, int y, int w, int align, color_t c, color_t oc, const char *s) {
    rdpq_font_t *f = (rdpq_font_t *)rdpq_text_get_font(font);
    if (!f || !s) return;
    rdpq_font_style(f, STL_INK, &(rdpq_fontstyle_t){ .color = c, .outline_color = oc });
    rdpq_text_printn(&(rdpq_textparms_t){ .style_id = STL_INK, .width = w, .align = align,
                                          .wrap = w ? WRAP_ELLIPSES : WRAP_NONE },
                     font, x, y, s, strlen(s));
}

/* Wrapped text block (description etc.), clipped to h rows. */
static void t_para(int font, int x, int y, int w, int h, color_t c, const char *s) {
    rdpq_font_t *f = (rdpq_font_t *)rdpq_text_get_font(font);
    if (!f || !s || !s[0]) return;
    rdpq_font_style(f, STL_INK, &(rdpq_fontstyle_t){ .color = c, .outline_color = T_NONE });
    rdpq_text_printn(&(rdpq_textparms_t){ .style_id = STL_INK, .width = w, .height = h, .wrap = WRAP_WORD },
                     font, x, y, s, strlen(s));
}

/* Translucent rectangle (alpha in c.a). */
static void t_shade(int x0, int y0, int x1, int y1, color_t c) {
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_set_prim_color(c);
        rdpq_fill_rectangle(x0, y0, x1, y1);
    rdpq_mode_pop();
}

/* Translucent rounded box (same corner shape as p_rbox). */
static void t_rshade(int x0, int y0, int x1, int y1, int r, color_t c) {
    int ry = r / 2;
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_set_prim_color(c);
        for (int k = 0; k < ry; k++) {
            float dy = (float)r - (2.0f * k + 1.0f);
            int ix = (int)((float)r - sqrtf((float)(r * r) - dy * dy) + 0.5f);
            rdpq_fill_rectangle(x0 + ix, y0 + k, x1 - ix, y0 + k + 1);
            rdpq_fill_rectangle(x0 + ix, y1 - k - 1, x1 - ix, y1 - k);
        }
        rdpq_fill_rectangle(x0, y0 + ry, x1, y1 - ry);
    rdpq_mode_pop();
}

/* Outline only (w px sides, w/2 rows top/bottom). */
static void t_frame(int x0, int y0, int x1, int y1, int w, color_t c) {
    int wy = w / 2; if (wy < 1) wy = 1;
    ui_components_box_draw(x0, y0, x1, y0 + wy, c);
    ui_components_box_draw(x0, y1 - wy, x1, y1, c);
    ui_components_box_draw(x0, y0, x0 + w, y1, c);
    ui_components_box_draw(x1 - w, y0, x1, y1, c);
}

/* Cover of favourite position i (in sort order) fitted and centred in a w x h box.
   Returns the drawn rectangle; a dark tile stands in until the art has loaded. */
typedef struct { int x0, y0, x1, y1; bool ok; } t_rect_t;

/* Width/height (square pixels) of favourite i's cover: the real art once loaded, else
   a guess: Japanese boxes are portrait, US/EU N64 boxes landscape. */
static float t_aspect(int i) {
    if (i < 0 || i >= fav_count) return 1.0f;
    component_boxart_t *b = boxart_cache[fav_indices[i]];
    if (b && !b->loading && b->image && b->image->height) return (float)b->image->width / b->image->height;
    return fav_entry_cache[fav_indices[i]].destination_code == 'J' ? 112.0f / 158.0f : 158.0f / 112.0f;
}
static menu_t *t_menu = NULL;   /* set by draw_home_theme, for placeholder names */
static const char *t_row_name(menu_t *menu, int i, char *buf, int n);
static t_rect_t t_cover(int i, int x, int y, int w, int h, color_t ph) {
    t_rect_t r = { x, y, x + w, y + h, false };
    if (i < 0 || i >= fav_count) return r;
    component_boxart_t *b = boxart_cache[fav_indices[i]];
    if (b && !b->loading && b->image) {
        surface_t *img = b->image;
        float sx = (float)w / img->width, sy = (float)(h * 2) / img->height;
        float sc = (sx < sy) ? sx : sy;
        int dw = (int)(img->width * sc), dh = (int)(img->height * sc / 2);
        r.x0 = x + (w - dw) / 2; r.y0 = y + (h - dh) / 2; r.x1 = r.x0 + dw; r.y1 = r.y0 + dh; r.ok = true;
        p_art(img, r.x0, r.y0, w, h, 0.0f, NULL, NULL);
    } else {
        float a = t_aspect(i);
        int pw = (int)(h * 2 * a), ph2 = h;
        if (pw > w) { pw = w; ph2 = (int)(w / a / 2); }
        r.x0 = x + (w - pw) / 2; r.x1 = r.x0 + pw;
        r.y0 = y + (h - ph2) / 2; r.y1 = r.y0 + ph2;
        /* still loading (or no art): a soft tile with the name on it, never an empty box */
        color_t tile = RGBA32(ph.r, ph.g, ph.b, 0x70);
        t_rshade(r.x0, r.y0, r.x1, r.y1, 4, tile);
        if (t_menu && r.x1 - r.x0 >= 40 && r.y1 - r.y0 >= 20) {
            char nb[64]; const char *nm = t_row_name(t_menu, i, nb, sizeof nb);
            int lum = ph.r * 3 + ph.g * 6 + ph.b;
            color_t ink = lum > 1300 ? RGBA32(0x30, 0x30, 0x38, 0xFF) : RGBA32(0xF0, 0xF0, 0xF0, 0xFF);
            t_para(FNT_SMALL, r.x0 + 3, (r.y0 + r.y1) / 2 - 7, r.x1 - r.x0 - 6, 24, ink, nm);
        }
    }
    return r;
}

/* Gameplay screenshot of the selection fitted in a box; returns the drawn rect. */
static t_rect_t t_snap(int x, int y, int w, int h, color_t ph) {
    t_rect_t r = { x, y, x + w, y + h, false };
    component_boxart_t *sb = insp_boxart;
    if (sb && !sb->loading && sb->image) {
        surface_t *img = sb->image;
        float sx = (float)w / img->width, sy = (float)(h * 2) / img->height;
        float sc = (sx < sy) ? sx : sy;
        int dw = (int)(img->width * sc), dh = (int)(img->height * sc / 2);
        r.x0 = x + (w - dw) / 2; r.y0 = y + (h - dh) / 2; r.x1 = r.x0 + dw; r.y1 = r.y0 + dh; r.ok = true;
        p_art(img, r.x0, r.y0, w, h, 0.0f, NULL, NULL);
    } else {
        ui_components_box_draw(x, y, x + w, y + h, ph);
    }
    return r;
}

/* Sliding row of covers around the selection (uses car_pos for smooth scroll).
   Side covers are hs rows tall, the selection hsel; drawn far-to-near so the
   selection sits on top. Returns the selection's rect. */
static t_rect_t t_row(int cx, int cy, int hsel, int hs, int spacing, int y0, int y1, color_t ph) {
    t_rect_t sel = { 0 };
    rdpq_set_scissor(0, y0, DISPLAY_WIDTH, y1);
    for (int ring = 4; ring >= 0; ring--) {
        for (int side = -1; side <= 1; side += 2) {
            if (ring == 0 && side == 1) continue;
            int i = sel_fav + ring * side;
            if (i < 0 || i >= fav_count) continue;
            float d = (float)i - car_pos;
            float ad = d < 0 ? -d : d;
            float f = ad >= 1.0f ? 0.0f : 1.0f - ad;            /* 1 at the selection */
            int h = hs + (int)((hsel - hs) * f);
            int w = (int)(h * 2 * t_aspect(i));
            if (w > spacing - 8 + (i == sel_fav ? 2 * (hsel - hs) : 0)) w = spacing - 8 + (i == sel_fav ? 2 * (hsel - hs) : 0);
            int x = cx + (int)(d * spacing) + (d > 0 ? (hsel - hs) : d < 0 ? -(hsel - hs) : 0) - w / 2;
            t_rect_t r = t_cover(i, x, cy - h / 2, w, h, ph);
            if (i == sel_fav) sel = r;
        }
    }
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    return sel;
}

/* Small helpers for the selection's facts. */
static const char *t_year(char *buf, int n) {
    buf[0] = '\0';
    if (!inspect_has_meta) return buf;
    const char *rel = inspect_meta.release_us ? inspect_meta.release_us
                    : inspect_meta.release_jp ? inspect_meta.release_jp : inspect_meta.release_eu;
    if (rel && strlen(rel) >= 4) snprintf(buf, n, "%.4s", rel);
    return buf;
}
static const char *t_dev(void) {
    return (inspect_has_meta && inspect_meta.developer && inspect_meta.developer[0]) ? inspect_meta.developer : "";
}
static const char *t_desc(void) {
    return (inspect_has_meta && inspect_meta.description) ? inspect_meta.description : "";
}
static const char *t_save_name(rom_save_type_t s) {
    switch (s) {
        case SAVE_TYPE_EEPROM_4KBIT:  return "EEP4K";
        case SAVE_TYPE_EEPROM_16KBIT: return "EEP16K";
        case SAVE_TYPE_SRAM_256KBIT:  return "SRAM";
        case SAVE_TYPE_SRAM_BANKED:   return "SRAM768";
        case SAVE_TYPE_SRAM_1MBIT:    return "SRAM1M";
        case SAVE_TYPE_FLASHRAM_1MBIT:
        case SAVE_TYPE_FLASHRAM_PKST2: return "FLASH";
        default: return "NONE";
    }
}
/* "year · developer" style line into buf. */
static const char *t_meta_line(char *buf, int n, const char *sep) {
    char y[8]; t_year(y, sizeof y);
    const char *d = t_dev();
    snprintf(buf, n, "%s%s%s", y, (y[0] && d[0]) ? sep : "", d);
    return buf;
}

/* Big title that fits: if the full title is too wide for the big font, drop its
   subtitle (after ": ", " - " or " (") first; ellipsis only as a last resort. */

/* ---- Star badge (C-Right). Pops on (overshoot + white flash), drops off (falls and fades).
   Drawn after the selected title by t_title; t_star_menu is set by draw_home_theme. ---- */
static menu_t *t_star_menu = NULL;
static float t_star_rot = 0.0f;   /* radians; only the un-star animation spins it */
static void t_star_shape(float cx, float cy, float R, color_t c) {
    /* 240p: lines are twice as tall as pixels are wide, so halve the vertical radius */
    float px[10], py[10];
    for (int k = 0; k < 10; k++) {
        float a = -1.5707963f + t_star_rot + k * 0.6283185f;
        float r = (k & 1) ? R * 0.46f : R;
        px[k] = cx + r * cosf(a); py[k] = cy + r * sinf(a) * 0.5f;
    }
    rdpq_set_prim_color(c);
    for (int k = 0; k < 10; k++) {
        float v0[2] = { cx, cy }, v1[2] = { px[k], py[k] }, v2[2] = { px[(k + 1) % 10], py[(k + 1) % 10] };
        rdpq_triangle(&TRIFMT_FILL, v0, v1, v2);
    }
}
static void t_star_draw(float cx, float cy, float R, int alpha, bool flash) {
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        t_star_shape(cx + 1.5f, cy + 1.5f, R + 2.5f, RGBA32(0x18, 0x14, 0x1C, alpha * 3 / 4));   /* shadow */
        t_star_shape(cx, cy, R + 2.5f, RGBA32(0x18, 0x14, 0x1C, alpha));                       /* ink edge */
        t_star_shape(cx, cy, R, flash ? RGBA32(0xFF, 0xFF, 0xFF, alpha) : RGBA32(0xFF, 0xCC, 0x20, alpha));
    rdpq_mode_pop();
}
/* star for the selected game at (x, cy): static when starred, animated right after a toggle */
static void t_star_at(int x, int cy) {
    if (!t_star_menu || fav_count <= 0) return;
    int fi = fav_indices[sel_fav];
    uint32_t t = get_ticks_ms() - star_fx_t0;
    bool anim = (fi == star_fx_fav) && t < 520;
    if (anim && star_fx_on) {
        float s = (t < 170) ? 1.6f * t / 170.0f : 1.6f - 0.6f * (t - 170) / 350.0f;
        t_star_draw(x, cy, 9.0f * s, 255, t < 110);
    } else if (anim && !star_fx_on && t < 300) {
        /* un-star: a tiny lift, then it spins down to nothing with a soft puff of dust */
        float s, f = t / 300.0f;
        if (t < 60) s = 1.0f + 0.18f * t / 60.0f;
        else { float g = (t - 60) / 240.0f; s = 1.18f * (1.0f - g * g); }
        t_star_rot = f * f * 2.4f;
        t_star_draw(x, cy, 9.0f * s, 255 - (int)(120 * f), false);
        t_star_rot = 0.0f;
        if (t > 60) {
            float g = (t - 60) / 240.0f; int al = (int)(170 * (1.0f - g));
            rdpq_mode_push();
                rdpq_set_mode_standard();
                rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
                rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
                rdpq_set_prim_color(RGBA32(0xB0, 0xA8, 0x98, al));
                for (int k = 0; k < 6; k++) {
                    float a = k * 1.0472f + 0.5f, r = 6.0f + 12.0f * g;
                    int px = x + (int)(r * cosf(a)), py = cy + (int)(r * sinf(a) * 0.5f);
                    rdpq_fill_rectangle(px - 1, py, px + 1, py + 1);
                }
            rdpq_mode_pop();
        }
    } else if (star_has(t_star_menu, fi)) {
        t_star_draw(x, cy, 9.0f, 255, false);
    }
}
static int t_title_lines = 1;   /* lines the last t_title used (1 or 2) */
static void t_title(int x, int y, int w, int align, color_t c, color_t oc, const char *s) {
    t_title_lines = 1;
    char buf[64];
    snprintf(buf, sizeof buf, "%s", s ? s : "");
    /* The ink box (bbox) is narrower than the advance the layout uses, so allow one
       letter of slack; otherwise a title that "fits" still gets an ellipsis. */
    int fit = w;
    /* A special edition's name IS its subtitle ("Mario Kart 64: Amped Up"): never cut it. */
    bool keep_sub = sel_fav >= 0 && sel_fav < fav_count && fav_entry_cache[fav_indices[sel_fav]].special >= 0;
    if (!keep_sub && p_text_w(FNT_BIG, buf) > fit) {
        const char *cuts[3] = { ": ", " - ", " (" };
        for (int k = 0; k < 3; k++) { char *p = strstr(buf, cuts[k]); if (p && p != buf) *p = 0; }
    }
    if (p_text_w(FNT_BIG, buf) <= fit) {
        int sx = (align == ALIGN_CENTER) ? x - 12 : (align == ALIGN_RIGHT) ? x - 24 : x;
        t_text(FNT_BIG, sx, y, w + 24, align, c, oc, buf);
        int tw = p_text_w(FNT_BIG, buf);
        int x1 = (align == ALIGN_CENTER) ? x + (w + tw) / 2 : (align == ALIGN_RIGHT) ? x + w : x + tw;
        t_star_at((x1 + 16 < x + w + 14) ? x1 + 16 : x + w + 14, y - 9);
        return; }
    /* still too long for the big letters: the whole title in the regular font */
    int tw = p_text_w(FNT_SMALL, s);
    if (tw <= w) {
        t_text(FNT_SMALL, x, y - 4, w, align, c, oc, s);
        int x1 = (align == ALIGN_CENTER) ? x + (w + tw) / 2 : (align == ALIGN_RIGHT) ? x + w : x + tw;
        t_star_at(x1 + 14, y - 9);
    } else {   /* two lines, word-wrapped, instead of cutting the name off */
        t_title_lines = 2;
        rdpq_font_t *f = (rdpq_font_t *)rdpq_text_get_font(FNT_SMALL);
        if (f) rdpq_font_style(f, STL_INK, &(rdpq_fontstyle_t){ .color = c, .outline_color = oc });
        rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK, .width = w, .height = 26, .align = align,
                                             .wrap = WRAP_WORD, .line_spacing = -2 }, FNT_SMALL, x, y - 11, s);
        t_star_at(x + w + 14, y - 13);
    }
}

/* A round controller-style button glyph with a letter, then its label. Returns x after. */
static int t_button(int x, int y, char letter, color_t bg, color_t fg, const char *label, color_t lc) {
    char s[2] = { letter, 0 };
    int lw = p_text_w(FNT_SMALL, s);
    int bw = lw + 12 > 24 ? lw + 12 : 24;
    p_rbox(x, y - 11, x + bw, y + 2, 10, bg);
    t_text(FNT_SMALL, x + (bw - lw) / 2, y - 1, 0, ALIGN_LEFT, fg, T_NONE, s);
    t_text(FNT_SMALL, x + bw + 5, y - 1, 0, ALIGN_LEFT, lc, T_NONE, label);
    return x + bw + 5 + p_text_w(FNT_SMALL, label) + 16;
}

/* ================================================================
   1. PIKACHU EDITION: yellow and blue like the console. Diagonal
   stripes, a sliding cover shelf, big title on the blue half.
   ================================================================ */
static void draw_theme_pikachu(menu_t *menu) {
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);
    const color_t YEL = RGB(0xF8, 0xC8, 0x18), YEL2 = RGB(0xF0, 0xB4, 0x10);
    const color_t BLU = RGB(0x20, 0x48, 0xA8), NAVY = RGB(0x14, 0x2C, 0x70), RED = RGB(0xE0, 0x30, 0x28);

    ui_components_box_draw(0, 0, DISPLAY_WIDTH, 132, YEL);
    rdpq_mode_push();
    rdpq_set_mode_fill(YEL2);
    for (int y = 0; y < 132; y += 2)                      /* 45-degree stripes (2 rows = 4 px) */
        for (int x0 = -240 + ((y * 2) % 48); x0 < DISPLAY_WIDTH; x0 += 48)
            if (x0 + 20 > 0) rdpq_fill_rectangle(x0 < 0 ? 0 : x0, y, x0 + 20, y + 2);
    rdpq_mode_pop();
    ui_components_box_draw(0, 132, DISPLAY_WIDTH, DISPLAY_HEIGHT, BLU);
    ui_components_box_draw(0, 132, DISPLAY_WIDTH, 134, NAVY);

    t_text(FNT_BIG, 48, 56, 0, ALIGN_LEFT, NAVY, T_NONE, "GAME SHELF");
    char line[64];
    snprintf(line, sizeof line, "%s  -  %d games", shelves[active_shelf].name, fav_count);
    t_text(FNT_SMALL, 48, 70, 0, ALIGN_LEFT, NAVY, T_NONE, line);
    snprintf(line, sizeof line, "%d / %d", sel_fav + 1, fav_count);
    t_text(FNT_SMALL, 452, 56, 156, ALIGN_RIGHT, NAVY, T_NONE, line);

    t_rect_t s = t_row(320, 104, 54, 44, 150, 74, 132, NAVY);
    if (s.x1 > s.x0) t_frame(s.x0 - 4, s.y0 - 2, s.x1 + 4, s.y1 + 2, 3, RED);

    const char *title = car_title(menu, ec, sfi);
    t_title(48, 168, 390, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), NAVY, title);
    t_text(FNT_SMALL, 48, 184, 380, ALIGN_LEFT, YEL, T_NONE, t_meta_line(line, sizeof line, "  -  "));
    int x = 48;
    x = t_button(x, 206, 'A', RED, RGB(0xFF, 0xFF, 0xFF), "Play", RGB(0xFF, 0xFF, 0xFF));
    x = t_button(x, 206, 'R', RGB(0x30, 0xA0, 0x48), RGB(0xFF, 0xFF, 0xFF), "Menu", RGB(0xFF, 0xFF, 0xFF));
    x = t_button(x, 206, 'L', YEL, NAVY, "Shelf", RGB(0xFF, 0xFF, 0xFF));
    (void)t_button(x, 206, 'Z', YEL, NAVY, "Random", RGB(0xFF, 0xFF, 0xFF));

    p_rbox(446, 144, 606, 206, 8, RGB(0xFF, 0xFF, 0xFF));
    t_snap(450, 146, 152, 58, NAVY);
}

/* ================================================================
   2. JAPAN BOX: the big front cover on a pale grey page, an info
   card with coloured chips, a strip of small covers.
   ================================================================ */
/* Japan Box hero: the sharp cover baked at display size (1:1 blit), else the small front scaled */
static t_rect_t t_hero(int x, int y, int w, int h) {
    component_boxart_t *sb = insp_boxart;
    if (insp_is_hero && sb && !sb->loading && sb->image && insp_boxart_fav == fav_indices[sel_fav]) {
        surface_t *img = sb->image;
        int dw = img->width, dh = img->height;
        t_rect_t r = { x + (w - dw) / 2, y + (h - dh) / 2, 0, 0, true };
        r.x1 = r.x0 + dw; r.y1 = r.y0 + dh;
        rdpq_mode_push(); rdpq_set_mode_copy(false);
        rdpq_tex_blit(img, r.x0, r.y0, NULL);
        rdpq_mode_pop();
        return r;
    }
    return t_cover(sel_fav, x, y, w, h, RGB(0xC4, 0xC4, 0xCA));
}

static void draw_theme_japan(menu_t *menu) {
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);
    const color_t PAGE = RGB(0xE4, 0xE2, 0xDE), WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x1C, 0x1C, 0x22);
    const color_t RED = RGB(0xD8, 0x20, 0x28), BLU = RGB(0x20, 0x50, 0xC0), GRN = RGB(0x20, 0x90, 0x40), YEL = RGB(0xF0, 0xB0, 0x10);
    const color_t GREY = RGB(0x70, 0x70, 0x78);

    /* paper page with a white header band (the spine of a Japanese box) */
    ui_components_box_draw(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, PAGE);
    ui_components_box_draw(0, 0, DISPLAY_WIDTH, 44, WHITE);
    ui_components_box_draw(0, 44, DISPLAY_WIDTH, 46, RED);
    t_text(FNT_SMALL, 36, 37, 0, ALIGN_LEFT, RED, T_NONE, "NINTENDO 64");
    {   const char *jp = "\xE3\x82\xBD\xE3\x83\x95\xE3\x83\x88\xE4\xB8\x80\xE8\xA6\xA7";   /* "soft ichiran" = game list */
        t_text(FNT_SMALL, 200, 37, 0, ALIGN_LEFT, INK, T_NONE, jp);
        char sh[48]; snprintf(sh, sizeof sh, "%s", shelves[active_shelf].name);
        t_text(FNT_SMALL, 200 + p_text_w(FNT_SMALL, jp) + 14, 37, 0, ALIGN_LEFT, GREY, T_NONE, sh); }
    char cnt[24]; snprintf(cnt, sizeof cnt, "%d / %d", sel_fav + 1, fav_count);
    t_text(FNT_SMALL, 400, 37, 130, ALIGN_RIGHT, GREY, T_NONE, cnt);
    const color_t sq[4] = { RED, YEL, GRN, BLU };
    for (int k = 0; k < 4; k++) ui_components_box_draw(540 + k * 16, 29, 554 + k * 16, 38, sq[k]);

    /* the box, as big and sharp as the page allows, with a paper shadow. A new pick slides in. */
    static int last_sel = -1; static uint32_t slide_t0 = 0;
    if (sel_fav != last_sel) { last_sel = sel_fav; slide_t0 = get_ticks_ms(); }
    uint32_t st = get_ticks_ms() - slide_t0;
    int slide = st < 160 ? (int)(14.0f * (1.0f - st / 160.0f) * (1.0f - st / 160.0f)) : 0;
    t_rect_t c = t_hero(30 - slide, 54, 252, 160);
    if (c.x1 > c.x0) {
        t_shade(c.x0 + 5, c.y1, c.x1 + 5, c.y1 + 3, RGBA32(0, 0, 0, 0x40));
        t_shade(c.x1, c.y0 + 3, c.x1 + 5, c.y1, RGBA32(0, 0, 0, 0x40));
    }

    /* info card */
    const int cx0 = 298, cx1 = 610;
    p_rbox(cx0, 54, cx1, 166, 8, WHITE);
    const char *title = car_title(menu, ec, sfi);
    t_title(cx0 + 14, 80, cx1 - cx0 - 40, ALIGN_LEFT, INK, T_NONE, title);
    int dy = (t_title_lines > 1) ? 8 : 0;   /* a two-line title pushes the rest down */
    t_text(FNT_SMALL, cx0 + 14, 94 + dy, cx1 - cx0 - 28, ALIGN_LEFT, GREY, T_NONE, t_dev());
    char y[8], tag[24]; t_year(y, sizeof y);
    int x = cx0 + 14;
    if (y[0]) { snprintf(tag, sizeof tag, "%s", y); x = p_tag(x, 101 + dy, tag, GRN); }
    if (ec->game_code[0] == 'N' || ec->game_code[0] == 'C' || ec->game_code[0] == 'D')
        x = p_tag(x, 101 + dy, region_label(ec->destination_code), BLU);
    if (ec->has_save > 0) x = p_tag(x, 101 + dy, "Saved", RED);
    if (vid_available(menu)) x = p_tag(x, 101 + dy, "Video: R", RGB(0x70, 0x40, 0xC0));
    t_para(FNT_SMALL, cx0 + 14, 132 + dy, cx1 - cx0 - 28, 30 - dy, INK, t_desc());

    /* strip of neighbouring covers; the picked one sits a little larger in a red frame */
    const int slot = 44, mid = (cx0 + cx1) / 2;
    for (int i = sel_fav - 3; i <= sel_fav + 3; i++) {
        if (i < 0 || i >= fav_count || i == sel_fav) continue;
        int x0 = mid + (i - sel_fav) * slot - 19;
        t_cover(i, x0, 175, 38, 32, RGB(0xD2, 0xD0, 0xCC));
    }
    {   t_rect_t r = t_cover(sel_fav, mid - 23, 171, 46, 40, RGB(0xD2, 0xD0, 0xCC));
        if (r.x1 > r.x0) t_frame(r.x0 - 3, r.y0 - 3, r.x1 + 3, r.y1 + 3, 2, RED); }

    /* how to use it, in the N64's own button colours */
    const color_t NA = RGB(0x24, 0x48, 0xC8), NC = RGB(0xF0, 0xB8, 0x10), NG = RGB(0x6C, 0x6C, 0x74);
    int hx = 36;
    hx = t_button(hx, 233, 'A', NA, WHITE, "Play", INK);
    hx = t_button(hx, 233, '>', NC, INK, "Star", INK);        /* yellow C-button, arrow = C-Right */
    hx = t_button(hx, 233, 'L', NG, WHITE, "Shelf", INK);
    hx = t_button(hx, 233, 'R', NG, WHITE, "Menu", INK);
    (void)t_button(hx, 233, 'Z', NG, WHITE, "Surprise", INK);
}

/* ================================================================
   3. CLASSIC: dark, the console's four colours, covers on a shelf
   with a reflection, a centred title.
   ================================================================ */
static void draw_theme_classic(menu_t *menu) {
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);
    const color_t BG = RGB(0x12, 0x12, 0x16), GREY = RGB(0x90, 0x90, 0x98), WHITE = RGB(0xF0, 0xF0, 0xF4);

    ui_components_box_draw(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, BG);
    ui_components_box_draw(0, 128, DISPLAY_WIDTH, 129, RGB(0x26, 0x26, 0x2E));   /* shelf edge */

    const color_t sq[4] = { RGB(0xE0, 0x30, 0x28), RGB(0xF0, 0xB8, 0x10), RGB(0x20, 0xA0, 0x40), RGB(0x20, 0x58, 0xD0) };
    for (int k = 0; k < 4; k++)
        ui_components_box_draw(44 + (k & 1) * 12, 34 + (k >> 1) * 6, 54 + (k & 1) * 12, 39 + (k >> 1) * 6, sq[k]);
    char line[64];
    snprintf(line, sizeof line, "%s games", shelves[active_shelf].name);
    t_text(FNT_BIG, 76, 48, 0, ALIGN_LEFT, WHITE, T_NONE, line);
    snprintf(line, sizeof line, "%d / %d", sel_fav + 1, fav_count);
    t_text(FNT_SMALL, 452, 46, 156, ALIGN_RIGHT, GREY, T_NONE, line);

    t_rect_t s = t_row(320, 92, 70, 50, 160, 52, 132, RGB(0x2A, 0x2A, 0x32));
    /* reflection: the selection's cover flipped under it, darkened */
    component_boxart_t *b = boxart_cache[sfi];
    if (s.ok && b && !b->loading && b->image) {
        surface_t *img = b->image;
        float sc = (float)(s.x1 - s.x0) / img->width;
        int rh = 14;
        rdpq_set_scissor(0, s.y1 + 1, DISPLAY_WIDTH, s.y1 + 1 + rh);
        rdpq_mode_push();
            rdpq_set_mode_standard();
            rdpq_mode_filter(FILTER_BILINEAR);
            rdpq_tex_blit(img, s.x0, s.y1 + 1 + (s.y1 - s.y0), &(rdpq_blitparms_t){ .scale_x = sc, .scale_y = -sc / 2 });
        rdpq_mode_pop();
        rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        for (int k = 0; k < rh; k += 2)
            t_shade(s.x0, s.y1 + 1 + k, s.x1, s.y1 + 3 + k, RGBA32(0x12, 0x12, 0x16, 0x90 + k * 7));
    }

    const char *title = car_title(menu, ec, sfi);
    if (sel_logo && sel_logo_fav == sfi && sel_logo->image) {   /* the game's own logo, 1:1 */
        surface_t *lg = sel_logo->image;
        rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_alphacompare(1);
        rdpq_tex_blit(lg, 320 - lg->width / 2, 178 - lg->height, NULL);
        rdpq_mode_pop();
    } else t_title(40, 172, 560, ALIGN_CENTER, WHITE, T_NONE, title);
    t_text(FNT_SMALL, 40, 190, 560, ALIGN_CENTER, GREY, T_NONE, t_meta_line(line, sizeof line, "   -   "));
    int x = 186;
    x = t_button(x, 210, 'A', RGB(0x20, 0x58, 0xD0), WHITE, "Play", WHITE);
    x = t_button(x, 210, 'R', RGB(0x20, 0xA0, 0x40), WHITE, "Menu", WHITE);
    x = t_button(x, 210, 'L', RGB(0x60, 0x60, 0x68), WHITE, "Shelf", WHITE);
    (void)t_button(x, 210, 'Z', RGB(0xF0, 0xB8, 0x10), BG, "Random", WHITE);
}

/* ================================================================
   4. iQue: light and tidy. Shelf tabs, a 4x2 page of covers, a card
   with the screenshot, facts and a Play pill.
   ================================================================ */
static void draw_theme_ique(menu_t *menu) {
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);
    const color_t BG = RGB(0xEC, 0xEF, 0xF4), WHITE = RGB(0xFF, 0xFF, 0xFF), INK = RGB(0x22, 0x26, 0x30);
    const color_t BLU = RGB(0x18, 0x6C, 0xE0), GREY = RGB(0x70, 0x76, 0x80);

    ui_components_box_draw(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, BG);

    /* shelf tabs: the active one in a blue pill */
    int x = 44;
    for (int k = 0; k < SHELF_COUNT; k++) {
        const char *n = shelves[k].name;
        int w = p_text_w(FNT_SMALL, n) + 20;
        if (x + w > 604) break;
        if (k == active_shelf) {
            p_rbox(x, 33, x + w, 47, 12, BLU);
            t_text(FNT_SMALL, x, 44, w, ALIGN_CENTER, WHITE, T_NONE, n);
        } else {
            t_text(FNT_SMALL, x, 44, w, ALIGN_CENTER, GREY, T_NONE, n);
        }
        x += w + 6;
    }

    /* 4 x 2 page of covers */
    const int cols = 4, per = 8, tw = 86, th = 66, gx = 92, gy = 74;
    int page0 = (sel_fav / per) * per;
    for (int k = 0; k < per; k++) {
        int i = page0 + k;
        if (i >= fav_count) break;
        int tx = 40 + (k % cols) * gx, ty = 58 + (k / cols) * gy;
        bool on = (i == sel_fav);
        if (on) p_rbox(tx - 3, ty - 2, tx + tw + 3, ty + th + 2, 8, BLU);
        t_rshade(tx + 2, ty + 2, tx + tw + 2, ty + th + 2, 6, RGBA32(0, 0, 0, 0x18));
        p_rbox(tx, ty, tx + tw, ty + th, 6, WHITE);
        (void)t_cover(i, tx + 5, ty + 3, tw - 10, th - 6, RGB(0xC8, 0xCC, 0xD4));
    }
    char line[64];
    snprintf(line, sizeof line, "%d / %d", sel_fav + 1, fav_count);
    t_text(FNT_SMALL, 40, 212, 0, ALIGN_LEFT, GREY, T_NONE, line);

    /* detail card */
    t_rshade(418, 56, 610, 206, 10, RGBA32(0, 0, 0, 0x20));
    p_rbox(414, 53, 606, 203, 10, WHITE);
    t_snap(422, 57, 176, 56, RGB(0xC8, 0xCC, 0xD4));
    const char *title = car_title(menu, ec, sfi);
    t_text(FNT_SMALL, 424, 128, 176, ALIGN_LEFT, INK, T_NONE, title);
    { int tw = p_text_w(FNT_SMALL, title); if (tw > 160) tw = 160; t_star_at(424 + tw + 12, 123); }
    char y[8]; t_year(y, sizeof y);
    { const char *dv = t_dev(); snprintf(line, sizeof line, "%s%s%s", y, (y[0] && dv[0]) ? "  -  " : "", dv); }
    t_text(FNT_SMALL, 424, 141, 176, ALIGN_LEFT, GREY, T_NONE, line);
    t_para(FNT_SMALL, 424, 147, 176, 30, INK, t_desc());
    p_rbox(424, 184, 596, 198, 14, BLU);
    t_text(FNT_SMALL, 424, 195, 172, ALIGN_CENTER, WHITE, T_NONE, "A   Play");

    x = 150;
    x = t_button(x, 213, 'R', RGB(0xB8, 0xBC, 0xC4), WHITE, "Menu", GREY);
    x = t_button(x, 213, 'L', RGB(0xB8, 0xBC, 0xC4), WHITE, "Shelves", GREY);
    (void)t_button(x, 213, 'Z', RGB(0xB8, 0xBC, 0xC4), WHITE, "Random", GREY);
}

/* ================================================================
   5. GRAPE: the see-through purple console. Glassy panels on a
   violet gradient, covers in a glass tray, title and blurb below.
   ================================================================ */
static void draw_theme_grape(menu_t *menu) {
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);
    const color_t WHITE = RGB(0xFF, 0xFF, 0xFF), LILAC = RGB(0xD8, 0xC8, 0xF4);

    for (int k = 0; k < 12; k++) {                               /* violet gradient */
        int r = 0x70 - k * 4, g = 0x48 - k * 2, b = 0xB8 - k * 5;
        ui_components_box_draw(0, k * 20, DISPLAY_WIDTH, k * 20 + 20, RGB(r, g, b));
    }
    /* soft glows (big translucent blobs) */
    t_rshade(380, 40, 640, 150, 60, RGBA32(0xB0, 0x90, 0xFF, 0x30));
    t_rshade(0, 120, 260, 240, 60, RGBA32(0x60, 0x30, 0xA0, 0x40));

    t_text(FNT_BIG, 48, 54, 0, ALIGN_LEFT, WHITE, T_NONE, shelves[active_shelf].name);
    const color_t dots[6] = { RGB(0x96, 0x50, 0xD2), RGB(0x30, 0xA0, 0x50), RGB(0x30, 0xA8, 0xE0),
                              RGB(0xE0, 0x38, 0x38), RGB(0xF0, 0xC0, 0x20), RGB(0x80, 0x80, 0x88) };
    for (int k = 0; k < 6; k++) {
        int dx = 440 + k * 26;
        p_rbox(dx, 38, dx + 16, 46, 8, k == 0 ? WHITE : dots[k]);
        if (k == 0) p_rbox(dx + 3, 39, dx + 13, 45, 6, dots[0]);
    }

    t_rshade(40, 62, 600, 140, 16, RGBA32(0xFF, 0xFF, 0xFF, 0x28));
    t_rect_t s = t_row(320, 101, 66, 50, 158, 62, 140, RGB(0x40, 0x28, 0x70));
    if (s.x1 > s.x0) t_frame(s.x0 - 3, s.y0 - 2, s.x1 + 3, s.y1 + 2, 3, WHITE);

    t_rshade(40, 148, 600, 196, 16, RGBA32(0xFF, 0xFF, 0xFF, 0x28));
    const char *title = car_title(menu, ec, sfi);
    t_title(56, 174, 530, ALIGN_LEFT, WHITE, T_NONE, title);
    t_text(FNT_SMALL, 56, 189, 530, ALIGN_LEFT, LILAC, T_NONE, t_desc()[0] ? t_desc() : t_dev());

    int x = 56;
    x = t_button(x, 212, 'A', WHITE, RGB(0x50, 0x30, 0x90), "Play", WHITE);
    x = t_button(x, 212, 'R', WHITE, RGB(0x50, 0x30, 0x90), "Menu", WHITE);
    x = t_button(x, 212, 'L', WHITE, RGB(0x50, 0x30, 0x90), "Shelf", WHITE);
    (void)t_button(x, 212, 'Z', WHITE, RGB(0x50, 0x30, 0x90), "Random", WHITE);
    char line[24];
    snprintf(line, sizeof line, "%d / %d", sel_fav + 1, fav_count);
    t_text(FNT_SMALL, 452, 212, 148, ALIGN_RIGHT, LILAC, T_NONE, line);
}

/* ================================================================
   6. 64DD: a dark disk-drive library. Big gameplay shot with the ROM
   code label, cover, a spec table, and a numbered title list.
   ================================================================ */
/* Name for list row i: the DB title once known, else the file name without its tags. */
static const char *t_row_name(menu_t *menu, int i, char *buf, int n) {
    int fi = fav_indices[i];
    grid_entry_t *e = &fav_entry_cache[fi];
    if (!e->meta_name[0] && e->info_loaded && e->game_code[0]) {
        game_meta_t m;
        if (gm_meta_lookup(menu, e->game_code, e->special, &m) && m.title && m.title[0])
            snprintf(e->meta_name, sizeof e->meta_name, "%s", m.title);
    }
    if (e->meta_name[0]) return e->meta_name;
    path_t *pp = menu->bookkeeping.favorite_items[fi].primary_path;
    snprintf(buf, n, "%s", pp ? path_last_get(pp) : "");
    char *cut = strpbrk(buf, "(["); if (cut && cut > buf) *cut = 0;
    char *dot = strrchr(buf, '.'); if (dot) *dot = 0;
    for (char *q = buf; *q; q++) if (*q == '_') *q = ' ';
    int L = strlen(buf); while (L > 0 && buf[L - 1] == ' ') buf[--L] = 0;
    return buf;
}

/* ================================================================
   6. SHOWCASE: the game's key art fills the screen (box illustration
   or title screen, baked at 640x240 with the dark fade on the left and
   bottom already in it), a clean list of games over the fade, a bright
   highlight bar, and the big title and logo along the bottom.
   ================================================================ */
static void draw_theme_showcase(menu_t *menu) {
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);
    const color_t BG = RGB(0x0C, 0x0C, 0x10), WHITE = RGB(0xF4, 0xF4, 0xF4), GREY = RGB(0x9A, 0x9A, 0xA4);
    const color_t HI = RGB(0xF4, 0xC0, 0x18), INK = RGB(0x12, 0x10, 0x0C), EDGE = RGBA32(0x08, 0x08, 0x0C, 0xFF);

    /* the picture: 1:1, full screen. While the cursor moves the last one stays up, dimmed;
       a new one fades in from dark. */
    static int shown_fav = -1; static uint32_t in_t0 = 0;
    component_boxart_t *kb = insp_boxart;
    bool have = insp_is_key && kb && !kb->loading && kb->image;
    if (have) {
        if (insp_boxart_fav != shown_fav) { shown_fav = insp_boxart_fav; in_t0 = get_ticks_ms(); }
        rdpq_mode_push(); rdpq_set_mode_copy(false);
        rdpq_tex_blit(kb->image, 0, 0, NULL);
        rdpq_mode_pop();
        int dim = 0;
        if (insp_boxart_fav != sfi) dim = 0x90;                       /* moving: last picture, dimmed */
        else { uint32_t t = get_ticks_ms() - in_t0; if (t < 220) dim = 0xE0 - (int)(0xE0 * t / 220); }
        if (dim) t_shade(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, RGBA32(0x0C, 0x0C, 0x10, dim));
    } else {
        ui_components_box_draw(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, BG);
    }

    /* top line: where you are, and the buttons */
    char line[64];
    snprintf(line, sizeof line, "%s   %d / %d", shelves[active_shelf].name, sel_fav + 1, fav_count);
    for (char *q = line; *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
    t_text(FNT_SMALL, 40, 34, 0, ALIGN_LEFT, GREY, EDGE, line);
    int hx = 352;
    t_rshade(hx - 8, 20, 604, 40, 9, RGBA32(0x0C, 0x0C, 0x10, 0xB0));
    hx = t_button(hx, 34, 'A', RGB(0x24, 0x48, 0xC8), WHITE, "Play", WHITE);
    hx = t_button(hx, 34, 'L', RGB(0x50, 0x50, 0x5A), WHITE, "Shelf", WHITE);
    (void)t_button(hx, 34, 'R', RGB(0x50, 0x50, 0x5A), WHITE, "Menu", WHITE);

    /* the list: smooth-scrolling, the selection held on the 4th row */
    const int lx = 40, lw = 290, ry0 = 52, rh = 14, rows = 7, anchor = 3;
    rdpq_set_scissor(0, ry0 - 2, DISPLAY_WIDTH, ry0 + rows * rh);
    for (int k = -anchor - 1; k <= rows - anchor; k++) {
        int i = (int)floorf(car_pos) + k;
        if (i < 0 || i >= fav_count) continue;
        float fy = ry0 + (anchor + (i - car_pos)) * rh;
        int y = (int)(fy + 0.5f);
        char nb[64]; const char *nm = t_row_name(menu, i, nb, sizeof nb);
        if (i == sel_fav) {
            ui_components_box_draw(lx - 8, y, lx + lw + 8, y + rh - 1, HI);
            t_text(FNT_SMALL, lx, y + 11, lw, ALIGN_LEFT, INK, T_NONE, nm);
            if (star_has(menu, fav_indices[i])) t_star_at(lx + lw - 4, y + 6);
        } else {
            t_text(FNT_SMALL, lx, y + 11, lw, ALIGN_LEFT, WHITE, EDGE, nm);
        }
    }
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (fav_count > rows) {   /* a thin position bar beside the list */
        int bh = rows * rh, ty = ry0 + (bh - 10) * sel_fav / (fav_count - 1);
        ui_components_box_draw(lx - 18, ry0, lx - 16, ry0 + bh, RGBA32(0xFF, 0xFF, 0xFF, 0x40));
        ui_components_box_draw(lx - 19, ty, lx - 15, ty + 10, HI);
    }

    /* bottom: the logo when the game has one, else the big title; then the facts */
    const char *title = car_title(menu, ec, sfi);
    if (sel_logo && sel_logo_fav == sfi && sel_logo->image) {
        surface_t *lg = sel_logo->image;
        rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_alphacompare(1);
        float k = lg->height > 42 ? 42.0f / lg->height : 1.0f;   /* keep clear of the list */
        rdpq_tex_blit(lg, 40, 208 - (int)(lg->height * k), &(rdpq_blitparms_t){ .scale_x = k, .scale_y = k });
        rdpq_mode_pop();
    } else {
        t_title(40, 200, 540, ALIGN_LEFT, WHITE, EDGE, title);
    }
    char y[8]; t_year(y, sizeof y);
    const char *dev = t_dev();
    snprintf(line, sizeof line, "%s%s%s", y, (y[0] && dev[0]) ? "  -  " : "", dev);
    int mx = 40 + p_text_w(FNT_SMALL, line) + 14;
    t_text(FNT_SMALL, 40, 220, 400, ALIGN_LEFT, GREY, EDGE, line);
    if (vid_available(menu)) (void)p_tag(mx, 210, "Video: R", RGB(0x70, 0x40, 0xC0));
}

/* Dispatcher used by draw(). */
static void draw_home_theme(menu_t *menu) {
    t_menu = menu;
#ifdef EMU_AUTOSTEP
#ifndef EMU_STEP
#define EMU_STEP 1
#endif
#ifndef EMU_STEP_MS
#define EMU_STEP_MS 4000
#endif
    {   /* emulator test builds: start at game EMU_AUTOSTEP, step a game every 4 s, and
           show each theme for 8 s starting at EMU_THEME (keyboard can't reach ares). */
        static uint32_t t0 = 0, tt = 0; static bool init = false; static int th = 0;
        if (!init && fav_count > 0) { sel_fav = EMU_AUTOSTEP % fav_count; car_pos = sel_fav; init = true;
                                      t0 = tt = get_ticks_ms(); th = EMU_THEME; }
        if (init && get_ticks_ms() - t0 > EMU_STEP_MS) { sel_fav = (sel_fav + EMU_STEP) % fav_count; t0 = get_ticks_ms(); }
        #ifndef EMU_CYCLE_MS
#define EMU_CYCLE_MS 8000
#endif
        if (init && get_ticks_ms() - tt > EMU_CYCLE_MS) { th = (th + 1) % THEME_PICK; tt = get_ticks_ms(); }
        if (menu->settings.theme != th) {
            menu->settings.theme = th;
            gv_is_box = is_box_view(gm_grid_view(menu));
            gm_invalidate_all_art(); insp_boxart_fav = -1;
        }
    }
#endif
    fonts_load_big();
    t_star_menu = menu;
#ifdef EMU_VIDEO
    { static uint32_t vt = 0; if (!vt) vt = get_ticks_ms();
      if (vt != 1 && get_ticks_ms() - vt > 3000 && vt != 2) {           /* go to Super Mario 64 */
          for (int k = 0; k < fav_count; k++) { path_t *pp = menu->bookkeeping.favorite_items[fav_indices[k]].primary_path; if (pp && strstr(path_last_get(pp), "Super Mario 64 (USA)")) { sel_fav = k; car_pos = k; break; } }
          vt = 2; }
      else if (vt == 2) { static uint32_t v2 = 0; if (!v2) v2 = get_ticks_ms(); if (get_ticks_ms() - v2 > 3000) { vt = 1; vid_pending = true; } } }
#endif
    {   /* music follows the theme: shop (Japan Box, iQue), studio (Paint, Pikachu), night (others) */
        static const char *const trk[8] = { "studio", "studio", "shop", "night", "shop", "night", "night", "night" };
        int th = menu->settings.theme;
        if (menu->settings.music && th >= 0 && th < 8 && trk[th]) {
            sound_music_play(menu->storage_prefix, trk[th]);
            sound_music_level(tm_active ? 0.6f : 1.0f);
        } else sound_music_stop();
    }
    if (menu->settings.theme < 0 || menu->settings.theme >= THEME_COUNT) menu->settings.theme = THEME_PAINT;
    switch (menu->settings.theme) {
        case THEME_PIKACHU:  draw_theme_pikachu(menu); break;
        case THEME_JAPAN:    draw_theme_japan(menu);   break;
        case THEME_CLASSIC:  draw_theme_classic(menu); break;
        case THEME_IQUE:     draw_theme_ique(menu);    break;
        case THEME_GRAPE:    draw_theme_grape(menu);   break;
        case THEME_DD:       draw_theme_showcase(menu); break;
        case THEME_ORIGINAL: draw_carousel(menu);      break;
        default:             draw_carousel_paint(menu); break;
    }
#if defined(EMU_AUTOSTEP) && !defined(EMU_CLEAN)   /* EMU_CLEAN: no debug line (site captures) */
    if (1) {
        heap_stats_t hs; sys_get_heap_stats(&hs);
        static int last_sel = -1, last_ms = 0; static uint32_t t0 = 0;
        if (sel_fav != last_sel) { last_sel = sel_fav; t0 = get_ticks_ms(); last_ms = -1; }
        static int cov_ms = 0, all_ms = 0;
        if (last_ms < 0 && cov_ms >= 0 && all_ms >= 0) { }  /* keep order below */
        if (get_ticks_ms() - t0 < 30) { cov_ms = -1; all_ms = -1; }
        if (last_ms < 0 && insp_boxart && !insp_boxart->loading && insp_boxart->image) last_ms = get_ticks_ms() - t0;
        int sfi_ = fav_indices[sel_fav];
        if (cov_ms < 0 && boxart_cache[sfi_] && !boxart_cache[sfi_]->loading && boxart_cache[sfi_]->image) cov_ms = get_ticks_ms() - t0;
        if (all_ms < 0) { bool ok = true;
            for (int k = sel_fav - 3; k <= sel_fav + 3; k++) { if (k < 0 || k >= fav_count) continue;
                component_boxart_t *b = boxart_cache[fav_indices[k]];
                if (!boxart_cache_attempted[fav_indices[k]] || (b && b->loading)) ok = false; }
            if (ok) all_ms = get_ticks_ms() - t0; }
        char hb[80]; snprintf(hb, sizeof hb, "box %d  shot %d  row %d ms", cov_ms, last_ms, all_ms);
        ui_components_box_draw(0, 220, 300, 240, RGB(0, 0, 0));
        t_text(FNT_SMALL, 8, 234, 0, ALIGN_LEFT, RGB(0xFF, 0xFF, 0), T_NONE, hb);
    }
#endif
}

/* ======================================================================================
   KEY-ART SCREENSAVER (themes 0-6). One full-screen picture per game (pak type 5, baked by
   tools/make_saver_art.py): the Japanese box where one exists, sharp over a blurred copy of
   itself. Fades in, holds, fades out, next random game. Caption bottom-left. The Original
   theme keeps the old cover marquee. Memory: every cover is freed on entry (the picture is
   300 KB on a 4 MB console); they reload on wake.
   ====================================================================================== */
#define KS_FADE_MS  700
#define KS_HOLD_MS  9000
static bool ks_on = false;
static component_boxart_t *ks_pic = NULL;
static uint32_t ks_t0 = 0;
static int ks_last = -1;
static char ks_title[64], ks_line[64];

static void ks_free(void) {
    if (ks_pic) { ui_components_boxart_free(ks_pic); ks_pic = NULL; }
}

static bool ks_room(void) {           /* contiguous room for one 640x240 RGBA16 picture + decode */
    void *p = malloc(330 * 1024);
    if (p) { free(p); return true; }
    return false;
}

/* Pick and load the next game's picture (tries a few random games). */
static void ks_next(menu_t *menu) {
    ks_free();
    if (fav_count <= 0) return;
    for (int tries = 0; tries < 8 && !ks_pic; tries++) {
        ss_rng = ss_rng * 1103515245u + 12345u;
        int gi = (int)((ss_rng >> 8) % (uint32_t)fav_count);
        if (fav_count > 1 && gi == ks_last) continue;
        int fi = fav_indices[gi];
        grid_entry_t *e = &fav_entry_cache[fi];
        if (!e->info_loaded) { load_rom_info_into(e, fi, menu); e->info_loaded = true; }
        if (!e->game_code[0] || !ks_room()) continue;
        ks_pic = ui_components_boxart_load_saver(fav_art_code(fi));
        if (!ks_pic) continue;
        ks_last = gi;
        { heap_stats_t hs; sys_get_heap_stats(&hs); debugf("[SAVER] %.4s free %dK\n", e->game_code, (hs.total - hs.used) / 1024); }
        game_meta_t m; ks_title[0] = ks_line[0] = '\0';
        if (gm_meta_lookup(menu, e->game_code, e->special, &m)) {
            snprintf(ks_title, sizeof ks_title, "%s", m.title ? m.title : "");
            const char *rel = m.release_jp ? m.release_jp : m.release_us ? m.release_us : m.release_eu;
            bool hy = rel && strlen(rel) >= 4, hd = m.developer && m.developer[0];
            snprintf(ks_line, sizeof ks_line, "%.4s%s%s", hy ? rel : "", (hy && hd) ? "  -  " : "", hd ? m.developer : "");
        }
        if (!ks_title[0]) snprintf(ks_title, sizeof ks_title, "%s", e->meta_name[0] ? e->meta_name : e->title);
    }
    ks_t0 = get_ticks_ms();
}

static void ks_activate(menu_t *menu) {
    ks_on = true;
    gm_invalidate_all_art();          /* frees every cover */
    gm_free_inspect_boxart();         /* and the gameplay shot */
    insp_boxart_fav = -1;
    ks_last = -1;
    ks_next(menu);
}

static void ks_deactivate(void) {
    ks_free();
    ks_on = false;
}

static void ks_step(menu_t *menu) {
    if (get_ticks_ms() - ks_t0 > KS_FADE_MS * 2 + KS_HOLD_MS) ks_next(menu);
}

static void ks_draw(menu_t *menu) {
    (void)menu;
    rdpq_clear(RGBA32(0, 0, 0, 0xFF));
    if (!ks_pic || !ks_pic->image) return;
    uint32_t t = get_ticks_ms() - ks_t0;
    /* very slow push-in: 1.00 -> 1.03 over the picture's life, centred */
    float life = (float)t / (KS_FADE_MS * 2 + KS_HOLD_MS); if (life > 1) life = 1;
    float s = 1.0f + 0.03f * life;
    int dw = (int)(640 * s), dh = (int)(240 * s);
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        rdpq_tex_blit(ks_pic->image, (640 - dw) / 2, (240 - dh) / 2, &(rdpq_blitparms_t){ .scale_x = s, .scale_y = s });
    rdpq_mode_pop();
    /* caption, bottom-left, on a soft shade */
    int cw = 380;
    int tw = p_text_w(FNT_BIG, ks_title); if (tw > cw) { tw = p_text_w(FNT_SMALL, ks_title); if (tw > cw) tw = cw; }
    int lw = p_text_w(FNT_SMALL, ks_line); if (lw > cw) lw = cw;
    t_rshade(24, 184, 24 + (tw > lw ? tw : lw) + 26, 229, 6, RGBA32(0, 0, 0, 0xC0));
    if (p_text_w(FNT_BIG, ks_title) <= cw) t_text(FNT_BIG, 36, 206, cw + 24, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), T_NONE, ks_title);
    else                                   t_text(FNT_SMALL, 36, 203, cw, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), T_NONE, ks_title);
    t_text(FNT_SMALL, 36, 220, cw, ALIGN_LEFT, RGB(0xD8, 0xD8, 0xE0), T_NONE, ks_line);
    /* fade */
    int a = 0;
    if (t < KS_FADE_MS) a = 255 - (int)(255 * t / KS_FADE_MS);
    else if (t > KS_FADE_MS + KS_HOLD_MS) { int k = (int)(t - KS_FADE_MS - KS_HOLD_MS); a = k >= KS_FADE_MS ? 255 : 255 * k / KS_FADE_MS; }
    if (a > 0) t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, a));
}

/* ======================================================================================
   THEMED MENU (R, themes 0-6). Short, in the theme's colours: Play, Star, Theme <>, Shelf <>,
   More options (the full old menu), Close. Left/right changes Theme and Shelf live; the theme
   is saved once when the menu closes. B, R or Start closes.
   ====================================================================================== */
typedef struct { color_t panel, ink, dim, accent, accent_ink, edge; } tm_pal_t;
static const tm_pal_t tm_pals[8] = {
    /* Paint    */ { RGB(0xFF, 0xFB, 0xF0), RGB(0x18, 0x14, 0x1C), RGB(0x8A, 0x84, 0x8C), RGB(0xF8, 0xC8, 0x28), RGB(0x18, 0x14, 0x1C), RGB(0x18, 0x14, 0x1C) },
    /* Pikachu  */ { RGB(0xFF, 0xD8, 0x30), RGB(0x1C, 0x2A, 0x6A), RGB(0x6A, 0x5A, 0x30), RGB(0x24, 0x4C, 0xC0), RGB(0xFF, 0xFF, 0xFF), RGB(0x1C, 0x2A, 0x6A) },
    /* Japan    */ { RGB(0xFA, 0xFA, 0xF8), RGB(0x14, 0x14, 0x18), RGB(0x88, 0x88, 0x90), RGB(0xD8, 0x20, 0x28), RGB(0xFF, 0xFF, 0xFF), RGB(0x14, 0x14, 0x18) },
    /* Classic  */ { RGB(0x1C, 0x1C, 0x22), RGB(0xF0, 0xF0, 0xF4), RGB(0x80, 0x80, 0x8C), RGB(0x30, 0x60, 0xD8), RGB(0xFF, 0xFF, 0xFF), RGB(0x50, 0x50, 0x5C) },
    /* iQue     */ { RGB(0xFF, 0xFF, 0xFF), RGB(0x20, 0x24, 0x30), RGB(0x8C, 0x90, 0x9C), RGB(0x28, 0x6C, 0xE0), RGB(0xFF, 0xFF, 0xFF), RGB(0xC8, 0xCC, 0xD4) },
    /* Grape    */ { RGB(0x4A, 0x2C, 0x8C), RGB(0xFF, 0xFF, 0xFF), RGB(0xB8, 0xA8, 0xE0), RGB(0xC8, 0xB0, 0xFF), RGB(0x2A, 0x16, 0x5A), RGB(0x8C, 0x70, 0xD8) },
    /* Showcase */ { RGB(0x10, 0x10, 0x14), RGB(0xF4, 0xF4, 0xF4), RGB(0x86, 0x86, 0x90), RGB(0xF4, 0xC0, 0x18), RGB(0x10, 0x10, 0x14), RGB(0x3C, 0x3C, 0x46) },
    /* Original */ { RGB(0x10, 0x10, 0x10), RGB(0xFF, 0xFF, 0xFF), RGB(0x80, 0x80, 0x80), RGB(0x60, 0x60, 0x60), RGB(0xFF, 0xFF, 0xFF), RGB(0xFF, 0xFF, 0xFF) },
};
static const char *const tm_theme_names[8] = { "Paint", "Pikachu", "Japan Box", "Classic", "iQue", "Grape", "Showcase", "Original" };
enum { TM_PLAY, TM_WATCH, TM_STAR, TM_THEME, TM_SHELF, TM_MUSIC, TM_HIDE, TM_UNHIDE, TM_MORE, TM_CLOSE, TM_N };
static bool tm_active = false;
static bool tm_music_at_open = true;
static int tm_row = 0;
static int tm_theme_at_open = -1;

static void tm_open(menu_t *menu) {
    if (fav_count <= 0) return;
    tm_active = true; tm_row = TM_PLAY; tm_theme_at_open = menu->settings.theme; tm_music_at_open = menu->settings.music;
    sound_play_effect(SFX_SETTING);
}

static void tm_close(menu_t *menu) {
    tm_active = false;
    if (menu->settings.theme != tm_theme_at_open || menu->settings.music != tm_music_at_open) settings_save(&menu->settings);   /* once, in place */
    sound_play_effect(SFX_EXIT);
}

static void tm_set_theme(menu_t *menu, int dir) {
    int t = (menu->settings.theme + dir + THEME_PICK) % THEME_PICK;
    menu->settings.theme = t;
    gv_is_box = is_box_view(gm_grid_view(menu));
    gm_invalidate_all_art();
    gm_free_inspect_boxart();
    insp_boxart_fav = -1;
    sound_play_effect(SFX_SETTING);
}

/* Rows that only exist sometimes: Watch (the game has a video), Show hidden (some are hidden). */
static bool tm_row_on(menu_t *menu, int r) {
    if (r == TM_WATCH) return vid_available(menu);
    if (r == TM_UNHIDE) { hid_load(menu); return hid_n > 0; }
    return true;
}
static void tm_process(menu_t *menu) {
    if (menu->actions.back || menu->actions.options || menu->actions.settings) { tm_close(menu); return; }
    if (menu->actions.go_up || menu->actions.go_down) {
        int d = menu->actions.go_up ? TM_N - 1 : 1;
        do tm_row = (tm_row + d) % TM_N; while (!tm_row_on(menu, tm_row));
        sound_play_effect(SFX_CURSOR); return;
    }
    int lr = menu->actions.go_left ? -1 : menu->actions.go_right ? 1 : 0;
    if (lr && !menu->actions.go_fast) {
        if (tm_row == TM_THEME) tm_set_theme(menu, lr);
        else if (tm_row == TM_SHELF) shelf_cycle(menu, lr);
        else if (tm_row == TM_MUSIC) { menu->settings.music = !menu->settings.music; sound_play_effect(SFX_SETTING); }
        return;
    }
    if (menu->actions.star && fav_count > 0) { star_toggle(menu, fav_indices[sel_fav]); return; }
    if (!menu->actions.enter) return;
    switch (tm_row) {
        case TM_PLAY:
            tm_active = false;
            if (menu->settings.theme != tm_theme_at_open || menu->settings.music != tm_music_at_open) settings_save(&menu->settings);
            sound_play_effect(SFX_LAUNCH);
            launch_favorite(menu, fav_indices[sel_fav], true);
            break;
        case TM_WATCH: tm_active = false; vid_pending = true; break;   /* starts after this frame */
        case TM_STAR:  star_toggle(menu, fav_indices[sel_fav]); break;
        case TM_THEME: tm_set_theme(menu, 1); break;
        case TM_SHELF: shelf_cycle(menu, 1); break;
        case TM_MUSIC: menu->settings.music = !menu->settings.music; sound_play_effect(SFX_SETTING); break;
        case TM_HIDE: {
            int fi = fav_indices[sel_fav], keep = sel_fav;
            hid_add(menu, fi);
            refresh_favorites(menu);
            if (fav_count == 0) { active_shelf = 0; refresh_favorites(menu); }
            sel_fav = keep < fav_count ? keep : fav_count - 1; if (sel_fav < 0) sel_fav = 0;
            car_pos = (float)sel_fav;
            tm_active = false;
            sound_play_effect(SFX_EXIT);
            toast("Hidden.  R > Show hidden brings it back");
            break; }
        case TM_UNHIDE: {
            int n = hid_n, keep = (fav_count > 0) ? fav_indices[sel_fav] : -1;
            hid_clear(menu);
            refresh_favorites(menu);
            sel_fav = 0; for (int gi = 0; gi < fav_count; gi++) if (fav_indices[gi] == keep) { sel_fav = gi; break; }
            car_pos = (float)sel_fav;
            tm_active = false;
            sound_play_effect(SFX_SETTING);
            char m[48]; snprintf(m, sizeof m, "%d hidden game%s back on the list", n, n == 1 ? " is" : "s are"); toast(m);
            break; }
        case TM_MORE:
            tm_active = false;
            if (menu->settings.theme != tm_theme_at_open || menu->settings.music != tm_music_at_open) settings_save(&menu->settings);
            sound_play_effect(SFX_SETTING);
            gm_open(menu, false);
            break;
        default: tm_close(menu); break;
    }
}

static void tm_draw(menu_t *menu) {
    int th = menu->settings.theme; if (th < 0 || th > 7) th = 0;
    const tm_pal_t *p = &tm_pals[th];
    t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, 0x70));
    const int x0 = 160, x1 = 480, y0 = 30, rowh = 16;
    int nrows = 0; for (int r = 0; r < TM_N; r++) if (tm_row_on(menu, r)) nrows++;
    int y1 = y0 + 30 + nrows * rowh + 8;
    t_rshade(x0 + 4, y0 + 4, x1 + 4, y1 + 4, 8, RGBA32(0, 0, 0, 0x90));          /* drop shadow */
    t_rshade(x0 - 2, y0 - 2, x1 + 2, y1 + 2, 9, p->edge);
    t_rshade(x0, y0, x1, y1, 8, p->panel);
    /* header: the game */
    const char *title = car_title(menu, &fav_entry_cache[fav_indices[sel_fav]], fav_indices[sel_fav]);
    t_text(FNT_SMALL, x0 + 14, y0 + 18, x1 - x0 - 28, ALIGN_LEFT, p->dim, T_NONE, title);
    bool starred = star_has(menu, fav_indices[sel_fav]);
    char shelf[40], theme[40];
    snprintf(theme, sizeof theme, "<  %s  >", tm_theme_names[th]);
    snprintf(shelf, sizeof shelf, "<  %s  >", shelves[active_shelf].name);
    char nh[12]; hid_load(menu); snprintf(nh, sizeof nh, "%d", hid_n);
    const char *lab[TM_N] = { "Play", "Watch video", starred ? "Unstar" : "Star", "Theme", "Shelf", "Music", "Hide this game", "Show hidden", "More options", "Close" };
    const char *val[TM_N] = { "A", "", "C>", theme, shelf, menu->settings.music ? "<  On  >" : "<  Off  >", "", nh, "", "B" };
    for (int r = 0, vr = 0; r < TM_N; r++) {
        if (!tm_row_on(menu, r)) continue;
        int ry = y0 + 30 + (vr++) * rowh;
        bool sel = (r == tm_row);
        if (sel) t_rshade(x0 + 8, ry - 1, x1 - 8, ry + rowh - 2, 5, p->accent);
        color_t ink = sel ? p->accent_ink : (r == TM_MORE ? p->dim : p->ink);
        t_text(FNT_SMALL, x0 + 18, ry + 12, 0, ALIGN_LEFT, ink, T_NONE, lab[r]);
        t_text(FNT_SMALL, x0 + 100, ry + 12, x1 - x0 - 118, ALIGN_RIGHT, sel ? p->accent_ink : p->dim, T_NONE, val[r]);
        if (r == TM_STAR && starred && !sel) {
            rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
            t_star_shape(x0 + 90, ry + 7, 6, RGB(0xFF, 0xCC, 0x20));
            rdpq_mode_pop();
        }
    }
}

/* ======================================================================================
   WELCOME CARD: shown once, on the first boot of this menu. Any button closes it for good.
   ====================================================================================== */
static bool wc_active(menu_t *menu) {
#ifdef EMU_AUTOSTEP
    return false;
#endif
    return !menu->settings.welcomed && menu->settings.theme != 7 && fav_count > 0; }

static bool wc_process(menu_t *menu) {
    if (!wc_active(menu)) return false;
    static uint32_t t0 = 0; if (!t0) t0 = get_ticks_ms();
    if (get_ticks_ms() - t0 < 600) return true;                 /* don't eat a stray boot press */
    if (menu->actions.enter || menu->actions.back || menu->actions.go_up || menu->actions.go_down ||
        menu->actions.go_left || menu->actions.go_right || menu->actions.options || menu->actions.settings ||
        menu->actions.star || menu->actions.alt || menu->actions.lz_context) {
        menu->settings.welcomed = true;
        settings_save(&menu->settings);
        sound_play_effect(SFX_ENTER);
    }
    return true;
}

static void wc_draw(menu_t *menu) {
    if (!wc_active(menu)) return;
    int th = menu->settings.theme; if (th < 0 || th > 7) th = 0;
    const tm_pal_t *p = &tm_pals[th];
    const color_t NA = RGB(0x24, 0x48, 0xC8), NB = RGB(0x20, 0x98, 0x40), NC = RGB(0xF0, 0xB8, 0x10), NG = RGB(0x6C, 0x6C, 0x74);
    const color_t W = RGB(0xFF, 0xFF, 0xFF);
    t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, 0xD0));
    const int x0 = 120, x1 = 520, y0 = 22, y1 = 222;
    t_rshade(x0 + 4, y0 + 4, x1 + 4, y1 + 4, 8, RGBA32(0, 0, 0, 0x90));
    t_rshade(x0 - 2, y0 - 2, x1 + 2, y1 + 2, 9, p->edge);
    t_rshade(x0, y0, x1, y1, 8, p->panel);
    t_text(FNT_BIG, x0 + 20, y0 + 30, x1 - x0 - 16, ALIGN_LEFT, p->ink, T_NONE, "Welcome!");
    t_text(FNT_SMALL, x0 + 22, y0 + 46, 0, ALIGN_LEFT, p->dim, T_NONE, "Every game, with its box art.");
    int y = y0 + 68, lx = x0 + 22;
    t_button(lx, y,      'A', NA, W, "Play the game", p->ink);
    t_button(lx, y + 18, '>', NC, RGB(0x20, 0x20, 0x20), "Star a favourite", p->ink);
    t_button(lx, y + 36, 'L', NG, W, "Shelves: Starred, Party...", p->ink);
    t_button(lx, y + 54, 'R', NG, W, "Menu: themes, music, more", p->ink);
    t_button(lx, y + 72, 'Z', NG, W, "Surprise me", p->ink);
    t_button(lx, y + 90, 'B', NB, W, "Back to All games", p->ink);
    if ((get_ticks_ms() / 500) & 1)
        t_text(FNT_SMALL, x0, y1 - 6, x1 - x0, ALIGN_CENTER, p->dim, T_NONE, "Press any button");
}

/* ======================================================================================
   VIDEO PREVIEWS: sd:/menu/video/<GAMECODE>.m1v (+ .wav64 audio beside it), made with
   tools/make_video.sh. Played full screen by the console's RSP (MPEG-1), into the menu's own
   640x240 16-bit screen (no new framebuffers: memory is tight on 4 MB). B / Start / A stops.
   ====================================================================================== */
static int  vid_fav = -2;
static bool vid_has = false;
static char vid_file[96];

static bool vid_available(menu_t *menu) {
    if (fav_count <= 0) return false;
    int fi = fav_indices[sel_fav];
    if (fi == vid_fav) return vid_has;
    vid_fav = fi; vid_has = false;
    const char *gc = fav_art_code(fi);   /* hacks: their own clip (by art code), never the base game's */
    if (!gc[0]) return false;
    snprintf(vid_file, sizeof vid_file, "%s/menu/video/%.4s.m1v", menu->storage_prefix, gc);
    vid_has = file_exists(vid_file);
    return vid_has;
}

/* A lean copy of libdragon's fmv_play loop: it buffers 1 picture ahead instead of 8, which is
   the difference between ~300 KB and ~800 KB of decoder memory on a 4 MB console. Plays into the
   menu's own 640x240 16-bit screen. A / B / Start stop, D-pad left/right seek. */
static void vid_run(menu_t *menu, const char *vfn) {
    video_t *video = video_open(vfn, &(video_parms_t){ .buffered_pics = 1 });
    if (!video) return;
    video_info_t info = video_get_info(video);
    vi_aa_mode_t saved_aa = vi_get_aa_mode(); bool saved_dd = vi_get_dedither();
    vi_write_begin(); vi_set_aa_mode(VI_AA_MODE_RESAMPLE_FETCH_ALWAYS); vi_set_dedither(true); vi_write_end();
    yuv_init();
    yuv_blitter_t yuv = yuv_blitter_new_fmv(info.width, info.height, display_get_width(), display_get_height(),
        &(yuv_fmv_parms_t){ .cs = &info.colorspace, .video_aspect_ratio = info.aspect_ratio,
                            .display_aspect_ratio = vi_get_aspect_ratio(), .enable_dithering = true });
    display_set_fps_limit(info.framerate);
    char afn[100]; snprintf(afn, sizeof afn, "%.*s.wav64", (int)(strrchr(vfn, '.') - vfn), vfn);
    wav64_t *audio = file_exists(afn) ? wav64_load(afn, NULL) : NULL;
    video_sync_t *vsync = NULL;
    const int CH = 4;
    if (audio) { mixer_ch_play(CH, &audio->wave); vsync = video_sync_create(video, NULL); }
    int frame_idx = 0; bool stop = false;
    const char *title = car_title(menu, &fav_entry_cache[fav_indices[sel_fav]], fav_indices[sel_fav]);
    while (!stop) {
        bool skip = false;
        mixer_try_play();
        if (vsync && mixer_ch_playing(CH)) {
            double t = mixer_ch_get_pos(CH) / (double)audio->wave.frequency;
            video_sync_action_t a = video_sync_step(vsync, t, frame_idx);
            if (a.kind == VIDEO_SYNC_SKIP_NEXT) skip = true;
            else if (a.kind == VIDEO_SYNC_SEEK_AND_RENDER) { int ni = video_seek(video, a.seek_frame); if (ni >= 0) frame_idx = ni; }
        }
        if (!video_next_frame(video)) break;
        mixer_try_play();
        joypad_poll();
        joypad_buttons_t b = joypad_get_buttons_pressed(JOYPAD_PORT_1);
        if (b.a || b.b || b.start) stop = true;
        int seek = b.d_right ? 5 : b.d_left ? -5 : 0;
        if (seek) {
            int target = frame_idx + (int)(seek * info.framerate); if (target < 0) target = 0;
            int ni = video_seek(video, target);
            if (ni >= 0) { frame_idx = ni; if (audio) wav64_seek(audio, CH, ni / info.framerate); if (vsync) video_sync_reset(vsync, ni); }
        }
        if (!skip) {
            surface_t *disp = display_try_get();
            while (!disp) { if (!video_poll(video)) { disp = display_get(); break; } disp = display_try_get(); }
            rdpq_attach(disp, NULL);
            yuv_frame_t fr = video_get_frame(video);
            yuv_blitter_run(&yuv, &fr);
            float ts = frame_idx / info.framerate;
            if (ts < 3.0f) {   /* the name, briefly, and how to leave */
                rdpq_set_mode_standard();
                t_text(FNT_SMALL, 24, 228, 400, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), RGB(0, 0, 0), title);
                t_text(FNT_SMALL, 440, 228, 176, ALIGN_RIGHT, RGB(0xC0, 0xC0, 0xC0), RGB(0, 0, 0), "B  Back");
            }
            rdpq_detach_show();
        }
        frame_idx++;
    }
    rspq_wait();
    if (audio) { mixer_ch_stop(CH); wav64_close(audio); }
    yuv_blitter_free(&yuv);
    yuv_close();
    if (vsync) video_sync_destroy(vsync);
    video_close(video);
    display_set_fps_limit(0);
    vi_write_begin(); vi_set_aa_mode(saved_aa); vi_set_dedither(saved_dd); vi_write_end();
}


static void vid_play(menu_t *menu) {
    if (!vid_available(menu)) return;
    static bool codec_ok = false;
    if (!codec_ok) { video_register_codec(&mpeg1_codec); codec_ok = true; }
    sound_music_stop();
    gm_invalidate_all_art();          /* give the decoder the cover memory */
    gm_free_inspect_boxart();
    insp_boxart_fav = -1;
    rspq_wait();
    { heap_stats_t hs; sys_get_heap_stats(&hs); debugf("[VIDEO] free %dK before\n", (hs.total - hs.used) / 1024); }
    debugf("[VIDEO] play %s\n", vid_file);
    vid_run(menu, vid_file);
    menu->actions = (typeof(menu->actions)){ 0 };   /* the stop press shouldn't also act in the menu */
    debugf("[VIDEO] done\n");
}
