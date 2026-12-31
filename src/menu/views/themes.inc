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
#define THEME_ICE       8
#define THEME_ATOMIC    9
#define THEME_KIOSK     10
#define THEME_COUNT     11

#define THEME_SND(t)    (t)
static const char *theme_names[THEME_COUNT] = {
    "Paint", "Pikachu", "Japan Box", "Classic", "iQue", "Grape", "Showcase", "Original",
};
static const uint8_t theme_order[] = { 2, 0, 1, 3, 4, 5, 6, 8, 9, 10 };
   /* the R menu's order; 7 (Original) is not in it */
#define THEME_PICK      (int)sizeof theme_order   /* themes the user can pick (Original is retired: no way back into it) */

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

/* Distance between two baselines, in rows. */
static int t_line_step(int font) {
    int n = 3, st = 0;
    rdpq_paragraph_t *p = rdpq_paragraph_build(&(rdpq_textparms_t){ 0 }, font, "A\nA", &n);
    if (p) { if (p->nchars >= 2) st = abs(p->chars[1].y - p->chars[0].y); rdpq_paragraph_free(p); }
    return st > 0 ? st : 13;
}

/* Wrapped text block (description etc.), clipped to h rows. */
static void t_para(int font, int x, int y, int w, int h, color_t c, const char *s) {
    rdpq_font_t *f = (rdpq_font_t *)rdpq_text_get_font(font);
    if (!f || !s || !s[0]) return;
    rdpq_font_style(f, STL_INK, &(rdpq_fontstyle_t){ .color = c, .outline_color = T_NONE });
    const rdpq_textparms_t tp = { .style_id = STL_INK, .width = w, .height = h, .wrap = WRAP_WORD };
    int len = strlen(s);
    /* Too long for the box: end on a whole word with "..." instead of stopping mid-sentence.
       Worked out once per text; short strings (cover names) skip this. */
    static char cut[400]; static const char *cs = NULL; static int cw = 0, ch = 0, clen = 0;
    static char chead[24];
    if (len > 40) {
        if (cs != s || cw != w || ch != h || strncmp(chead, s, sizeof chead - 1)) {
            cs = s; cw = w; ch = h; snprintf(chead, sizeof chead, "%s", s);
            snprintf(cut, sizeof cut, "%s", s);
            /* rows that fit: one line box, then a line step for each further row */
            const int step = t_line_step(font), rows = h < step + 3 ? 1 : 1 + (h - step - 3) / step;
            const rdpq_textparms_t free_h = { .style_id = STL_INK, .width = w, .wrap = WRAP_WORD };
            bool dots = len > (int)sizeof cut - 1;
            for (int guard = 0; guard < 80; guard++) {
                int all = strlen(cut), n = all, lines = 0;
                rdpq_paragraph_t *par = rdpq_paragraph_build(&free_h, font, cut, &n);
                if (par) { int y0 = 9999, y1 = -9999;                     /* chars are sorted for drawing, not in reading order */
                           for (int k = 0; k < par->nchars; k++) { int y = par->chars[k].y; if (y < y0) y0 = y; if (y > y1) y1 = y; }
                           lines = par->nchars ? 1 + (y1 - y0 + step / 2) / step : 0;
                           rdpq_paragraph_free(par); }
                if (lines <= rows && !(guard == 0 && dots)) break;
                n = all - (guard > 0 || dots ? 4 : 1);                   /* drop the last word (and the old dots) */
                if (lines > rows * 2) n = all * rows * 3 / 2 / lines;    /* far too long: jump closer first */
                while (n > 0 && cut[n] != ' ') n--;
                while (n > 0 && (cut[n - 1] == ' ' || cut[n - 1] == ',' || cut[n - 1] == '.')) n--;
                strcpy(cut + n, "...");
            }
            clen = strlen(cut);
        }
        s = cut; len = clen;
    }
    rdpq_text_printn(&tp, font, x, y, s, len);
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
    if (b && !b->loading && b->image && b->image->height) return (float)b->image->width / (b->image->height < 90 && b->image->width > 100 ? b->image->height * 2 : b->image->height);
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
            t_para(t_fs, r.x0 + 3, (r.y0 + r.y1) / 2 - 7, r.x1 - r.x0 - 6, 24, ink, nm);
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
    if (!keep_sub && p_text_w(t_fb, buf) > fit) {
        const char *cuts[3] = { ": ", " - ", " (" };
        for (int k = 0; k < 3; k++) { char *p = strstr(buf, cuts[k]); if (p && p != buf) *p = 0; }
    }
    if (p_text_w(t_fb, buf) <= fit) {
        int sx = (align == ALIGN_CENTER) ? x - 12 : (align == ALIGN_RIGHT) ? x - 24 : x;
        t_text(t_fb, sx, y, w + 24, align, c, oc, buf);
        int tw = p_text_w(t_fb, buf);
        int x1 = (align == ALIGN_CENTER) ? x + (w + tw) / 2 : (align == ALIGN_RIGHT) ? x + w : x + tw;
        t_star_at((x1 + 16 < x + w + 14) ? x1 + 16 : x + w + 14, y - 9);
        return; }
    /* still too long for the big letters: the whole title in the regular font */
    int tw = p_text_w(t_fs, s);
    if (tw <= w) {
        t_text(t_fs, x, y - 4, w, align, c, oc, s);
        int x1 = (align == ALIGN_CENTER) ? x + (w + tw) / 2 : (align == ALIGN_RIGHT) ? x + w : x + tw;
        t_star_at(x1 + 14, y - 9);
    } else {   /* two lines, word-wrapped, instead of cutting the name off */
        t_title_lines = 2;
        rdpq_font_t *f = (rdpq_font_t *)rdpq_text_get_font(t_fs);
        if (f) rdpq_font_style(f, STL_INK, &(rdpq_fontstyle_t){ .color = c, .outline_color = oc });
        rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK, .width = w, .height = 26, .align = align,
                                             .wrap = WRAP_WORD, .line_spacing = -2 }, t_fs, x, y - 11, s);
        t_star_at(x + w + 14, y - 13);
    }
}

