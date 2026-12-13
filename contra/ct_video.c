/*
 * Contra: the picture, after MAME's konami/contra.cpp (license BSD-3-Clause;
 * Carlos A. Lozano, Phil Stroffolino) and konami/k007121.cpp (Fabio Priuli,
 * Acho A. Tang, R. Belmont).
 *
 * Each 007121 has two 32x32 maps of 8x8 tiles (a byte of attributes and a
 * byte of code each, in two 1 KB halves) and a list of sprites; its
 * registers scroll the maps and say where the code's upper bits come from.
 * The raster is 280x224, back to front:
 *   - x 40..279: the second chip's map, opaque, scrolled; the first chip's
 *     map, pen 0 transparent, scrolled; the first chip's sprites, then the
 *     second's;
 *   - x 0..39, the score column (the top of the upright picture): the first
 *     chip's second map, fixed, pen 0 transparent, over the second chip's
 *     background colour.
 * Both scroll by (register 0 - 40, register 2); the picture's row 0 is line
 * 16 of the maps.
 *
 * A tile's code: bit 7 of the attribute is code bit 8; register 5 picks four
 * of the attribute's bits 3-6 as code bits 9-12, register 4 overrides those
 * its upper half selects, and register 3 bit 0 is code bit 13 (not for the
 * score column). Colour: bits 0-2 of the attribute.
 *
 * Sprites: 5 bytes each, latched by the chip at the start of vblank from one
 * of two 2 KB banks (register 3 bit 3), so they are shown a frame late, as
 * on the board. 8x8 to 32x32 pixels made of 8x8 tiles; the list ends after
 * the sprite that brings the count of 8x8 tiles to 264. Later sprites are
 * drawn on top.
 *
 * Colours: 128 of xBGR555 in RAM at 0c00, reached through four 256x4 lookup
 * PROMs, one for each chip's tiles and one for its sprites. Register 6 bits
 * 4-5 of each chip pick a quarter of the 128 colours for it; a sprite pen
 * whose PROM value is 0 is transparent.
 *
 * The picture is drawn in bands into the canvas (ct_render), in the order the
 * display shows the canvas: raster rows for tate, raster columns for the
 * upright picture (each becomes a canvas row; see ct_render). The graphics
 * are 4-bit pixels in memory (ct_load.c), read a row of a tile (32 bits) at a
 * time.
 */
#include "ct_internal.h"

/* The palette in the canvas's format. */
static uint16_t CT_RAM_DATA pal16[128];

/* Per chip, this frame: the tiles' colours (by attribute bits 0-2), the
 * sprites' colours and transparent pens (by colour code), and each map's
 * code bits 8-13 by attribute. */
static uint16_t CT_RAM_DATA tile_pal[2][8][16];
static uint16_t CT_RAM_DATA spr_pal[2][16][16];
static uint16_t CT_RAM_DATA spr_trans[2][16];
static uint16_t CT_RAM_DATA code_hi[3][256]; /* map 0 (chip 0), 1 (chip 1), 2 (score column) */
static uint16_t bg_colour;

/* The sprites of the frame, as 8x8 tiles on the raster. */
typedef struct
{
    int16_t x, y; /* raster: x 0..279, y 0..223 */
    uint16_t code;
    uint8_t color; /* bits 0-3 colour, bit 4 the chip */
    uint8_t flip;  /* bit 0 X, bit 1 Y */
} spr_tile_t;

#define MAX_SPR_TILES 560 /* 264 + 15 for each chip */
static spr_tile_t CT_RAM_DATA spr[MAX_SPR_TILES];
static int nspr;

void ct_video_init(void)
{
    nspr = 0;
}

void ct_video_reset(void)
{
    nspr = 0;
    m.palette_dirty = 1;
}

void ct_video_vblank(void)
{
    for (int c = 0; c < 2; c++)
    {
        const uint8_t *src = m.ram + (c ? CT_SPR1 : CT_SPR0) + ((m.k[c].ctrl[3] & 0x08) ? 0x800 : 0);
        memcpy(m.k[c].sprites, src, sizeof(m.k[c].sprites));
    }
}

