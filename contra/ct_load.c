/*
 * Loading a set: the ROM files into their regions, then each 007121's
 * graphics put together and turned into the core's 4-bit pixels.
 *
 * MAME loads a 007121's 512 KB of graphics from two ROMs, a byte from each in
 * turn (ROM_LOAD16_BYTE: the even bytes from one, the odd ones from the
 * other), and decodes them with gfx_8x8x4_packed_msb: 8x8 tiles of 32 bytes,
 * 4 bytes a row, two pixels a byte, the left one in the high nibble. The core
 * keeps the left pixel in the low nibble, so each byte's nibbles are swapped.
 */
#include "ct_internal.h"

#include <stdlib.h>

typedef struct
{
    const ct_set_info_t *s;
    uint8_t *region[CT_R_COUNT];
} load_ctx_t;

static uint8_t *dest(void *arg, int i)
{
    load_ctx_t *c = (load_ctx_t *)arg;
    const ct_romfile_t *f = &c->s->files[i];
    if (!c->region[f->region])
        return NULL;
    return c->region[f->region] + f->offset;
}

/* even and odd bytes, n of each, to 2n bytes of pixels */
static void interleave(const uint8_t *even, const uint8_t *odd, uint32_t n, uint8_t *out)
{
    for (uint32_t i = 0; i < n; i++)
    {
        const uint8_t e = even[i], o = odd[i];
        out[2 * i] = (uint8_t)((e << 4) | (e >> 4));
        out[2 * i + 1] = (uint8_t)((o << 4) | (o >> 4));
    }
}

ct_files_t ct_load(ct_set_id_t set, int v, const ct_io_t *io, const char *dir, void *(*alloc)(uint32_t),
                   void (*free_fn)(void *), const uint8_t **parts, uint32_t *part_sizes)
{
    const ct_set_info_t *s = &ct_sets[set];
    load_ctx_t c;
    c.s = s;
    for (int p = 0; p < CT_P_COUNT; p++)
    {
        parts[p] = NULL;
        part_sizes[p] = 0;
    }
    for (int r = 0; r < CT_R_COUNT; r++)
    {
        c.region[r] = NULL;
        if (!s->region_size[r])
            continue;
        c.region[r] = (uint8_t *)alloc(s->region_size[r]);
        if (!c.region[r])
            goto fail;
        memset(c.region[r], 0xff, s->region_size[r]); /* MAME's ROMREGION_ERASEFF */
    }

    const ct_files_t want = ct_variant_files(set, v);
    const ct_files_t got = ct_load_files(set, want, io, dir, dest, &c);
    if (got != want)
    {
        for (int r = 0; r < CT_R_COUNT; r++)
            if (c.region[r])
                free_fn(c.region[r]);
        return got;
    }

    /* the programs, as they are */
    parts[CT_P_MAIN] = c.region[CT_R_MAIN];
    part_sizes[CT_P_MAIN] = s->region_size[CT_R_MAIN];
    c.region[CT_R_MAIN] = NULL;
    parts[CT_P_SOUND] = c.region[CT_R_SOUND];
    part_sizes[CT_P_SOUND] = s->region_size[CT_R_SOUND];
    c.region[CT_R_SOUND] = NULL;

    /* the PROMs: the second 007121's tile lookup is the first one's */
    uint8_t *proms = c.region[CT_R_PROMS];
    for (int i = 0; i < 0x100; i++)
        proms[0x300 + i] = proms[0x100 + i];
    parts[CT_P_PROMS] = proms;
    part_sizes[CT_P_PROMS] = 0x400;
    c.region[CT_R_PROMS] = NULL;

    /* the graphics, put together */
    static const struct
    {
        uint8_t part, even, odd;
    } gfx[] = {
        {CT_P_GFX1, CT_R_GFX1_EVEN, CT_R_GFX1_ODD},
        {CT_P_GFX2, CT_R_GFX2_EVEN, CT_R_GFX2_ODD},
    };
    for (unsigned k = 0; k < sizeof(gfx) / sizeof(gfx[0]); k++)
    {
        const uint32_t n = s->region_size[gfx[k].even];
        uint8_t *out = (uint8_t *)alloc(2 * n);
        if (!out)
            goto fail;
        interleave(c.region[gfx[k].even], c.region[gfx[k].odd], n, out);
        parts[gfx[k].part] = out;
        part_sizes[gfx[k].part] = 2 * n;
        free_fn(c.region[gfx[k].even]);
        free_fn(c.region[gfx[k].odd]);
        c.region[gfx[k].even] = c.region[gfx[k].odd] = NULL;
    }
    return got;

fail:
    for (int r = 0; r < CT_R_COUNT; r++)
        if (c.region[r])
            free_fn(c.region[r]);
    for (int p = 0; p < CT_P_COUNT; p++)
    {
        if (parts[p])
            free_fn((void *)parts[p]);
        parts[p] = NULL;
        part_sizes[p] = 0;
    }
    return 0;
}