/* A round controller-style button glyph with a letter, then its label. Returns x after. */
static int t_button(int x, int y, char letter, color_t bg, color_t fg, const char *label, color_t lc) {
    char s[2] = { letter, 0 };
    int lw = p_text_w(t_fs, s);
    int bw = lw + 12 > 24 ? lw + 12 : 24;
    p_rbox(x, y - 11, x + bw, y + 2, 10, bg);
    t_text(t_fs, x + (bw - lw) / 2, y - 1, 0, ALIGN_LEFT, fg, T_NONE, s);
    t_text(t_fs, x + bw + 5, y - 1, 0, ALIGN_LEFT, lc, T_NONE, label);
    return x + bw + 5 + p_text_w(t_fs, label) + 16;
}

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

#include "theme_info.inc"
#include "theme_bold.inc"
static void draw_theme_ice(menu_t *menu);
static void draw_theme_atomic(menu_t *menu);
static void draw_theme_kiosk(menu_t *menu);
typedef struct { color_t panel, ink, dim, accent, accent_ink, edge; } tm_pal_t;
static const tm_pal_t tm_pals[THEME_COUNT];
static bool sp_on;
static void sp_draw(menu_t *menu);

/* Paint keeps its pixel letters; the others use the big condensed faces. */
static void t_fonts_pick(menu_t *menu) {
    bool bold = menu->settings.theme != THEME_PAINT;
    t_fs = bold ? FNT_LIST : FNT_SMALL; t_fb = bold ? FNT_DISPM : FNT_BIG;
    ui_dialog_face = t_fs;
}
/* Dispatcher used by draw(). */
#ifdef EMU_SCRIPT_FILE
#include "emu_script.h"
#endif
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
        if (init && get_ticks_ms() - tt > EMU_CYCLE_MS) { { int k = 0; while (k < THEME_PICK - 1 && theme_order[k] != th) k++; th = theme_order[(k + 1) % THEME_PICK]; } tt = get_ticks_ms(); }
#ifdef EMU_TOUR
        {   /* pictures for the website: { theme, "part of the file name" }, ... from emu_script.h, one every EMU_TOUR_MS */
            static const struct { int th; const char *name; } tour[] = { EMU_TOUR }; static int at = -1; static uint32_t u0 = 0;
            if (!u0) u0 = get_ticks_ms();
            int want = (int)((get_ticks_ms() - u0) / EMU_TOUR_MS); if (want >= (int)(sizeof tour / sizeof *tour)) want = (int)(sizeof tour / sizeof *tour) - 1;
            if (init && want != at) { at = want; { int sh = tour[at].name[0] == '#' ? tour[at].name[1] - '0' : 0; if (active_shelf != sh) { active_shelf = sh; refresh_favorites(menu); sel_fav = 0; car_pos = 0; } } th = tour[at].th; tt = get_ticks_ms();
                for (int k = 0; k < fav_count; k++) { path_t *pp = menu->bookkeeping.favorite_items[fav_indices[k]].primary_path;
                    if (pp && strstr(path_last_get(pp), tour[at].name)) { sel_fav = k; car_pos = k; break; } } }
        }
#endif
        if (menu->settings.theme != th) {
            menu->settings.theme = th;
            gm_theme_changed(menu);
        }
    }
#ifdef EMU_POPUP
    {   /* emulator test builds: open one popup after 5 s (1 = More options, 2 = N64 information, 3 = file browser) */
        static bool done = false;
        if (!done && fav_count > 0 && get_ticks_ms() > 5000) { done = true; if (EMU_POPUP == 1) gm_open(menu, false); else if (EMU_POPUP == 3) view_browser_open_popup(menu); else menu->next_mode = MENU_MODE_SYSTEM_INFO; }
    }
#endif
#endif
    fonts_load_big();
    fonts_load_themes();
    t_fonts_pick(menu);
    fx_guard(menu->settings.theme);
    t_star_menu = menu;
