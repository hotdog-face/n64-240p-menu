/* ==================================================================
   Drawing kit for the bold themes: gradients, polygons, bursts, halftone,
   big condensed titles and real 3D game boxes (perspective-correct, drawn
   with the RDP from the flat cover). Included before themes.inc.
   640x240: pixels are half as wide as they are tall, so every shape is
   worked out in square pixels and its height halved at the end.
   ================================================================== */
static int t_fs = FNT_SMALL, t_fb = FNT_BIG;   /* the active theme's text and title fonts */
#define FX_RGB(r, g, b) RGBA32((r), (g), (b), 0xFF)

static void fx_flat(color_t c) {
    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    if (c.a != 0xFF) rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_set_prim_color(c);
}
/* convex polygon, n points (x,y pairs, screen units) */
static void fx_poly(const float *p, int n, color_t c) {
    rdpq_mode_push(); fx_flat(c);
    for (int k = 1; k + 1 < n; k++) rdpq_triangle(&TRIFMT_FILL, p, p + 2 * k, p + 2 * k + 2);
    rdpq_mode_pop();
}
/* rectangle whose colour runs from top to bottom (alpha too), dithered so 16-bit colour doesn't band */
static void fx_grad(float x0, float y0, float x1, float y1, color_t a, color_t b) {
    const float A[4] = { a.r / 255.f, a.g / 255.f, a.b / 255.f, a.a / 255.f }, B[4] = { b.r / 255.f, b.g / 255.f, b.b / 255.f, b.a / 255.f };
    float v[4][6] = { { x0, y0, A[0], A[1], A[2], A[3] }, { x1, y0, A[0], A[1], A[2], A[3] },
                      { x1, y1, B[0], B[1], B[2], B[3] }, { x0, y1, B[0], B[1], B[2], B[3] } };
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_SHADE);
        rdpq_mode_dithering(DITHER_SQUARE_SQUARE);
        if (a.a != 0xFF || b.a != 0xFF) rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_triangle(&TRIFMT_SHADE, v[0], v[1], v[2]);
        rdpq_triangle(&TRIFMT_SHADE, v[0], v[2], v[3]);
    rdpq_mode_pop();
}
static color_t fx_dim(color_t c, float k);
/* Cut paper: flat shapes with a hand-cut edge. The edge is recut about six times a second, like a drawing on film.
   n corners, jag = how rough (0..1), ry in rows. */