/* ---------------------------------------------------------------------------
 * Colours
 * ------------------------------------------------------------------------ */

static inline uint16_t to_canvas(int r5, int g5, int b5)
{
    switch (m.fmt)
    {
    case CT_FMT_RGB444:
        return (uint16_t)(((r5 >> 1) << 8) | ((g5 >> 1) << 4) | (b5 >> 1));
    case CT_FMT_RGB565:
        return (uint16_t)((r5 << 11) | (((g5 << 1) | (g5 >> 4)) << 5) | b5);
    case CT_FMT_RGB555:
    default:
        return (uint16_t)((r5 << 10) | (g5 << 5) | b5);
    }
}

static void rebuild_palette(void)
{
    const uint8_t *p = m.ram + CT_PALETTE;
    for (int i = 0; i < 128; i++)
    {
        const uint16_t v = (uint16_t)(p[2 * i] | (p[2 * i + 1] << 8)); /* xBBBBBGGGGGRRRRR */
        pal16[i] = to_canvas(v & 31, (v >> 5) & 31, (v >> 10) & 31);
    }
    m.palette_dirty = 0;
    m.stats.palette_rebuilds++;
}

/* MAME's contra_state::palette: chip c, colour quarter q (register 6), pen i
 * of a group of 256 -> one of the 128 colours. Tiles use the odd groups,
 * sprites the even ones, whose PROM value 0 means transparent. */
static void build_colours(void)
{
    const uint8_t *prom = m.part[CT_P_PROMS];
    for (int c = 0; c < 2; c++)
    {
        const int q = (m.k[c].ctrl[6] >> 4) & 3;
        const uint8_t *tiles = prom + (c * 2 + 1) * 256;
        const uint8_t *sprites = prom + (c * 2) * 256;
        for (int col = 0; col < 8; col++)
            for (int pen = 0; pen < 16; pen++)
                tile_pal[c][col][pen] = pal16[((2 * q + 1) << 4) | (tiles[col * 16 + pen] & 15)];
        for (int col = 0; col < 16; col++)
        {
            uint16_t trans = 0;
            for (int pen = 0; pen < 16; pen++)
            {
                const uint8_t v = sprites[col * 16 + pen] & 15;
                spr_pal[c][col][pen] = pal16[((2 * q) << 4) | v];
                if (!v)
                    trans |= (uint16_t)(1 << pen);
            }
            spr_trans[c][col] = trans;
        }
    }
    /* the second chip's background pen: its tile colour 0, pen 0 */
    bg_colour = tile_pal[1][0][0];
}

/* MAME's get_tile_info and get_tx_tile_info, for every attribute byte */
static void build_codes(void)
{
    for (int map = 0; map < 3; map++)
    {
        const k007121_t *k = &m.k[map == 1 ? 1 : 0];
        const uint8_t ctrl3 = k->ctrl[3], ctrl4 = k->ctrl[4], ctrl5 = k->ctrl[5];
        const int bit0 = (ctrl5 >> 0) & 3, bit1 = (ctrl5 >> 2) & 3, bit2 = (ctrl5 >> 4) & 3, bit3 = (ctrl5 >> 6) & 3;
        const int mask = (ctrl4 >> 4) & 0x0f;
        for (int attr = 0; attr < 256; attr++)
        {
            int bank = (((attr >> (bit3 + 3)) & 1) << 3) | (((attr >> (bit2 + 3)) & 1) << 2) |
                       (((attr >> (bit1 + 3)) & 1) << 1) | ((attr >> (bit0 + 3)) & 1);
            if (map == 2)
                bank = ((attr & 0x80) >> 7) | (bank << 1);
            else
            {
                bank = (bank & ~mask) | (ctrl4 & mask);
                bank = ((attr & 0x80) >> 7) | (bank << 1) | ((ctrl3 & 0x01) << 5);
            }
            code_hi[map][attr] = (uint16_t)(bank * 256);
        }
    }
}

