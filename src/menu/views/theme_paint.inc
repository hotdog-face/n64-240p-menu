/* ==================================================================
   PAINT theme (default home screen). A toy paint-program look: thick ink
   outlines, chunky tool buttons (= mood shelves), a framed canvas holding the
   gameplay screenshot, the cover as a tilted die-cut sticker, tags, and a
   palette tray of small covers with the selection ringed in red.
   Included from games_grid.c (uses its statics). 640x240: every vertical size
   is half the square-pixel size; text is the pre-widened PixelMplus.
   Safe area on the user's CRT: x 32..608, y 30..216.
   ================================================================== */

#define P_INK   RGBA32(0x18, 0x14, 0x1C, 0xFF)
#define P_YEL   RGBA32(0xFC, 0xD4, 0x28, 0xFF)
#define P_RED   RGBA32(0xE8, 0x34, 0x30, 0xFF)
#define P_ORG   RGBA32(0xFA, 0x8C, 0x1E, 0xFF)
#define P_GRN   RGBA32(0x3C, 0xB8, 0x50, 0xFF)
#define P_BLU   RGBA32(0x30, 0x78, 0xE8, 0xFF)
#define P_PUR   RGBA32(0x96, 0x50, 0xD2, 0xFF)
#define P_SKY   RGBA32(0x78, 0xC8, 0xFA, 0xFF)
#define P_SKY2  RGBA32(0x68, 0xBA, 0xF4, 0xFF)
#define P_PAPER RGBA32(0xF0, 0xEC, 0xE2, 0xFF)
#define P_TRAY  RGBA32(0xC8, 0xCC, 0xD6, 0xFF)
#define P_WHITE RGBA32(0xFF, 0xFF, 0xFF, 0xFF)

static void t_title(int x, int y, int w, int align, color_t c, color_t oc, const char *s);   /* themes.inc */
static int t_title_lines;                                                       /* themes.inc */
static sprite_t *p_tool[8][2];
static sprite_t *p_pots, *p_squiggle, *p_dots;
static bool p_loaded = false;

static void paint_load(void) {
    if (p_loaded) return;
    static const char *names[8] = { "star", "folder", "balloon", "flag", "bolt", "map", "moon", "cart" };
    char path[64];
    for (int i = 0; i < 8; i++) {
        snprintf(path, sizeof path, "rom:/paint_tool_%s.sprite", names[i]);    p_tool[i][0] = sprite_load(path);
        snprintf(path, sizeof path, "rom:/paint_tool_%s_on.sprite", names[i]); p_tool[i][1] = sprite_load(path);
    }
    p_pots     = sprite_load("rom:/paint_pots.sprite");
    p_squiggle = sprite_load("rom:/paint_squiggle.sprite");
    p_dots     = sprite_load("rom:/paint_dots.sprite");
    p_loaded = true;
}

static void paint_unload(void) {
    if (!p_loaded) return;
    rspq_wait();
    for (int i = 0; i < 8; i++) for (int k = 0; k < 2; k++) { sprite_free(p_tool[i][k]); p_tool[i][k] = NULL; }
    sprite_free(p_pots); sprite_free(p_squiggle); sprite_free(p_dots); p_pots = p_squiggle = p_dots = NULL;
    p_loaded = false;
}

/* Filled box with rounded corners. r = corner radius in horizontal pixels; the
   vertical radius is r/2 rows (240p pixels are twice as tall as wide). */
static void p_rbox(int x0, int y0, int x1, int y1, int r, color_t c) {
    int ry = r / 2;
    if (ry < 1 || x1 - x0 < 2 * r || y1 - y0 < 2 * ry) { ui_components_box_draw(x0, y0, x1, y1, c); return; }
    rdpq_mode_push();
    rdpq_set_mode_fill(c);
    for (int k = 0; k < ry; k++) {
        float dy = (float)r - (2.0f * k + 1.0f);                 /* square-pixel distance from corner centre */
        float in = (float)r - sqrtf((float)(r * r) - dy * dy);
        int ix = (int)(in + 0.5f);
        rdpq_fill_rectangle(x0 + ix, y0 + k, x1 - ix, y0 + k + 1);
        rdpq_fill_rectangle(x0 + ix, y1 - k - 1, x1 - ix, y1 - k);
    }
    rdpq_fill_rectangle(x0, y0 + ry, x1, y1 - ry);
    rdpq_mode_pop();
}