#ifdef EMU_VIDEO
    { static uint32_t vt = 0; if (!vt) vt = get_ticks_ms();
      if (vt != 1 && get_ticks_ms() - vt > 3000 && vt != 2) {           /* go to Super Mario 64 */
          for (int k = 0; k < fav_count; k++) { path_t *pp = menu->bookkeeping.favorite_items[fav_indices[k]].primary_path; if (pp && strstr(path_last_get(pp), "Super Mario 64 (USA)")) { sel_fav = k; car_pos = k; break; } }
          vt = 2; }
      else if (vt == 2) { static uint32_t v2 = 0; if (!v2) v2 = get_ticks_ms(); if (get_ticks_ms() - v2 > 3000) { vt = 1; vid_pending = true; } } }
#endif
    sound_theme_set(menu->settings.theme_sounds && menu->settings.theme != THEME_ORIGINAL ? THEME_SND(menu->settings.theme) : -1);
    {   /* music follows the theme: shop (Japan Box, iQue), studio (Paint, Pikachu), night (others) */
        static const char *const trk[THEME_COUNT] = { "studio", "sunny", "shop", "night", "ique", "grape", "arcade", "night", "ice", "atomic", "kiosk",
        };
        int th = menu->settings.theme;
        if (menu->settings.music && th >= 0 && th < THEME_COUNT && trk[th]) {
            sound_music_play(menu->storage_prefix, trk[th]);
            sound_music_level(la_on ? 0.25f : tm_active || sp_on ? 0.6f : 1.0f);
        } else sound_music_stop();
    }
    if (menu->settings.theme < 0 || menu->settings.theme >= THEME_COUNT) menu->settings.theme = THEME_PAINT;
    if (bk_on) { bk_draw(menu, (const color_t *)&tm_pals[menu->settings.theme]); goto drawn; }
    if (la_on && la_dark()) goto drawn;
    switch (menu->settings.theme) {
        case THEME_ICE:      draw_theme_ice(menu);     break;
        case THEME_ATOMIC:   draw_theme_atomic(menu);  break;
        case THEME_KIOSK:    draw_theme_kiosk(menu);   break;
        case THEME_PIKACHU:  draw_theme_pikachu(menu); break;
        case THEME_JAPAN:    draw_theme_japan(menu);   break;
        case THEME_CLASSIC:  draw_theme_classic(menu); break;
        case THEME_IQUE:     draw_theme_ique(menu);    break;
        case THEME_GRAPE:    draw_theme_grape(menu);   break;
        case THEME_DD:       draw_theme_showcase(menu); break;
        case THEME_ORIGINAL: draw_carousel(menu);      break;
        default:             draw_carousel_paint(menu); break;
    }
drawn:
    if (la_on) la_draw(menu);
    else if (sp_on) sp_draw(menu);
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
        t_text(t_fs, 8, 234, 0, ALIGN_LEFT, RGB(0xFF, 0xFF, 0), T_NONE, hb);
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
static int at_fav = -1, at_sel = -1, at_turn = 0; static char at_file[96]; static bool at_seen[FAVORITES_COUNT];   /* attract mode: the clip due next */
static component_boxart_t *ks_pic = NULL;
static uint32_t ks_t0 = 0;
static int ks_last = -1;
static char ks_title[64], ks_line[64];

static char (*clip_codes)[4] = NULL; static int clip_n = -1;
static bool clip_has(menu_t *menu, int fi) {
    if (clip_n < 0) {
        clip_n = 0; clip_codes = malloc(4 * 160); char p[64]; snprintf(p, sizeof p, "%s/menu/video", menu->storage_prefix); dir_t d;
        if (clip_codes) for (int e = dir_findfirst(p, &d); e == 0 && clip_n < 160; e = dir_findnext(p, &d)) { const char *x = strrchr(d.d_name, '.'); if (d.d_type == DT_REG && x == d.d_name + 4 && !strcasecmp(x, ".m1v") && d.d_name[0] != '.') memcpy(clip_codes[clip_n++], d.d_name, 4); }
    }
    const char *c = gi_code(menu, fi); for (int k = 0; k < clip_n; k++) if (!memcmp(clip_codes[k], c, 4)) return true;
    return false;
}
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
    ks_last = -1; at_turn = 0; at_fav = -1; lv_stop();
    ks_t0 = get_ticks_ms() - KS_FADE_MS * 2 - KS_HOLD_MS - 1;   /* first thing due at once */
}

static void ks_deactivate(void) {
    ks_free();
    ks_on = false; lv_miss = -1;
}

/* ATTRACT MODE: like an arcade cabinet. Two clips, then a picture, and so on; every clip is shown once
   before any comes round again. Without clips it is the picture show. */