/* MAME's k007121_device::sprites_draw, into the frame's list (flip screen is
 * not emulated) */
static void build_sprites(void)
{
    static const uint8_t x_offset[4] = {0x0, 0x1, 0x4, 0x5};
    static const uint8_t y_offset[4] = {0x0, 0x2, 0x8, 0xa};
    nspr = 0;
    for (int c = 0; c < 2; c++)
    {
        const uint8_t *src = m.k[c].sprites;
        const int colbank = (m.k[c].ctrl[6] & 0x30) << 1;
        (void)colbank; /* the colour quarter is in spr_pal */

        /* the number of sprites: until 264 blocks of 8x8 */
        int num = 0, blocks = 0;
        while (blocks < 264 && num < 0x800 / 5)
        {
            switch (src[num * 5 + 4] & 0x0e)
            {
            case 0x02:
            case 0x04:
                blocks += 2;
                break;
            case 0x00:
                blocks += 4;
                break;
            case 0x08:
                blocks += 16;
                break;
            default:
                blocks += 1;
                break;
            }
            num++;
        }

        for (int i = 0; i < num; i++, src += 5)
        {
            int number = src[0];
            const int sprite_bank = src[1] & 0x0f;
            int sx = src[3];
            int sy = src[2];
            const int attr = src[4];
            const int xflip = (attr >> 4) & 1;
            const int yflip = (attr >> 5) & 1;
            const int color = (src[1] & 0xf0) >> 4;

            if (attr & 0x01)
                sx -= 256;
            if (sy >= 240)
                sy -= 256;
            sx += 40; /* set_sprite_offsets(40, 16) */

            number += ((sprite_bank & 0x3) << 8) + ((attr & 0xc0) << 4);
            number = number << 2;
            number += (sprite_bank >> 2) & 3;

            int width, height;
            switch (attr & 0x0e)
            {
            case 0x06:
                width = height = 1;
                break;
            case 0x02:
                width = 2;
                height = 1;
                number &= ~1;
                break;
            case 0x04:
                width = 1;
                height = 2;
                number &= ~2;
                break;
            case 0x00:
                width = height = 2;
                number &= ~3;
                break;
            case 0x08:
                width = height = 4;
                number &= ~0xf;
                break;
            default:
                width = height = 1;
                break;
            }

            for (int y = 0; y < height; y++)
            {
                const int ty = sy + y * 8 - CT_FIRST_LINE;
                if (ty <= -8 || ty >= CT_RH)
                    continue;
                for (int x = 0; x < width; x++)
                {
                    const int tx = sx + x * 8;
                    if (tx <= 40 - 8 || tx >= CT_RW || nspr >= MAX_SPR_TILES)
                        continue;
                    const int ex = xflip ? (width - 1 - x) : x;
                    const int ey = yflip ? (height - 1 - y) : y;
                    spr_tile_t *t = &spr[nspr++];
                    t->x = (int16_t)tx;
                    t->y = (int16_t)ty;
                    t->code = (uint16_t)((number + x_offset[ex] + y_offset[ey]) & 0x3fff);
                    t->color = (uint8_t)(color | (c << 4));
                    t->flip = (uint8_t)(xflip | (yflip << 1));
                }
            }
        }
    }
    m.stats.sprites_drawn = (uint32_t)nspr;
}

void CT_HOT(ct_render_begin)(void)
{
    if (m.set < 0)
        return;
    if (m.palette_dirty)
        rebuild_palette();
    build_colours();
    build_codes();
    build_sprites();
}

/* ---------------------------------------------------------------------------
 * Drawing a rectangle of the raster
 *
 * Straight into the canvas, through a view: raster pixel (x, y) is canvas
 * pixel base + x * xs + y * ys, which turns or mirrors the raster as the
 * orientation needs. The layers are drawn a tile at a time: the part of each
 * tile inside the rectangle, a row (32 bits, 8 pixels) at a time.
 * ------------------------------------------------------------------------ */