static float fx_rnd(int s) { uint32_t r = (uint32_t)s * 2654435761u; r ^= r >> 15; r *= 2246822519u; r ^= r >> 13; return (r & 0xFFFF) / 65535.f; }
static int fx_boil(void) { return get_ticks_ms() / 170 % 4; }
static void fx_cut(float cx, float cy, float rx, float ry, int n, float jag, int seed, float rot, color_t c) {
    float v[2][2] = { { 0 } }, f[2] = { 0 }, o[2] = { cx, cy }; int b = seed * 97 + fx_boil() * 31;
    rdpq_mode_push(); fx_flat(c);
    for (int k = 0; k <= n; k++) {
        int q = k % n; float a = rot + q * 6.2831853f / n, r = 1 - jag * fx_rnd(seed * 131 + q) - .012f * fx_rnd(b + q);
        v[1][0] = cx + rx * r * cosf(a); v[1][1] = cy + ry * r * sinf(a);
        if (k) rdpq_triangle(&TRIFMT_FILL, o, v[0], v[1]); else { f[0] = v[1][0]; f[1] = v[1][1]; }
        v[0][0] = v[1][0]; v[0][1] = v[1][1];
    }
    (void)f; rdpq_mode_pop();
}
/* a strip of cut paper from y down to y1, its top edge rolling (amp) and hand-cut (rough) */
static void fx_strip(float y, float y1, float amp, float len, float ph, float rough, int seed, color_t c) {
    rdpq_mode_push(); fx_flat(c); int b = seed * 97 + fx_boil() * 31; float py = 0;
    for (int k = 0; k <= 20; k++) {
        float x = k * 32, ny = y + amp * sinf(x * len + ph) + rough * (fx_rnd(seed * 131 + k) - .5f) + .7f * (fx_rnd(b + k) - .5f);
        if (k) { float p0[2] = { x - 32, py }, p1[2] = { x, ny }, p2[2] = { x, y1 }, p3[2] = { x - 32, y1 }; rdpq_triangle(&TRIFMT_FILL, p0, p1, p2); rdpq_triangle(&TRIFMT_FILL, p0, p2, p3); }
        py = ny;
    }
    rdpq_mode_pop();
}
/* short marks that jump out around a point when you move */
static void fx_pop(float cx, float cy, float rx, float ry, uint32_t t, color_t c) {
    if (t > 420) return;
    float k = t / 420.f, a0 = 1 + .22f * k, a1 = 1 + .22f * (k < .5f ? k * 2 : 1) + .10f * (1 - k);
    for (int i = 0; i < 12; i++) { float a = i * .5236f + .26f, x = cosf(a), y = sinf(a), w = 5 * (1 - k) + 1; if (cx + rx * a1 * x < 330 || cy + ry * a1 * y > 188) continue;      /* not over the words */
        const float p[8] = { cx + rx * a0 * x - w * y, cy + ry * a0 * y + w * x / 2, cx + rx * a0 * x + w * y, cy + ry * a0 * y - w * x / 2, cx + rx * a1 * x + w * y, cy + ry * a1 * y - w * x / 2, cx + rx * a1 * x - w * y, cy + ry * a1 * y + w * x / 2 }; fx_poly(p, 4, c); }
}
/* flat ellipse on a floor */
static void fx_oval(float cx, float cy, float rx, float ry, color_t c) {
    rdpq_mode_push(); fx_flat(c);
    for (int k = 0; k < 28; k++) {
        float a = k * 6.2831853f / 28, b = (k + 1) * 6.2831853f / 28;
        float v0[2] = { cx, cy }, v1[2] = { cx + rx * cosf(a), cy + ry * sinf(a) }, v2[2] = { cx + rx * cosf(b), cy + ry * sinf(b) };
        rdpq_triangle(&TRIFMT_FILL, v0, v1, v2);
    }
    rdpq_mode_pop();
}
/* Smoothness guard: if a theme can't hold the frame rate on the console, its extras (rays that turn,
   mirror images of the neighbours, bubbles) switch off for as long as that theme is up. */
static bool fx_lite = false;
static bool fx_quiet(void);
static void fx_guard(int theme) {
    static int th = -1, slow = 0, n = 0; static uint32_t last = 0; uint32_t now = get_ticks_ms();
    if (theme != th) { th = theme; fx_lite = false; slow = n = 0; }
    uint32_t dt = now - last; last = now;
    if (dt > 100) { n = slow = 0; return; }     /* a load or a film, not drawing: judge afresh */
    if (fx_quiet()) { n = slow = 0; return; }   /* a clip, attract mode, a popup or loading: not the theme's own speed */
    if (dt > 24) slow++;
    if (++n >= 60) { if (slow > 40 && !fx_lite) { fx_lite = true; debugf("[LITE] theme %d slow %d/60 at %lu ms\n", theme, slow, now); } n = slow = 0; }
#ifdef EMU_AUTOSTEP
    emu_lite = fx_lite;
#endif
}
/* halftone: dots on a staggered grid that grow along (dx,dy) from nothing at d0 to full at d1 */
static void fx_halftone(int x0, int y0, int x1, int y1, float dx, float dy, float d0, float d1, color_t c) {
    static surface_t sh; static bool made = false;
    if (!made) {   /* 8 dot sizes, 20x10 each */
        static uint16_t buf[1600] __attribute__((aligned(16))); sh = surface_make_linear(buf, FMT_RGBA16, 160, 10); made = true;
        uint16_t *px = sh.buffer;
        for (int s = 0; s < 8; s++) for (int y = 0; y < 10; y++) for (int x = 0; x < 20; x++) {
            float fx = x - 9.5f, fy = (y - 4.5f) * 2, r = 2.0f + s * 1.35f;
            px[y * (sh.stride / 2) + s * 20 + x] = (fx * fx + fy * fy <= r * r) ? 0xFFFF : 0;
        }
        data_cache_hit_writeback(sh.buffer, sh.stride * 10);
    }
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER1((0,0,0,PRIM), (0,0,0,TEX0)));
        rdpq_mode_alphacompare(1);
        rdpq_set_prim_color(c);
        rdpq_tex_upload(TILE0, &sh, NULL);
        for (int y = y0, r = 0; y < y1; y += 5, r++)
            for (int x = x0 + ((r & 1) ? 10 : 0); x < x1; x += 20) {
                float d = (x * dx + y * 2 * dy - d0) / (d1 - d0); int s = (int)(d * 8);
                if (s < 0) continue;
                if (s > 7) s = 7;
                rdpq_texture_rectangle(TILE0, x, y, x + 20, y + 10, s * 20, 0);
            }
    rdpq_mode_pop();
}