static bool at_next(menu_t *menu) {
    if (at_turn++ % 3 == 2) return false;
    for (int round = 0; round < 2; round++) {
        int n = 0;
        for (int gi = 0; gi < fav_count; gi++) {
            int fi = fav_indices[gi]; if (at_seen[fi] || !clip_has(menu, fi)) continue;
            ss_rng = ss_rng * 1103515245u + 12345u; if ((ss_rng >> 8) % (uint32_t)++n == 0) at_fav = fi;   /* fair pick in one pass */
        }
        if (n) { at_seen[at_fav] = true; snprintf(at_file, sizeof at_file, "%s/menu/video/%.4s.m1v", menu->storage_prefix, gi_code(menu, at_fav)); ks_free(); return true; }
        memset(at_seen, 0, sizeof at_seen);                    /* all shown: start over */
    }
    return false;
}
static void ks_step(menu_t *menu) {
    if (at_fav >= 0) return;                                   /* starts after this frame */
    if (get_ticks_ms() - ks_t0 > KS_FADE_MS * 2 + KS_HOLD_MS || (!ks_pic && get_ticks_ms() - ks_t0 > 400)) { if (!at_next(menu)) ks_next(menu); }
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
    int tw = p_text_w(t_fb, ks_title); if (tw > cw) { tw = p_text_w(t_fs, ks_title); if (tw > cw) tw = cw; }
    int lw = p_text_w(t_fs, ks_line); if (lw > cw) lw = cw;
    t_rshade(24, 184, 24 + (tw > lw ? tw : lw) + 26, 229, 6, RGBA32(0, 0, 0, 0xC0));
    if (p_text_w(t_fb, ks_title) <= cw) t_text(t_fb, 36, 206, cw + 24, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), T_NONE, ks_title);
    else                                   t_text(t_fs, 36, 203, cw, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), T_NONE, ks_title);
    t_text(t_fs, 36, 220, cw, ALIGN_LEFT, RGB(0xD8, 0xD8, 0xE0), T_NONE, ks_line);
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
static const tm_pal_t tm_pals[THEME_COUNT] = {
    /* Paint    */ { RGB(0xFF, 0xFB, 0xF0), RGB(0x18, 0x14, 0x1C), RGB(0x8A, 0x84, 0x8C), RGB(0xF8, 0xC8, 0x28), RGB(0x18, 0x14, 0x1C), RGB(0x18, 0x14, 0x1C) },
    /* Pikachu  */ { RGB(0xFF, 0xD4, 0x10), RGB(0x1C, 0x14, 0x10), RGB(0x86, 0x60, 0x18), RGB(0x1C, 0x14, 0x10), RGB(0xFF, 0xE0, 0x40), RGB(0x1C, 0x14, 0x10) },
    /* Japan    */ { RGB(0xFF, 0xFF, 0xFF), RGB(0x10, 0x10, 0x14), RGB(0x70, 0x70, 0x78), RGB(0x10, 0x30, 0xB8), RGB(0xFF, 0xFF, 0xFF), RGB(0x10, 0x10, 0x14) },
    /* Classic  */ { RGB(0x1C, 0x1C, 0x22), RGB(0xF0, 0xF0, 0xF4), RGB(0x80, 0x80, 0x8C), RGB(0x30, 0x60, 0xD8), RGB(0xFF, 0xFF, 0xFF), RGB(0x50, 0x50, 0x5C) },
    /* iQue     */ { RGB(0xFF, 0xFF, 0xFF), RGB(0x08, 0x1C, 0x48), RGB(0x3C, 0x5C, 0x94), RGB(0x08, 0x58, 0xE0), RGB(0xFF, 0xFF, 0xFF), RGB(0xFF, 0xD0, 0x18) },
    /* Grape    */ { RGB(0x40, 0x14, 0x80), RGB(0xFF, 0xFF, 0xFF), RGB(0xD0, 0xB4, 0xFF), RGB(0xFF, 0x4C, 0xB4), RGB(0xFF, 0xFF, 0xFF), RGB(0xB8, 0x70, 0xF0) },
    /* Showcase */ { RGB(0x10, 0x10, 0x14), RGB(0xF4, 0xF4, 0xF4), RGB(0x9A, 0x9A, 0xA4), RGB(0xFF, 0xC4, 0x00), RGB(0x10, 0x10, 0x14), RGB(0x3C, 0x3C, 0x46) },
    /* Original */ { RGB(0x10, 0x10, 0x10), RGB(0xFF, 0xFF, 0xFF), RGB(0x80, 0x80, 0x80), RGB(0x60, 0x60, 0x60), RGB(0xFF, 0xFF, 0xFF), RGB(0xFF, 0xFF, 0xFF) },
    /* Ice Blue */ { RGB(0xEC, 0xFA, 0xFF), RGB(0x04, 0x2C, 0x50), RGB(0x40, 0x78, 0xA0), RGB(0x08, 0x70, 0xB4), RGB(0xFF, 0xFF, 0xFF), RGB(0x60, 0xC0, 0xE8) },
    /* Atomic   */ { RGB(0x30, 0x0C, 0x68), RGB(0xFF, 0xFF, 0xFF), RGB(0xC8, 0xA8, 0xF8), RGB(0x70, 0xFF, 0xD8), RGB(0x20, 0x08, 0x48), RGB(0x98, 0x58, 0xF0) },
    /* Kiosk    */ { RGB(0x18, 0x18, 0x22), RGB(0xFF, 0xFF, 0xFF), RGB(0xA0, 0xA0, 0xB0), RGB(0xE8, 0x20, 0x24), RGB(0xFF, 0xFF, 0xFF), RGB(0xFF, 0xC8, 0x08) },
};
#include "theme_extra.inc"
static void dialog_theme_sync(menu_t *menu) {
    int th = menu->settings.theme;
    ui_dialog_pal.on = th >= 0 && th < THEME_COUNT && th != 7;
    if (!ui_dialog_pal.on) return;
    const tm_pal_t *p = &tm_pals[th];
    ui_dialog_pal.panel = p->panel; ui_dialog_pal.edge = p->edge; ui_dialog_pal.ink = p->ink;
    ui_dialog_pal.sel = p->accent; ui_dialog_pal.sel_ink = p->accent_ink;
}
static const char *const tm_theme_names[THEME_COUNT] = { "Paint", "Pikachu", "Japan Box", "Classic", "iQue", "Grape", "Showcase", "Original", "Ice Blue", "Atomic Purple", "Kiosk",
};
enum { TM_PLAY, TM_BACK, TM_WATCH, TM_STAR, TM_THEME, TM_SHELF, TM_MUSIC, TM_SOUND, TM_HIDE, TM_UNHIDE, TM_MORE, TM_CLOSE, TM_N };
static bool tm_active = false;
/* is something other than the theme itself taking time? (see fx_guard) */
static bool fx_quiet(void) { return lv_v || ks_on || sp_on || tm_active || bk_on || la_on || fx_since() < 700 || car_settle_frames <= CAR_SETTLE; }
static bool tm_music_at_open = true, tm_sound_at_open = true;
static int tm_row = 0;
static int tm_theme_at_open = -1;