typedef struct
{
    uint16_t *base;
    int xs, ys;
} view_t;

static inline uint16_t *at(const view_t *v, int x, int y)
{
    return v->base + (x * v->xs + y * v->ys);
}

typedef struct
{
    const uint8_t *cram, *vram;
    const uint16_t *code_hi;
    const uint16_t (*pal)[16];
    const uint8_t *gfx;
    int scrollx, scrolly; /* raster (x, y) shows map pixel (x + scrollx, y + scrolly), each & 255 */
} layer_t;

/* A map over raster x xa..xb-1, y ya..yb-1; pen 0 transparent unless opaque. */
static void CT_HOT(layer_rect)(const layer_t *L, const view_t *v, int xa, int xb, int ya, int yb, int opaque)
{
    const int xs = v->xs, ys = v->ys;
    for (int y = ya; y < yb;)
    {
        const int my = (y + L->scrolly) & 255;
        const int ty = my & 7;
        int nrows = 8 - ty;
        if (nrows > yb - y)
            nrows = yb - y;
        const uint8_t *crow = L->cram + (my >> 3) * 32;
        const uint8_t *vrow = L->vram + (my >> 3) * 32;
        for (int x = xa; x < xb;)
        {
            const int mx = (x + L->scrollx) & 255;
            const int tx = mx & 7;
            int ncols = 8 - tx;
            if (ncols > xb - x)
                ncols = xb - x;
            const int col = mx >> 3;
            const uint8_t attr = crow[col];
            const uint32_t code = ((uint32_t)vrow[col] + L->code_hi[attr]) & 0x3fff;
            const uint32_t *g = (const uint32_t *)(L->gfx + code * 32) + ty;
            const uint16_t *pal = L->pal[attr & 7];
            uint16_t *row = at(v, x, y);
            for (int j = 0; j < nrows; j++, row += ys)
            {
                uint32_t px = g[j] >> (4 * tx);
                uint16_t *d = row;
                if (opaque)
                {
                    for (int k = 0; k < ncols; k++, px >>= 4, d += xs)
                        *d = pal[px & 15];
                }
                else if (px)
                {
                    for (int k = 0; k < ncols; k++, px >>= 4, d += xs)
                        if (px & 15)
                            *d = pal[px & 15];
                }
            }
            x += ncols;
        }
        y += nrows;
    }
}

/* The sprites over raster x xa..xb-1 (but not left of 40), y ya..yb-1. */
static void CT_HOT(draw_sprites)(const view_t *v, int xa, int xb, int ya, int yb)
{
    if (xa < 40)
        xa = 40;
    const int xs = v->xs, ys = v->ys;
    for (int i = 0; i < nspr; i++)
    {
        const spr_tile_t *t = &spr[i];
        const int y0 = t->y > ya ? t->y : ya;
        const int y1 = t->y + 8 < yb ? t->y + 8 : yb;
        if (y0 >= y1)
            continue;
        const int x0 = t->x > xa ? t->x : xa;
        const int x1 = t->x + 8 < xb ? t->x + 8 : xb;
        if (x0 >= x1)
            continue;
        const int chip = t->color >> 4, col = t->color & 15;
        const uint16_t *pal = spr_pal[chip][col];
        const uint16_t trans = spr_trans[chip][col];
        const uint32_t *tile = (const uint32_t *)(m.part[chip ? CT_P_GFX2 : CT_P_GFX1] + (uint32_t)t->code * 32);
        uint16_t *row = at(v, x0, y0);
        for (int y = y0; y < y1; y++, row += ys)
        {
            const int r = (t->flip & 2) ? 7 - (y - t->y) : (y - t->y);
            const uint32_t px = tile[r];
            if (!px && (trans & 1))
                continue;
            uint16_t *d = row;
            for (int x = x0; x < x1; x++, d += xs)
            {
                const int c = (t->flip & 1) ? 7 - (x - t->x) : (x - t->x);
                const int pen = (px >> (4 * c)) & 15;
                if (!((trans >> pen) & 1))
                    *d = pal[pen];
            }
        }
    }
}