/* Ink-outlined rounded box: w px outline left/right, w/2 rows top/bottom. */
static void p_obox(int x0, int y0, int x1, int y1, int r, color_t fill, int w) {
    p_rbox(x0, y0, x1, y1, r, P_INK);
    int wy = w / 2; if (wy < 1) wy = 1;
    p_rbox(x0 + w, y0 + wy, x1 - w, y1 - wy, r > w ? r - w : 0, fill);
}

static void p_sprite(sprite_t *s, int x, int y) {
    if (!s) return;
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_alphacompare(1);
        rdpq_sprite_blit(s, x, y, NULL);
    rdpq_mode_pop();
}

/* A cover (or screenshot) fitted into w x h (h in 240p rows), top-left at x,y.
   Returns the drawn size through dw/dh. Optional rotation about its centre. */
static void p_art(surface_t *img, int x, int y, int w, int h, float theta, int *dw, int *dh) {
    float sx = (float)w / img->width, sy = (float)(h * 2) / img->height;
    float sc = (sx < sy) ? sx : sy;
    int ow = (int)(img->width * sc), oh = (int)(img->height * sc / 2);
    if (dw) *dw = ow;
    if (dh) *dh = oh;
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        if (theta != 0.0f) {
            rdpq_tex_blit(img, x + ow / 2, y + oh / 2, &(rdpq_blitparms_t){
                .cx = img->width / 2, .cy = img->height / 2,
                .scale_x = sc, .scale_y = sc / 2, .theta = theta });
        } else {
            rdpq_tex_blit(img, x, y, &(rdpq_blitparms_t){ .scale_x = sc, .scale_y = sc / 2 });
        }
    rdpq_mode_pop();
}

/* A solid rotated rectangle (sticker backing / its shadow): draws the image's
   footprint in one flat colour. */
static void p_footprint(surface_t *img, int cx, int cy, float sc, float theta, color_t c, bool blend) {
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_set_prim_color(c);
        rdpq_mode_combiner(RDPQ_COMBINER1((0,0,0,PRIM), (0,0,0,PRIM)));
        if (blend) rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_tex_blit(img, cx, cy, &(rdpq_blitparms_t){
            .cx = img->width / 2, .cy = img->height / 2,
            .scale_x = sc, .scale_y = sc / 2, .theta = theta });
    rdpq_mode_pop();
}

static void fx_tail(char *b);   /* theme_fx.inc */
static int p_text_w(int font, const char *s) {
    rdpq_paragraph_t *par = rdpq_paragraph_build(&(rdpq_textparms_t){ 0 }, font, s, &(int){ strlen(s) });
    int w = (int)(par->bbox.x1 - par->bbox.x0);
    rdpq_paragraph_free(par);
    return w;
}

/* A coloured tag with white outlined text; returns the x after it. */
static int p_tag(int x, int y, const char *s, color_t c) {
    int w = p_text_w(t_fs, s) + 20;
    p_obox(x, y, x + w, y + 15, 8, c, 2);
    rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_WHITE }, t_fs, x + 10, y + 12, s);
    return x + w + 8;
}