/* ---- 3D box ---- */
typedef struct { float x, y, w; } fx_pt_t;                                   /* screen point + 1/depth */
static const rdpq_trifmt_t FX_TRI = { .pos_offset = 0, .shade_offset = 2, .shade_flat = false,
                                      .tex_offset = 6, .tex_tile = TILE0, .tex_mipmaps = 0, .z_offset = -1 };
/* A textured four-sided face. P gives the 3D corners (tl, tr, br, bl); the texture is cut into
   pieces that fit the RDP's 4 KB. l0..l3: brightness at the corners; a0/a1: alpha at top/bottom. */
static void fx_face(const surface_t *img, float s0, float s1, float t0, const float P[4][3], const float *l, float a0, float a1,
                    float cx, float cy) {
    tex_format_t f = surface_get_format(img);
    int tw = s1 - s0 < 9 ? 8 : 40, th = 2000 / (tw + 4); float H = img->height;
    if (f == FMT_RGBA32) th = th / 2 - 1;
    t0 = (int)(t0 * H);
    for (float s = s0; s < s1 - .01f; s += tw) for (float t = t0; t < H - .01f; t += th) {
        float se = s + tw > s1 ? s1 : s + tw, te = t + th > H ? H : t + th;
        int us = (int)se + 1, ut = (int)te + 1; if (us > img->width) us = img->width; if (ut > img->height) ut = img->height;
        rdpq_tex_upload_sub(TILE0, img, NULL, (int)s, (int)t, us, ut);
        float v[4][9]; const float cs[4] = { s, se, se, s }, ct[4] = { t, t, te, te };
        for (int k = 0; k < 4; k++) {
            float u = (cs[k] - s0) / (s1 - s0), w = ct[k] / H, q[3], aw = (ct[k] - t0) / (H - t0);
            for (int j = 0; j < 3; j++) q[j] = (P[0][j] * (1 - u) + P[1][j] * u) * (1 - w) + (P[3][j] * (1 - u) + P[2][j] * u) * w;
            float iw = 900.f / (900.f + q[2]), li = (l[0] * (1 - u) + l[1] * u) * (1 - w) + (l[3] * (1 - u) + l[2] * u) * w;
            v[k][0] = cx + q[0] * iw; v[k][1] = cy + q[1] * iw * .5f;
            v[k][2] = v[k][3] = v[k][4] = li > 1 ? 1 : li; v[k][5] = a0 + (a1 - a0) * aw;
            v[k][6] = cs[k]; v[k][7] = ct[k]; v[k][8] = iw;
        }
        rdpq_triangle(&FX_TRI, v[0], v[1], v[2]); rdpq_triangle(&FX_TRI, v[0], v[2], v[3]);
    }
}
/* The game box: cover on the front, its edge colours wrapped round the sides. w x h in screen units
   (h in rows). lit 1 = full brightness. refl: also the mirror image on a floor under it. */