static void tm_open(menu_t *menu) {
    if (fav_count <= 0) return;
    tm_active = true; tm_row = TM_PLAY; tm_theme_at_open = menu->settings.theme; tm_music_at_open = menu->settings.music; tm_sound_at_open = menu->settings.theme_sounds;
    sound_play_effect(SFX_SETTING);
}

static void tm_close(menu_t *menu) {
    tm_active = false;
    if (menu->settings.theme != tm_theme_at_open || menu->settings.music != tm_music_at_open || menu->settings.theme_sounds != tm_sound_at_open) settings_save(&menu->settings);   /* once, in place */
    sound_play_effect(SFX_EXIT);
}

static void tm_set_theme(menu_t *menu, int dir) {
    int k = 0; while (k < THEME_PICK - 1 && theme_order[k] != menu->settings.theme) k++;
    menu->settings.theme = theme_order[(k + dir + THEME_PICK) % THEME_PICK];
    lv_stop();
    gv_is_box = is_box_view(gm_grid_view(menu));
    gm_theme_changed(menu);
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
static void tm_sound(menu_t *menu) { menu->settings.theme_sounds = !menu->settings.theme_sounds; sound_theme_set(menu->settings.theme_sounds ? THEME_SND(menu->settings.theme) : -1); sound_play_effect(SFX_SETTING); }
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
        else if (tm_row == TM_SOUND) tm_sound(menu);
        else if (tm_row == TM_MUSIC) { menu->settings.music = !menu->settings.music; sound_play_effect(SFX_SETTING); }
        return;
    }
    if (menu->actions.star && fav_count > 0) { star_toggle(menu, fav_indices[sel_fav]); return; }
    if (!menu->actions.enter) return;
    switch (tm_row) {
        case TM_PLAY:
            tm_active = false;
            if (menu->settings.theme != tm_theme_at_open || menu->settings.music != tm_music_at_open || menu->settings.theme_sounds != tm_sound_at_open) settings_save(&menu->settings);
            la_start(menu, fav_indices[sel_fav]);
            break;
        case TM_BACK: tm_close(menu); bk_open(menu); break;
        case TM_WATCH: tm_active = false; vid_pending = true; break;   /* starts after this frame */
        case TM_STAR:  star_toggle(menu, fav_indices[sel_fav]); break;
        case TM_THEME: tm_set_theme(menu, 1); break;
        case TM_SHELF: shelf_cycle(menu, 1); break;
        case TM_MUSIC: menu->settings.music = !menu->settings.music; sound_play_effect(SFX_SETTING); break;
        case TM_SOUND: tm_sound(menu); break;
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
            if (menu->settings.theme != tm_theme_at_open || menu->settings.music != tm_music_at_open || menu->settings.theme_sounds != tm_sound_at_open) settings_save(&menu->settings);
            sound_play_effect(SFX_SETTING);
            gm_open(menu, false);
            break;
        default: tm_close(menu); break;
    }
}