static void paint_tri(const float *q) { rdpq_mode_push(); rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_set_prim_color(P_GRN); rdpq_triangle(&TRIFMT_FILL, &q[0], &q[2], &q[4]); rdpq_mode_pop(); }
static bool lv_draw(menu_t *menu, float x, float y, float w, float h);
static void bdg_home(menu_t *menu, int x, int y, int xmax, color_t c);
static void draw_carousel_paint(menu_t *menu) {
    paint_load();
    fonts_load_big();
    /* other themes restyle slot STL_INK per print: put Paint's ink back */
    for (int fo = FNT_BIG; fo <= FNT_SMALL; fo++) {
        rdpq_font_t *f = (rdpq_font_t *)rdpq_text_get_font(fo);
        if (f) rdpq_font_style(f, STL_INK, &(rdpq_fontstyle_t){ .color = P_INK, .outline_color = RGBA32(0x18, 0x14, 0x1C, 0x00) });
    }
    int sfi = fav_indices[sel_fav];
    grid_entry_t *ec = car_prepare(menu);

    /* ---- Backdrop: sky-blue checks over the whole screen ---- */
    ui_components_box_draw(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, P_SKY);
    rdpq_mode_push();
    rdpq_set_mode_fill(P_SKY2);
    for (int y = 0; y < DISPLAY_HEIGHT; y += 16)
        for (int x = ((y / 16) & 1) ? 32 : 0; x < DISPLAY_WIDTH; x += 64)
            rdpq_fill_rectangle(x, y, x + 32, y + 16);
    rdpq_mode_pop();

    /* ---- Top toolbar ---- */
    ui_components_box_draw(0, 0, DISPLAY_WIDTH, 47, P_YEL);
    ui_components_box_draw(0, 47, DISPLAY_WIDTH, 49, P_INK);
    p_sprite(p_dots, 40, 34);
    { char hd[48]; snprintf(hd, sizeof hd, "GAME STUDIO  /  %s", shelves[active_shelf].name);
      for (char *c = hd; *c; c++) *c = toupper((unsigned char)*c);
      rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK }, FNT_SMALL, 140, 44, hd); }
    char count[24];
    snprintf(count, sizeof count, "%d / %d", fav_count ? sel_fav + 1 : 0, fav_count);
    { int cw = p_text_w(FNT_SMALL, count) + 18; if (cw < 104) cw = 104;   /* grows with "137 / 145" */
      p_obox(604 - cw, 32, 604, 46, 7, P_WHITE, 2);
      rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK, .width = cw, .align = ALIGN_CENTER },
                      FNT_SMALL, 604 - cw, 44, count); }

    /* ---- Tool column = shelves (pressed = active) ---- */
    /* Each icon IS a shelf (L / C-up / C-down move between them; the pressed one is where you are).
       Icon per shelf by name: All folder, Starred star, Homebrew cart, Party balloon, Racing flag,
       Action bolt, Adventure map, Chill moon. */
    for (int i0 = active_shelf > 7 ? active_shelf - 7 : 0, r_ = 0; r_ < 8 && i0 + r_ < SHELF_COUNT; r_++) { int i = i0 + r_;
        const char *n = shelves[i].name; int ic = 1;
        if      (!strcmp(n, "Starred"))   ic = 0;
        else if (!strcmp(n, "Homebrew"))  ic = 7;
        else if (!strcmp(n, "Party"))     ic = 2;
        else if (!strcmp(n, "Racing"))    ic = 3;
        else if (!strcmp(n, "Action"))    ic = 4;
        else if (!strcmp(n, "Adventure")) ic = 5;
        else if (!strcmp(n, "Chill"))     ic = 6;
        if (i == active_shelf) p_obox(30, 47 + r_ * 22, 90, 72 + r_ * 22, 9, P_WHITE, 2);   /* lit: sits in a white tray */
        p_sprite(p_tool[ic][i == active_shelf ? 1 : 0], 34, 50 + r_ * 22);
        if (!strcmp(n, "Mech")) { int y = 52 + r_ * 22; color_t bg = i == active_shelf ? P_WHITE : P_TRAY, m = RGBA32(0x58, 0x60, 0x78, 0xFF);      /* a robot's head */
            ui_components_box_draw(44, y, 76, y + 15, bg); ui_components_box_draw(58, y, 62, y + 3, P_INK); ui_components_box_draw(48, y + 3, 72, y + 14, m); ui_components_box_draw(44, y + 6, 47, y + 11, m); ui_components_box_draw(73, y + 6, 76, y + 11, m);
            ui_components_box_draw(51, y + 5, 69, y + 9, P_INK); ui_components_box_draw(53, y + 6, 58, y + 8, P_YEL); ui_components_box_draw(62, y + 6, 67, y + 8, P_YEL); ui_components_box_draw(54, y + 11, 66, y + 12, P_INK); }
        if (!strcmp(n, "Continue")) { ui_components_box_draw(46, 53 + r_ * 22, 74, 66 + r_ * 22, i == active_shelf ? P_WHITE : P_TRAY); const float q[6] = { 52, 53.f + r_ * 22, 72, 59.5f + r_ * 22, 52, 66.f + r_ * 22 }; paint_tri(q); }
    }

    /* ---- Canvas: framed gameplay screenshot ---- */
    p_rbox(100, 55, 344, 138, 8, P_INK);                       /* chunky drop */
    p_obox(96, 52, 340, 135, 8, P_PAPER, 3);
    component_boxart_t *sb = insp_boxart;
    if (lv_draw(menu, 106, 56, 228, 70)) { }
    else if (sb && !sb->loading && sb->image) {
        int dw, dh;
        p_art(sb->image, 106, 56, 228, 70, 0.0f, &dw, &dh);
        (void)dw; (void)dh;
    } else {
        ui_components_box_draw(106, 56, 334, 126, RGBA32(0x30, 0x38, 0x48, 0xFF));
    }
    ui_components_box_draw(104, 55, 336, 56, P_INK);
    ui_components_box_draw(104, 126, 336, 127, P_INK);
    ui_components_box_draw(104, 55, 106, 127, P_INK);
    ui_components_box_draw(334, 55, 336, 127, P_INK);
    p_sprite(p_pots, 108, 128);

    /* ---- Cover as a tilted die-cut sticker ---- */
    component_boxart_t *cb = boxart_cache[sfi];
    if (cb && !cb->loading && cb->image) {
        surface_t *img = cb->image;
        float sx = 150.0f / img->width, sy = 160.0f / img->height;
        float sc = (sx < sy) ? sx : sy;
        int cx = 432, cy = 93;
        const float th = 0.09f;
        float bsc = sc * (1.0f + 14.0f / (img->width * sc));    /* backing a few px larger */
        p_footprint(img, cx + 6, cy + 4, bsc, th, RGBA32(0x18, 0x14, 0x1C, 0x90), true);
        p_footprint(img, cx, cy, bsc * 1.02f, th, P_INK, false);
        p_footprint(img, cx, cy, bsc, th, P_WHITE, false);
        rdpq_mode_push();
            rdpq_set_mode_standard();
            rdpq_mode_filter(FILTER_BILINEAR);
            rdpq_tex_blit(img, cx, cy, &(rdpq_blitparms_t){
                .cx = img->width / 2, .cy = img->height / 2,
                .scale_x = sc, .scale_y = sc / 2, .theta = th });
        rdpq_mode_pop();
    }

    /* ---- Title, scribbled underline, tags ---- */
    const char *title = car_title(menu, ec, sfi);
    t_title(96, 160, 340, ALIGN_LEFT, P_INK, RGBA32(0x18, 0x14, 0x1C, 0x00), title);
    int tw = p_text_w(FNT_BIG, title); if (tw > 340) tw = 340; if (tw < 60) tw = 60;
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_alphacompare(1);
        if (t_title_lines < 2) rdpq_sprite_blit(p_squiggle, 96, 163, &(rdpq_blitparms_t){ .width = tw < 300 ? tw : 300 });
    rdpq_mode_pop();
    int x = 96;
    char tag[32];
    if (inspect_has_meta) {
        const char *rel = inspect_meta.release_us ? inspect_meta.release_us
                        : inspect_meta.release_jp ? inspect_meta.release_jp : inspect_meta.release_eu;
        if (rel && strlen(rel) >= 4) { snprintf(tag, sizeof tag, "%.4s", rel); x = p_tag(x, 174, tag, P_GRN); }
        if (inspect_meta.developer && inspect_meta.developer[0]) {
            /* whole words only: "Probe Entertainment" -> "Probe", never "Probe Entertainm" */
            snprintf(tag, sizeof tag, "%s", inspect_meta.developer);
            while (p_text_w(FNT_SMALL, tag) > 150) { char *sp = strrchr(tag, ' '); if (!sp) { tag[14] = 0; break; } *sp = 0; fx_tail(tag); }
            x = p_tag(x, 174, tag, P_ORG);
        }
    }
    if (ec->has_save > 0) x = p_tag(x, 174, "Saved", P_PUR);
    bdg_home(menu, x + 2, 186, 436, P_INK);

    /* ---- Hints card ---- */