static void fx_box(const surface_t *img, float cx, float cy, float w, float h, float yaw, float pitch, float roll, float lit, bool refl) {
    if (!img || !img->buffer) return;
    if (cx + w < 0 || cx - w > 640) return;
    /* Small boxes and mirror images read every 2nd or 3rd row, so the whole face is one row of texture
       pieces: about a quarter of the triangles. */
    surface_t few = *img; { int k = (img->height + 49) / 50; few.height = img->height / k; few.stride = img->stride * k; }
    bool small = h < 88;
    tex_format_t f = surface_get_format(img);
    if (f != FMT_RGBA16 && f != FMT_RGBA32) return;
    float hw = w / 2, hh = h, hd = (w > h * 2 ? w : h * 2) * .085f;
    float cyw = cosf(yaw), syw = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
    for (int pass = refl ? 0 : 1; pass < 2; pass++) {
        float V[8][3];   /* 0-3 front tl tr br bl, 4-7 back */
        for (int k = 0; k < 8; k++) {
            float x = ((k & 3) == 0 || (k & 3) == 3) ? -hw : hw, y = ((k & 3) < 2) ? -hh : hh, z = k < 4 ? -hd : hd;
            float x1 = x * cr - y * sr, y1 = x * sr + y * cr;                    /* roll, yaw, pitch */
            float x2 = x1 * cyw - z * syw, z2 = x1 * syw + z * cyw;
            V[k][0] = x2; V[k][1] = y1 * cp - z2 * sp; V[k][2] = y1 * sp + z2 * cp;
            if (pass == 0) V[k][1] = 2 * hh + 6 - V[k][1];                      /* mirrored in the floor */
        }
        rdpq_mode_push();
            rdpq_set_mode_standard();
            rdpq_mode_combiner(RDPQ_COMBINER_TEX_SHADE);
            rdpq_mode_filter(FILTER_BILINEAR);
            rdpq_mode_persp(true);
            float ab = 1;
            if (pass == 0) { rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); ab = .42f; }
            /* sides: which one faces us depends on the turn */
            int side = yaw > 0 ? 1 : 0;
            if (pass && fabsf(yaw) > .02f) {
                float S[4][3]; const int R_[4] = { 1, 5, 6, 2 }, L_[4] = { 4, 0, 3, 7 };
                for (int k = 0; k < 4; k++) memcpy(S[k], V[side ? L_[k] : R_[k]], sizeof S[k]);
                float d = lit * (.30f + .35f * fabsf(syw)); const float l[4] = { d, d, d * .8f, d * .8f };
                float e0 = side ? 1 : img->width - 4, e1 = side ? 4 : img->width - 1;
                fx_face(&few, e0, e1, 0, S, l, 1, 1, cx, cy);
            }
            float g = lit * (.80f + .20f * cyw), hi = lit * 1.0f; const float l[4] = { yaw > 0 ? g : hi, yaw > 0 ? hi : g, g * .94f, g * .94f };
            if (pass) fx_face(small ? &few : img, 0, img->width, 0, (const float (*)[3])V, l, 1, 1, cx, cy);
            else fx_face(&few, 0, img->width, .5f, (const float (*)[3])V, l, 0, ab, cx, cy);   /* only the lower half shows in the floor */
        rdpq_mode_pop();
    }
}
/* a thin edge around a box, so a white cover does not melt into a pale screen: the same box, a little larger, in one colour */
static void fx_box_edge(float cx, float cy, float w, float h, float yaw, float pitch, float roll, color_t c) {
    static uint16_t px[8 * 4] __attribute__((aligned(16))); static uint16_t last = 0; uint16_t v = color_to_packed16(c);
    if (v != last) { rspq_wait(); for (int k = 0; k < 32; k++) px[k] = v; data_cache_hit_writeback(px, sizeof px); last = v; }
    surface_t s = surface_make_linear(px, FMT_RGBA16, 8, 4);
    fx_box(&s, cx, cy, w + 6, h + 3, yaw, pitch, roll, 1, false);
}
/* flat-shaded turning cube, r = half its side */
static void fx_cube(float cx, float cy, float r, float yaw, float pitch, color_t c) {
    float cw = cosf(yaw), sw = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    for (int f = 0; f < 6; f++) {
        float P[8], nz = 0, ny = 0; int ax = f >> 1, sg = (f & 1) ? 1 : -1;
        for (int k = -1; k < 4; k++) {
            float v[3] = { 0, 0, 0 }; v[ax] = sg;
            if (k >= 0) { v[(ax + 1) % 3] = (k == 0 || k == 3) ? -1 : 1; v[(ax + 2) % 3] = k < 2 ? -1 : 1; }
            float x = v[0] * cw - v[2] * sw, z = v[0] * sw + v[2] * cw, y = v[1] * cp - z * sp; z = v[1] * sp + z * cp;
            if (k < 0) { nz = z; ny = y; } else { P[2 * k] = cx + x * r; P[2 * k + 1] = cy + y * r * .5f; }
        }
        float l = .55f - .34f * nz - .24f * ny;
        if (nz < -.01f) fx_poly(P, 4, fx_dim(c, l > 1 ? 1 : l));
    }
}
/* Average colour of a cover (cached), for lighting a scene with the game's own colour. */
static color_t fx_avg(const surface_t *img, color_t def) {
    static const void *key = NULL; static uint32_t sig = 0; static color_t col;
    if (!img || surface_get_format(img) != FMT_RGBA16) return def;
    const uint16_t *p = img->buffer; int st = img->stride / 2;
    uint32_t s = p[st * (img->height / 2) + img->width / 2] * 31u + p[st * (img->height / 3) + img->width / 3] * 7u + img->width;
    if (key == img->buffer && s == sig) return col;
    key = img->buffer; sig = s;
    float r = 0, g = 0, b = 0, n = 0.01f;
    for (int y = 4; y < img->height - 4; y += 6) for (int x = 4; x < img->width - 4; x += 6) {
        uint16_t c = p[y * st + x]; int R = (c >> 11) & 31, G = (c >> 6) & 31, B = (c >> 1) & 31;
        int mx = R > G ? (R > B ? R : B) : (G > B ? G : B), mn = R < G ? (R < B ? R : B) : (G < B ? G : B);
        float w = (mx - mn) * (mx - mn) + .3f; r += R * w; g += G * w; b += B * w; n += w;   /* vivid pixels count most */
    }
    r /= n; g /= n; b /= n; float m = r > g ? (r > b ? r : b) : (g > b ? g : b); if (m < 1) m = 1;
    float k = 235.f / m; col = RGBA32((int)(r * k), (int)(g * k), (int)(b * k), 0xFF);
    return col;
}
static color_t fx_dim(color_t c, float k) { return RGBA32((int)(c.r * k), (int)(c.g * k), (int)(c.b * k), c.a); }