static void tm_draw(menu_t *menu) {
    int th = menu->settings.theme; if (th < 0 || th >= THEME_COUNT) th = 0;
    const tm_pal_t *p = &tm_pals[th];
    t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, 0x70));
    const int x0 = 160, x1 = 480, y0 = 30, rowh = 14;
    int nrows = 0; for (int r = 0; r < TM_N; r++) if (tm_row_on(menu, r)) nrows++;
    int y1 = y0 + 30 + nrows * rowh + 8;
    t_rshade(x0 + 4, y0 + 4, x1 + 4, y1 + 4, 8, RGBA32(0, 0, 0, 0x90));          /* drop shadow */
    t_rshade(x0 - 2, y0 - 2, x1 + 2, y1 + 2, 9, p->edge);
    t_rshade(x0, y0, x1, y1, 8, p->panel);
    /* header: the game */
    const char *title = car_title(menu, &fav_entry_cache[fav_indices[sel_fav]], fav_indices[sel_fav]);
    t_text(t_fs, x0 + 14, y0 + 18, x1 - x0 - 28, ALIGN_LEFT, p->dim, T_NONE, title);
    bool starred = star_has(menu, fav_indices[sel_fav]);
    char shelf[40], theme[40];
    snprintf(theme, sizeof theme, "<  %s  >", tm_theme_names[th]);
    snprintf(shelf, sizeof shelf, "<  %s  >", shelves[active_shelf].name);
    char nh[12]; hid_load(menu); snprintf(nh, sizeof nh, "%d", hid_n);
    const char *lab[TM_N] = { "Play", "Back of the box", "Watch video", starred ? "Unstar" : "Star", "Theme", "Shelf", "Music", "Sounds", "Hide this game", "Show hidden", "More options", "Close" };
    const char *val[TM_N] = { "A", "<C", "", "C>", theme, shelf, menu->settings.music ? "<  On  >" : "<  Off  >", menu->settings.theme_sounds ? "<  On  >" : "<  Off  >", "", nh, "", "B" };
    for (int r = 0, vr = 0; r < TM_N; r++) {
        if (!tm_row_on(menu, r)) continue;
        int ry = y0 + 30 + (vr++) * rowh;
        bool sel = (r == tm_row);
        if (sel) t_rshade(x0 + 8, ry - 1, x1 - 8, ry + rowh - 2, 5, p->accent);
        color_t ink = sel ? p->accent_ink : (r == TM_MORE ? p->dim : p->ink);
        t_text(t_fs, x0 + 18, ry + 11, 0, ALIGN_LEFT, ink, T_NONE, lab[r]);
        t_text(t_fs, x0 + 100, ry + 11, x1 - x0 - 118, ALIGN_RIGHT, sel ? p->accent_ink : p->dim, T_NONE, val[r]);
        if (r == TM_STAR && starred && !sel) {
            rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
            t_star_shape(x0 + 90, ry + 7, 6, RGB(0xFF, 0xCC, 0x20));
            rdpq_mode_pop();
        }
    }
}

/* ======================================================================================
   WELCOME CARD: shown once ever. It is marked as seen the moment it appears (not when it is
   closed), so switching the console off with it up doesn't bring it back; it also closes itself.
   ====================================================================================== */
static int wc_state = 0;   /* 0 = not decided, 1 = up, 2 = done */
static bool wc_active(menu_t *menu) {
#ifdef EMU_AUTOSTEP
    return false;
#endif
    if (wc_state == 0 && fav_count > 0) {
        wc_state = (menu->settings.welcomed || menu->settings.theme == 7) ? 2 : 1;
        if (wc_state == 1) { menu->settings.welcomed = true; settings_save(&menu->settings); }
    }
    return wc_state == 1; }

static bool wc_process(menu_t *menu) {
    if (!wc_active(menu)) return false;
    static uint32_t t0 = 0; if (!t0) t0 = get_ticks_ms();
    if (get_ticks_ms() - t0 < 600) return true;                 /* don't eat a stray boot press */
    if (menu->actions.enter || menu->actions.back || menu->actions.go_up || menu->actions.go_down ||
        menu->actions.go_left || menu->actions.go_right || menu->actions.options || menu->actions.settings ||
        menu->actions.star || menu->actions.alt || menu->actions.lz_context || get_ticks_ms() - t0 > 12000) {
        wc_state = 2;
        sound_play_effect(SFX_ENTER);
    }
    return true;
}