#if defined(EMU_AUTOSTEP) && !defined(EMU_CLEAN)
    {   heap_stats_t hs; sys_get_heap_stats(&hs);
        rdpq_text_printf(&(rdpq_textparms_t){ .style_id = STL_INK }, FNT_SMALL, 40, 236,
                         "heap %dK used / %dK  free %dK", hs.used / 1024, hs.total / 1024, (hs.total - hs.used) / 1024);
        extern int emu_heap_used[8];
        rdpq_text_printf(&(rdpq_textparms_t){ .style_id = STL_INK }, FNT_SMALL, 40, 226,
                         "%d %d %d %d %d %d", emu_heap_used[0], emu_heap_used[1],
                         emu_heap_used[2], emu_heap_used[3], emu_heap_used[4], emu_heap_used[5]); }
#endif
    p_obox(440, 144, 610, 189, 8, P_WHITE, 3);
    rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK }, FNT_SMALL, 451, 158, "A  Play");
    rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK }, FNT_SMALL, 451, 171, "R  Menu");
    rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_INK }, FNT_SMALL, 451, 184, "Z  Surprise!");

    /* ---- Palette tray: small covers; the selection sits in the middle, bigger, ringed in red ---- */
    p_obox(96, 192, 448, 216, 10, P_TRAY, 3);
    rdpq_set_scissor(100, 192, 444, 216);
    const int slot = 52, mid = 272, gap = 13;   /* extra room either side of the bigger one */
    for (int i = sel_fav - 4; i <= sel_fav + 4; i++) {
        if (i < 0 || i >= fav_count || i == sel_fav) continue;
        float d = (float)i - car_pos;
        float g = d < -1.0f ? -1.0f : (d > 1.0f ? 1.0f : d);
        int x0 = mid + (int)(d * slot + g * gap) - 22, y0 = 196;
        component_boxart_t *b = boxart_cache[fav_indices[i]];
        ui_components_box_draw(x0 - 1, y0 - 1, x0 + 45, y0 + 18, P_INK);
        if (b && !b->loading && b->image) p_art(b->image, x0, y0, 44, 17, 0.0f, NULL, NULL);
    }
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    {
        const int w = 62, h = 23, x0 = mid - w / 2, y0 = 192;
        component_boxart_t *b = boxart_cache[fav_indices[sel_fav]];
        p_rbox(x0 - 8, y0 - 4, x0 + w + 8, y0 + h + 4, 8, P_INK);
        p_rbox(x0 - 6, y0 - 3, x0 + w + 6, y0 + h + 3, 6, P_RED);
        ui_components_box_draw(x0 - 2, y0 - 1, x0 + w + 2, y0 + h + 1, P_WHITE);
        ui_components_box_draw(x0, y0, x0 + w, y0 + h, P_INK);
        if (b && !b->loading && b->image) p_art(b->image, x0, y0, w, h, 0.0f, NULL, NULL);
    }
}