/* Raster x xa..xb-1, y ya..yb-1, complete: either all in the score column
 * (x < 40) or all right of it, as the bands are 8 wide and 40 = 5 * 8, or a
 * whole row band. */
static void CT_HOT(render_rect)(const view_t *v, int xa, int xb, int ya, int yb)
{
    CT_PROF_START(t0);
    if (xa < 40)
    {
        /* the score column, over the second chip's background colour */
        const int xe = xb < 40 ? xb : 40;
        const layer_t tx = {m.ram + CT_CRAM2, m.ram + CT_VRAM2, code_hi[2], tile_pal[0], m.part[CT_P_GFX1],
                            0, CT_FIRST_LINE};
        for (int y = ya; y < yb; y++)
        {
            uint16_t *d = at(v, xa, y);
            for (int x = xa; x < xe; x++, d += v->xs)
                *d = bg_colour;
        }
        layer_rect(&tx, v, xa, xe, ya, yb, 0);
    }
    if (xb > 40)
    {
        const int xs = xa > 40 ? xa : 40;
        const layer_t l1 = {m.ram + CT_CRAM1, m.ram + CT_VRAM1, code_hi[1], tile_pal[1], m.part[CT_P_GFX2],
                            m.k[1].ctrl[0] - 40, m.k[1].ctrl[2] + CT_FIRST_LINE};
        const layer_t l0 = {m.ram + CT_CRAM0, m.ram + CT_VRAM0, code_hi[0], tile_pal[0], m.part[CT_P_GFX1],
                            m.k[0].ctrl[0] - 40, m.k[0].ctrl[2] + CT_FIRST_LINE};
        layer_rect(&l1, v, xs, xb, ya, yb, 1);
        layer_rect(&l0, v, xs, xb, ya, yb, 0);
        CT_PROF_ADD(5, t0);
        CT_PROF_START(t1);
        draw_sprites(v, xs, xb, ya, yb);
        CT_PROF_ADD(6, t1);
        return;
    }
    CT_PROF_ADD(5, t0);
}

/* ---------------------------------------------------------------------------
 * The orientations
 *
 * Upright (Tate off): the raster turned 90 degrees clockwise, as on the
 * cabinet (MAME's ROT90): upright pixel (ux, uy) is raster pixel
 * (uy, 223 - ux). A canvas row is a raster column, read bottom to top, so the
 * picture is drawn in strips of 8 raster columns, 8 canvas rows each. The
 * canvas is `stride` wide and 280 tall, the picture centred.
 *
 * Tate: the raster as it is, 280x224, centred in the 320x240 canvas, in
 * bands of 8 raster rows:
 *   Bottom left (CW):   canvas (20 + rx, 8 + ry), from the top of the raster;
 *   Bottom right (CCW): canvas (20 + 279 - rx, 8 + 223 - ry), from its bottom.
 * Either way the canvas is written top to bottom.
 * ------------------------------------------------------------------------ */

#define TATE_X0 ((CT_CANVAS_W - CT_RW) / 2) /* 20 */
#define TATE_Y0 ((CT_CANVAS_H - CT_RH) / 2) /* 8 */

/* A strip of 8 raster rows or columns: 8 rows of the canvas, r0.., columns
 * c0..c0+n-1, drawn through view v of the canvas fb. Straight into the canvas,
 * except on an SPI LCD (FRENS_LCD): that reads the canvas at any moment, a
 * column at a time, where HDMI reads a row just after it has been drawn, and a
 * strip drawn layer by layer would show half drawn there (little blocks
 * without the layers in front). There it is drawn here, with the canvas's
 * stride, and copied into the canvas in whole rows. */
#if FRENS_LCD
#define STRIP_ROWS 8
static uint16_t __attribute__((aligned(4))) strip[STRIP_ROWS * CT_CANVAS_W];
#endif