/* ms since the selection last changed, and which way it went */
static int fx_dir = 1;
static uint32_t fx_since(void) {
    static int last = -1; static uint32_t t0 = 0;
    if (sel_fav != last) { fx_dir = sel_fav >= last ? 1 : -1; last = sel_fav; t0 = get_ticks_ms(); }
    return get_ticks_ms() - t0;
}
/* 1 -> 0 over ms, fast then gentle */
static float fx_ease(uint32_t t, float ms) { if (t >= ms) return 0; float k = 1 - t / ms; return k * k * k; }

/* ---- Type ---- */
static void fx_font(int f, color_t c) { rdpq_font_t *o = (rdpq_font_t *)rdpq_text_get_font(f); if (o) rdpq_font_style(o, STL_INK, &(rdpq_fontstyle_t){ .color = c, .outline_color = RGBA32(0, 0, 0, 0) }); }
static void fx_put(int f, int x, int y, color_t c, const char *s, int n) {
    if (n <= 0) return;
    fx_font(f, c); rdpq_text_printn(&(rdpq_textparms_t){ .style_id = STL_INK }, f, x, y, s, n);
}
static int fx_wn(int f, const char *s, int n) { char b[96]; snprintf(b, sizeof b, "%.*s", n, s); return n > 0 ? p_text_w(f, b) : 0; }
/* The part of the name fx_title had to leave out ("Ocarina of Time"): fx_dev shows it in the studio's place. */
static char fx_sub[64], k_src[80];
/* The game's name in capitals, as big as fits: one or two lines of font f in width w, subtitle dropped
   if it must be, else the text font. yb = baseline of the last line, step = line distance.
   Returns the number of lines; the right end of the last line goes to *xe. */