static void wc_draw(menu_t *menu) {
    if (!wc_active(menu)) return;
    int th = menu->settings.theme; if (th < 0 || th >= THEME_COUNT) th = 0;
    const tm_pal_t *p = &tm_pals[th];
    const color_t NA = RGB(0x24, 0x48, 0xC8), NB = RGB(0x20, 0x98, 0x40), NC = RGB(0xF0, 0xB8, 0x10), NG = RGB(0x6C, 0x6C, 0x74);
    const color_t W = RGB(0xFF, 0xFF, 0xFF);
    t_shade(0, 0, 640, 240, RGBA32(0, 0, 0, 0xD0));
    const int x0 = 120, x1 = 520, y0 = 22, y1 = 222;
    t_rshade(x0 + 4, y0 + 4, x1 + 4, y1 + 4, 8, RGBA32(0, 0, 0, 0x90));
    t_rshade(x0 - 2, y0 - 2, x1 + 2, y1 + 2, 9, p->edge);
    t_rshade(x0, y0, x1, y1, 8, p->panel);
    t_text(t_fb, x0 + 20, y0 + 30, x1 - x0 - 16, ALIGN_LEFT, p->ink, T_NONE, "Welcome!");
    t_text(t_fs, x0 + 22, y0 + 46, 0, ALIGN_LEFT, p->dim, T_NONE, "Every game, with its box art.");
    int y = y0 + 68, lx = x0 + 22;
    t_button(lx, y,      'A', NA, W, "Play the game", p->ink);
    t_button(lx, y + 18, '>', NC, RGB(0x20, 0x20, 0x20), "Star a favourite", p->ink);
    t_button(lx, y + 36, 'L', NG, W, "Shelves: Starred, Party...", p->ink);
    t_button(lx, y + 54, 'R', NG, W, "Menu: themes, music, more", p->ink);
    t_button(lx, y + 72, 'Z', NG, W, "Surprise me", p->ink);
    t_button(lx, y + 90, 'B', NB, W, "Back to All games", p->ink);
    if ((get_ticks_ms() / 500) & 1)
        t_text(t_fs, x0, y1 - 6, x1 - x0, ALIGN_CENTER, p->dim, T_NONE, "Press any button");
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
/* attract = the unattended show: any button stops it, no seeking, and the caption is the game's name in full. Returns true if a button stopped it. */
/* Room for this clip? The decoder stops the console if its pictures don't fit, so read the size first
   (MPEG-1 sequence header: 00 00 01 B3, 12 bits wide, 12 bits high). */
static bool vid_fits(const char *fn) {
    uint8_t h[8]; FILE *f = fopen(fn, "rb"); if (!f) return false;
    size_t n = fread(h, 1, 8, f); fclose(f);
    if (n != 8 || h[0] || h[1] || h[2] != 1 || h[3] != 0xB3) return false;
    int w = ((h[4] << 4 | h[5] >> 4) + 15) & ~15, v = (((h[5] & 15) << 8 | h[6]) + 15) & ~15;
    void *a = malloc(w * v * 3 / 2 * 5 + 4096), *b = a ? malloc(80 * 1024) : NULL;      /* pictures in one block, then the file buffer and the YUV tables */
    bool ok = a && b; free(b); free(a);
    debugf("[VIDEO] %s %dx%d %s\n", fn, w, v, ok ? "fits" : "too big");
    return ok;
}
static bool vid_run(menu_t *menu, const char *vfn, const char *title, const char *line, bool attract) {
    char small[100]; bool half = false;
    if (!vid_fits(vfn)) {                                       /* 4 MB: drop the art, then try again, then the small clip (stored at double speed) */
        lv_stop(); sel_logo_free(); sound_music_stop(); gm_invalidate_all_art(); gm_free_inspect_boxart(); rspq_wait();
        if (!vid_fits(vfn)) {
            snprintf(small, sizeof small, "%.*ss.m1v", (int)(strrchr(vfn, '.') - vfn), vfn);
            if (!vid_fits(small)) return false;
            vfn = small; half = true;
        }
    }
    int cs; lv_stop(); while ((cs = cf_step(vfn)) == 0) mixer_try_play();
    video_t *video = video_open(cs == 1 ? "clip:/v.m1v" : vfn, &(video_parms_t){ .buffered_pics = 1 });
    if (!video) return false;
    video_info_t info = video_get_info(video); if (half) info.framerate /= 2;
    char afn[100]; snprintf(afn, sizeof afn, "%.*s.wav64", (int)(strrchr(vfn, '.') - vfn), vfn);
    if (info.framerate > 24.5f && info.framerate < 25.5f && !file_exists(afn)) info.framerate = 20;   /* silent clips from clips.py: 20 pictures a second, stored as 25 (MPEG-1 has no 20); a V3 decodes about 21 at this size */
    vi_aa_mode_t saved_aa = vi_get_aa_mode(); bool saved_dd = vi_get_dedither();
    vi_write_begin(); vi_set_aa_mode(VI_AA_MODE_RESAMPLE_FETCH_ALWAYS); vi_set_dedither(true); vi_write_end();
    yuv_init();
    yuv_blitter_t yuv = yuv_blitter_new_fmv(info.width, info.height, display_get_width(), display_get_height(),
        &(yuv_fmv_parms_t){ .cs = &info.colorspace, .video_aspect_ratio = info.aspect_ratio,
                            .display_aspect_ratio = vi_get_aspect_ratio(), .enable_dithering = true });
    display_set_fps_limit(info.framerate);
    wav64_t *audio = file_exists(afn) ? wav64_load(afn, NULL) : NULL;
    video_sync_t *vsync = NULL;
    const int CH = 4;
    if (audio) { mixer_ch_play(CH, &audio->wave); vsync = video_sync_create(video, NULL); }
    int frame_idx = 0; bool stop = false;
    (void)menu;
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
        joypad_buttons_t b = { 0 };
        JOYPAD_PORT_FOREACH (jp) { b = joypad_get_buttons_pressed(jp); if (b.raw) break; }
        if (b.a || b.b || b.start) stop = true;
#ifdef EMU_SCRIPT
        if (attract && frame_idx > 90) stop = true;          /* the test script cannot press buttons in here */
#endif
        if (attract) { JOYPAD_PORT_FOREACH (jp) if (joypad_get_direction(jp, JOYPAD_2D_STICK) != JOYPAD_8WAY_NONE) stop = true; if (b.raw) stop = true; if (audio) mixer_ch_set_vol(CH, .6f, .6f); }
        int seek = attract ? 0 : b.d_right ? 5 : b.d_left ? -5 : 0;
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
            if (attract && ts < .45f) {   /* up from black: the first picture must not flash */
                rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
                rdpq_set_prim_color(RGBA32(0, 0, 0, ts < .07f ? 255 : (int)(255 * (1 - ts / .45f)))); rdpq_fill_rectangle(0, 0, 640, 240);
            }
            if (attract) {
                rdpq_set_mode_standard();
                float k = fx_ease(frame_idx * 1000 / info.framerate, 500); int ox = (int)(-420 * k), tw = p_text_w(FNT_DISPM, title), lw = p_text_w(FNT_LIST, line); if (tw > 440) tw = 440; if (lw > tw) tw = lw;
                fx_skew(ox - 20, 187, ox + 62 + tw, 226, 12, RGBA32(0, 0, 0, 0xC0)); fx_skew(ox + 62 + tw, 187, ox + 70 + tw, 226, 12, RGB(0xFF, 0xC4, 0x00));
                if (p_text_w(FNT_DISPM, title) <= 440) fx_put(FNT_DISPM, ox + 36, 207, RGB(0xFF, 0xFF, 0xFF), title, strlen(title)); else t_text(FNT_LIST, ox + 36, 204, 440, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), T_NONE, title);
                fx_put(FNT_LIST, ox + 36, 220, RGB(0xD0, 0xD0, 0xD8), line, strlen(line));
                if ((get_ticks_ms() / 600) & 1) { const char *ps = "PRESS A BUTTON"; int pw = p_text_w(FNT_HEAD, ps); fx_put(FNT_HEAD, 604 - pw + 2, 221, RGB(0, 0, 0), ps, 14); fx_put(FNT_HEAD, 604 - pw, 220, RGB(0xFF, 0xC4, 0x00), ps, 14); }
            } else if (ts < 3.0f) {   /* the name, briefly, and how to leave */
                rdpq_set_mode_standard();
                t_text(t_fs, 24, 228, 400, ALIGN_LEFT, RGB(0xFF, 0xFF, 0xFF), RGB(0, 0, 0), title);
                t_text(t_fs, 440, 228, 176, ALIGN_RIGHT, RGB(0xC0, 0xC0, 0xC0), RGB(0, 0, 0), "B  Back");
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
    return stop;
}
/* the attract clip that is due: called between frames */
static void at_play(menu_t *menu) {
    int fi = at_fav; at_fav = -1; grid_entry_t *e = &fav_entry_cache[fi];
    if (!e->info_loaded) { load_rom_info_into(e, fi, menu); e->info_loaded = true; }
    game_meta_t m; ks_line[0] = 0; snprintf(ks_title, sizeof ks_title, "%s", e->meta_name[0] ? e->meta_name : e->title);
    if (gm_meta_lookup(menu, e->game_code, e->special, &m)) {
        if (m.title && m.title[0]) snprintf(ks_title, sizeof ks_title, "%s", m.title);
        const char *rel = m.release_us ? m.release_us : m.release_jp ? m.release_jp : m.release_eu; bool hy = rel && strlen(rel) >= 4, hd = m.developer && m.developer[0];
        snprintf(ks_line, sizeof ks_line, "%.4s%s%s", hy ? rel : "", hy && hd ? "  -  " : "", hd ? m.developer : "");
    }
    vid_codec_init(); rspq_wait();
    { heap_stats_t hs; sys_get_heap_stats(&hs); debugf("[ATTRACT] %s free %dK\n", at_file, (hs.total - hs.used) / 1024); }
    bool hit = vid_run(menu, at_file, ks_title, ks_line, true);
    menu->actions = (typeof(menu->actions)){ 0 };
    ks_t0 = get_ticks_ms() - KS_FADE_MS * 2 - KS_HOLD_MS - 1;
    if (hit) {                                                  /* land on the game that caught your eye */
        ss_deactivate();
        at_hit_ms = (uint32_t)get_ticks_ms(); at_hit_run = 0;
        for (int gi = 0; gi < fav_count; gi++) if (fav_indices[gi] == fi) { sel_fav = gi; car_pos = gi; ensure_visible(); break; }
        sound_play_effect(SFX_GRID_BACK);
    }
}


static void vid_play(menu_t *menu) {
    if (!vid_available(menu)) return;
    vid_codec_init(); lv_stop();
    sound_music_stop();
    gm_invalidate_all_art();          /* give the decoder the cover memory */
    gm_free_inspect_boxart();
    insp_boxart_fav = -1;
    rspq_wait();
    { heap_stats_t hs; sys_get_heap_stats(&hs); debugf("[VIDEO] free %dK before\n", (hs.total - hs.used) / 1024); }
    debugf("[VIDEO] play %s\n", vid_file);
    vid_run(menu, vid_file, car_title(menu, &fav_entry_cache[fav_indices[sel_fav]], fav_indices[sel_fav]), "", false);
    menu->actions = (typeof(menu->actions)){ 0 };   /* the stop press shouldn't also act in the menu */
    debugf("[VIDEO] done\n");
}