static void CT_HOT(render_strip)(const view_t *v, uint16_t *fb, int stride, int r0, int c0, int n, int xa, int xb,
                                 int ya, int yb)
{
#if FRENS_LCD
    if (stride <= CT_CANVAS_W)
    {
        /* the same view, shifted up by r0 canvas rows into the strip */
        const view_t s = {strip + (v->base - (fb + r0 * stride)), v->xs, v->ys};
        render_rect(&s, xa, xb, ya, yb);
        for (int r = 0; r < STRIP_ROWS; r++)
        {
            const uint16_t *src = strip + r * stride + c0;
            uint16_t *dst = fb + (r0 + r) * stride + c0;
            for (int i = 0; i < n; i++)
                dst[i] = src[i];
        }
        return;
    }
#endif
    (void)fb;
    (void)stride;
    (void)r0;
    (void)c0;
    (void)n;
    render_rect(v, xa, xb, ya, yb);
}

void CT_HOT(ct_render)(ct_orient_t orient, uint16_t *fb, int stride, void (*after_first)(void))
{
    if (m.set < 0)
    {
        if (after_first)
            after_first();
        return;
    }
    CT_PROF_START(t0);
    if (orient == CT_ORIENT_TATE_CW)
    {
        const view_t v = {fb + TATE_Y0 * stride + TATE_X0, 1, stride};
        for (int y = 0; y < CT_RH; y += 8)
        {
            render_strip(&v, fb, stride, TATE_Y0 + y, TATE_X0, CT_RW, 0, CT_RW, y, y + 8);
            if (y == 0 && after_first)
                after_first();
        }
    }
    else if (orient == CT_ORIENT_TATE_CCW)
    {
        const view_t v = {fb + (TATE_Y0 + CT_RH - 1) * stride + TATE_X0 + CT_RW - 1, -1, -stride};
        for (int y = CT_RH - 8; y >= 0; y -= 8)
        {
            render_strip(&v, fb, stride, TATE_Y0 + CT_RH - 8 - y, TATE_X0, CT_RW, 0, CT_RW, y, y + 8);
            if (y == CT_RH - 8 && after_first)
                after_first();
        }
    }
    else
    {
        const view_t v = {fb + (stride - CT_W) / 2 + CT_RH - 1, stride, -1};
        for (int rx = 0; rx < CT_RW; rx += 8)
        {
            render_strip(&v, fb, stride, rx, (stride - CT_W) / 2, CT_W, rx, rx + 8, 0, CT_RH);
            if (rx == 0 && after_first)
                after_first();
        }
    }
    CT_PROF_ADD(4, t0);
}

static void fill_rect(uint16_t *fb, int stride, int x, int y, int w, int h)
{
    for (int j = 0; j < h; j++)
    {
        uint16_t *p = fb + (y + j) * stride + x;
        for (int i = 0; i < w; i++)
            p[i] = 0;
    }
}

void ct_render_borders(ct_orient_t orient, uint16_t *fb, int stride)
{
    if (orient == CT_ORIENT_TATE_CW || orient == CT_ORIENT_TATE_CCW)
    {
        fill_rect(fb, stride, 0, 0, CT_CANVAS_W, TATE_Y0);
        fill_rect(fb, stride, 0, TATE_Y0 + CT_RH, CT_CANVAS_W, CT_CANVAS_H - TATE_Y0 - CT_RH);
        fill_rect(fb, stride, 0, TATE_Y0, TATE_X0, CT_RH);
        fill_rect(fb, stride, TATE_X0 + CT_RW, TATE_Y0, CT_CANVAS_W - TATE_X0 - CT_RW, CT_RH);
    }
    else
    {
        const int x0 = (stride - CT_W) / 2;
        fill_rect(fb, stride, 0, 0, x0, CT_H);
        fill_rect(fb, stride, x0 + CT_W, 0, stride - x0 - CT_W, CT_H);
    }
}