static int fx_title(int f, int x, int yb, int w, int maxl, int step, int align, color_t c, color_t sh, const char *src, int *xe) {
    static char buf[80]; static int k_f, k_w, k_m, cut, lines, w1, w2, font;
    char up[80]; snprintf(up, sizeof up, "%s", src ? src : "");
    if (strcmp(up, k_src) || f != k_f || w != k_w || maxl != k_m) {
        fx_sub[0] = 0; strcpy(k_src, up); k_f = f; k_w = w; k_m = maxl; font = f;
        for (int pass = 0; ; pass++) {
            strcpy(buf, up);
            for (char *q = buf; *q; q++) { *q = toupper((unsigned char)*q); if ((unsigned char)*q == 0xC3 && (unsigned char)q[1] == 0xA9) q[1] = 0x89; }
            if (pass == 1 || pass == 3) { char *p = strstr(buf, ": "); if (!p) p = strstr(buf, " - "); if (!p) p = strstr(buf, " ("); fx_sub[0] = 0; if (p) { const char *q = p + (p[0] == ' ' && p[1] == '-' ? 3 : 2); snprintf(fx_sub, sizeof fx_sub, "%s", q); char *e = strchr(fx_sub, ')'); if (e && !strchr(fx_sub, '(')) *e = 0; *p = 0; } }
            if (pass == 2) { font = FNT_DISPM; fx_sub[0] = 0; }
            if (pass == 4) { strcpy(buf, up); font = t_fs; fx_sub[0] = 0; }
            int n = strlen(buf); cut = 0; lines = 1; w1 = fx_wn(font, buf, n); w2 = 0;
            if (w1 <= w) break;
            if (maxl > 1 || pass == 4) {
                int best = 9999;
                for (int i = 1; i < n; i++) if (buf[i] == ' ') {
                    int a = fx_wn(font, buf, i), b = fx_wn(font, buf + i + 1, n - i - 1), m = a > b ? a : b;
                    if (m < best) { best = m; cut = i; w1 = a; w2 = b; }
                }
                if (cut && best <= w) { lines = 2; break; }
            }
            if (pass == 4) break;
        }
    }
    int st = font == f ? step : font == FNT_DISPM ? 20 : 14, n = strlen(buf), wl = lines == 2 ? w2 : w1;
    #define FX_X(W) (align == ALIGN_CENTER ? x + (w - (W)) / 2 : align == ALIGN_RIGHT ? x + w - (W) : x)
    for (int k = sh.a ? 0 : 1; k < 2; k++) {
        int o = k ? 0 : 1; color_t cc = k ? c : sh;
        if (lines == 2) { fx_put(font, FX_X(w1) + 3 * o, yb - st + o, cc, buf, cut); fx_put(font, FX_X(w2) + 3 * o, yb + o, cc, buf + cut + 1, n - cut - 1); }
        else fx_put(font, FX_X(w1) + 3 * o, yb + o, cc, buf, n);
    }
    if (xe) *xe = FX_X(wl) + wl;
    return lines;
}
/* round button + capital label; returns x after */
static int fx_btn(int x, int y, char l, color_t bg, color_t fg, const char *label, color_t lc) {
    char s[2] = { l, 0 }; int lw = p_text_w(FNT_LIST, s), bw = 26;
    p_rbox(x, y - 11, x + bw, y + 2, 13, bg);
    fx_put(FNT_LIST, x + (bw - lw) / 2 - 1, y, fg, s, 1);
    fx_put(FNT_HEAD, x + bw + 5, y, lc, label, strlen(label));
    return x + bw + 5 + p_text_w(FNT_HEAD, label) + 13;
}
/* a row of buttons ending at xr: "A:PLAY|R:MENU"; the first in colour c1, the rest c2 */
static void fx_btns(int xr, int y, const char *spec, color_t c1, color_t f1, color_t c2, color_t f2, color_t lc) {
    char b[64]; int w = -13;
    for (int pass = 0; pass < 2; pass++) {
        snprintf(b, sizeof b, "%s", spec); int x = xr - w, k = 0;
        for (char *p = b; p && *p; k++) { char *e = strchr(p, '|'); if (e) *e = 0;
            if (pass) x = fx_btn(x, y, p[0], k ? c2 : c1, k ? f2 : f1, p + 2, lc); else w += 31 + p_text_w(FNT_HEAD, p + 2) + 13;
            p = e ? e + 1 : NULL; }
    }
}
/* see-through bubble with a soft rim and a highlight, one small texture at any size */
__attribute__((unused)) static void fx_bubbles(int n, float now) {
    static surface_t sh; static bool made = false;
    if (!made) {
        static uint16_t buf[1600] __attribute__((aligned(16))); sh = surface_make_linear(buf, FMT_IA16, 40, 40); made = true; uint16_t *px = sh.buffer;
        for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) {
            float dx = (x - 19.5f) / 18.5f, dy = (y - 19.5f) / 18.5f, r = sqrtf(dx * dx + dy * dy), hx = dx + .38f, hy = dy + .42f;
            float a = r > 1.03f ? 0 : r > .97f ? .5f * (1.03f - r) / .06f : .10f + .40f * r * r * r * r;
            float h = 1 - sqrtf(hx * hx + hy * hy) / .24f; if (h > 0 && r < .95f) a += h > .4f ? .5f : h * 1.25f;
            px[y * (sh.stride / 2) + x] = 0xFF00 | (int)(255 * (a > 1 ? 1 : a));
        }
        data_cache_hit_writeback(sh.buffer, sh.stride * 40);
    }
    rdpq_mode_push(); rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER1((0,0,0,PRIM), (TEX0,0,PRIM,0))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_filter(FILTER_BILINEAR);
    rdpq_set_prim_color(RGBA32(0xF0, 0xC0, 0xFF, 0x90)); rdpq_tex_upload(TILE0, &sh, NULL);
    for (int k = 0; k < n; k++) {
        float s = 30 + k * 37 % 56, y = 270 - fmodf(now * (5 + k % 3 * 3) + k * 83, 330), x = 40 + k * 97 % 600 + 16 * sinf(now * .5f + k);
        rdpq_texture_rectangle_scaled(TILE0, x - s, y - s / 2, x + s, y + s / 2, 0, 0, 40, 40);
    }
    rdpq_mode_pop();
}
/* bar, optionally leaning */
static void fx_skew(float x0, float y0, float x1, float y1, float lean, color_t c) {
    const float p[8] = { x0 + lean, y0, x1 + lean, y0, x1, y1, x0, y1 }; fx_poly(p, 4, c);
}
static surface_t *fx_cover(int i) {
    if (i < 0 || i >= fav_count) return NULL;
    component_boxart_t *b = boxart_cache[fav_indices[i]];
    return (b && !b->loading && b->image) ? b->image : NULL;
}
/* fit a cover of physical shape a (w/h) into w x h rows */
static void fx_fit(float a, float w, float h, float *ow, float *oh) { *ow = h * 2 * a; *oh = h; if (*ow > w) { *ow = w; *oh = w / a / 2; } }
/* the studio's name in capitals, whole words dropped from the end until it fits w */
static const char *t_dev(void);
static int fx_devf = FNT_HEAD;   /* its font: the lighter, narrower list face when the heavy one is too wide */
/* after cutting words off a name: never end on a joining word or a slash ("TREASURE /") */
static void fx_tail(char *b) {
    static const char *const tail[] = { " &", " /", " THE", " AND", " OF", "," };
    for (int k = 0; k < 6; k++) { int l = strlen(b), m = strlen(tail[k]); if (l > m && !strcasecmp(b + l - m, tail[k])) { b[l - m] = 0; k = -1; } }
}
static int fx_dev(char *b, int n, int w) {
    snprintf(b, n, "%s", fx_sub[0] ? fx_sub : t_dev());
    for (char *q = b; *q; q++) *q = toupper((unsigned char)*q);
    bool cut = false;
    fx_devf = p_text_w(FNT_HEAD, b) <= w ? FNT_HEAD : p_text_w(FNT_LIST, b) <= w ? FNT_LIST : FNT_HEAD;
    while (p_text_w(fx_devf, b) > w || (cut && strstr(b, " COMPUTER"))) { char *s = strrchr(b, ' '); if (!s) break; *s = 0; cut = true; }
    if (cut) fx_tail(b);
    if (cut && !strcmp(b, "THE")) b[0] = 0;
    return b[0] ? p_text_w(fx_devf, b) : 0;
}
/* physical shape (w/h) of a cover, also when the iQue wall has halved it */
static float fx_ar(const surface_t *s) { return (float)s->width / (s->height < 90 && s->width > 100 ? s->height * 2 : s->height); }
static const char *fx_up(char *b, int n, const char *s) { snprintf(b, n, "%s", s); for (char *q = b; *q; q++) *q = toupper((unsigned char)*q); return b; }
