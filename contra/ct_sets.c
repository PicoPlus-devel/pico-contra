/*
 * The ROM sets, from MAME's konami/contra.cpp. The files are found by size
 * and CRC32 (romload.c), so their names are only for messages.
 *
 * MAME's contra (US / Asia, set 1) with its clones contra1, contrae (US /
 * Asia), contraj, contraj1 (Japan), gryzor and gryzor1 (Europe), which
 * differ in the two program ROMs of the main CPU; contrae also has its
 * graphics on sixteen smaller ROMs and an earlier sprite lookup PROM of the
 * second 007121. The sound program, the graphics and the other PROMs are the
 * same in all of them. A file that versions share is listed once, for all of
 * them: the loader matches by CRC and would otherwise find the same file
 * twice. For the same reason the tile lookup PROM of the second 007121
 * (633f11.20g), which is the first one's (633e09.12g, the same CRC), is not
 * listed: ct_load copies it. MAME's merged zips hold every version (the
 * clones in subfolders); a split or non-merged set holds one. The bootlegs
 * are not offered.
 *
 * The DIP switches start at MAME's defaults. A menu offers all of them but
 * the cabinet, flip screen and control panel switches (the flipped picture is
 * not emulated).
 */
#include "ct.h"

#define N(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

#define V0 0x01
#define V1 0x02
#define V2 0x04
#define V3 0x08
#define V4 0x10
#define V5 0x20
#define V6 0x40

/* contra, contra1, contrae, contraj, contraj1, gryzor, gryzor1 (V0..V6).
 * Generated from MAME's ROM_START blocks; ROM_LOAD16_BYTE files go to the
 * even or odd region at half their offset. */
static const ct_romfile_t files_contra[] = {
    {"633e01.12a", 0xd1549255, 0x8000, CT_R_SOUND, 1, 0x00000, 0},
    {"633e08.10g", 0x9f0949fa, 0x100, CT_R_PROMS, 1, 0x00000, 0},
    {"633e09.12g", 0x14ca5e19, 0x100, CT_R_PROMS, 1, 0x00100, 0},
    {"633i02.17a", 0xb2f7bd9a, 0x10000, CT_R_MAIN, 1, 0x00000, V0 | V1},
    {"633m03.18a", 0xd045e1da, 0x10000, CT_R_MAIN, 1, 0x10000, V0},
    {"633e04.7d", 0x14ddc542, 0x40000, CT_R_GFX1_EVEN, 1, 0x00000, V0 | V1 | V3 | V4 | V5 | V6},
    {"633e05.7f", 0x42185044, 0x40000, CT_R_GFX1_ODD, 1, 0x00000, V0 | V1 | V3 | V4 | V5 | V6},
    {"633e06.16d", 0x9cf6faae, 0x40000, CT_R_GFX2_EVEN, 1, 0x00000, V0 | V1 | V3 | V4 | V5 | V6},
    {"633e07.16f", 0xf2d06638, 0x40000, CT_R_GFX2_ODD, 1, 0x00000, V0 | V1 | V3 | V4 | V5 | V6},
    {"633f10.18g", 0x2b244d84, 0x100, CT_R_PROMS, 1, 0x00200, V0 | V1 | V3 | V4 | V5 | V6},
    {"633i03.18a", 0x7fc0d8cf, 0x10000, CT_R_MAIN, 1, 0x10000, V1},
    {"633_e02.17a", 0x9d5ebe66, 0x10000, CT_R_MAIN, 1, 0x00000, V2},
    {"633_e03.18a", 0x7ebdb314, 0x10000, CT_R_MAIN, 1, 0x10000, V2},
    {"633_e04_a.7d", 0xe027f330, 0x10000, CT_R_GFX1_EVEN, 1, 0x00000, V2},
    {"633_e04_b.7d", 0xa71230f5, 0x10000, CT_R_GFX1_EVEN, 1, 0x10000, V2},
    {"633_e04_c.7d", 0x0b103d01, 0x10000, CT_R_GFX1_EVEN, 1, 0x20000, V2},
    {"633_e04_d.7d", 0xab3faa60, 0x10000, CT_R_GFX1_EVEN, 1, 0x30000, V2},
    {"633_e05_a.7f", 0x81a70a77, 0x10000, CT_R_GFX1_ODD, 1, 0x00000, V2},
    {"633_e05_b.7f", 0x55556f29, 0x10000, CT_R_GFX1_ODD, 1, 0x10000, V2},
    {"633_e05_c.7f", 0xacba86bf, 0x10000, CT_R_GFX1_ODD, 1, 0x20000, V2},
    {"633_e05_d.7f", 0x59cf234d, 0x10000, CT_R_GFX1_ODD, 1, 0x30000, V2},
    {"633_e06_a.16d", 0x030079c5, 0x10000, CT_R_GFX2_EVEN, 1, 0x00000, V2},
    {"633_e06_b.16d", 0xe17d5807, 0x10000, CT_R_GFX2_EVEN, 1, 0x10000, V2},
    {"633_e06_c.16d", 0x7d6a28cd, 0x10000, CT_R_GFX2_EVEN, 1, 0x20000, V2},
    {"633_e06_d.16d", 0x83db378f, 0x10000, CT_R_GFX2_EVEN, 1, 0x30000, V2},
    {"633_e07_a.16f", 0x8fcd40e5, 0x10000, CT_R_GFX2_ODD, 1, 0x00000, V2},
    {"633_e07_b.16f", 0x694e306e, 0x10000, CT_R_GFX2_ODD, 1, 0x10000, V2},
    {"633_e07_c.16f", 0xfb33f3ff, 0x10000, CT_R_GFX2_ODD, 1, 0x20000, V2},
    {"633_e07_d.16f", 0xcfab0988, 0x10000, CT_R_GFX2_ODD, 1, 0x30000, V2},
    {"633e10.18g", 0xe782c494, 0x100, CT_R_PROMS, 1, 0x00200, V2},
    {"633k02.17a", 0x5d5f7438, 0x10000, CT_R_MAIN, 1, 0x00000, V3 | V4},
    {"633n03.18a", 0xfedab568, 0x10000, CT_R_MAIN, 1, 0x10000, V3},
    {"633k03.18a", 0xbdb9196d, 0x10000, CT_R_MAIN, 1, 0x10000, V4},
    {"633j02.17a", 0xb5922f9a, 0x10000, CT_R_MAIN, 1, 0x00000, V5},
    {"633j03.18a", 0x20919162, 0x10000, CT_R_MAIN, 1, 0x10000, V5},
    {"633g3.17a", 0xbbd9e95e, 0x10000, CT_R_MAIN, 1, 0x00000, V6},
    {"633g2.18a", 0x92ca77bd, 0x10000, CT_R_MAIN, 1, 0x10000, V6},
}; /* 37 files */

#define DIP_HELP(text) text ". Saving restarts game"
#define DIP(label, text, port, mask, names, values) {label, DIP_HELP(text), port, mask, N(values), names, values}

/* KONAMI_COINAGE_LOC: the same choices for both slots, in the four bits of
 * each; all bits 0 is free play in slot 1 and no coin in slot 2. */
static const char *const coin_a_names[] = {
    "1 coin, 1 credit", "2 coins, 1 credit", "3 coins, 1 credit", "4 coins, 1 credit", "3 coins, 2 credits",
    "4 coins, 3 credits", "3 coins, 4 credits", "2 coins, 3 credits", "1 coin, 2 credits", "2 coins, 5 credits",
    "1 coin, 3 credits", "1 coin, 4 credits", "1 coin, 5 credits", "1 coin, 6 credits", "1 coin, 7 credits",
    "Free play",
};
static const char *const coin_b_names[] = {
    "1 coin, 1 credit", "2 coins, 1 credit", "3 coins, 1 credit", "4 coins, 1 credit", "3 coins, 2 credits",
    "4 coins, 3 credits", "3 coins, 4 credits", "2 coins, 3 credits", "1 coin, 2 credits", "2 coins, 5 credits",
    "1 coin, 3 credits", "1 coin, 4 credits", "1 coin, 5 credits", "1 coin, 6 credits", "1 coin, 7 credits",
    "No credits",
};
static const uint8_t coin_a[] = {0x0f, 0x08, 0x05, 0x02, 0x04, 0x01, 0x03, 0x07,
                                 0x0e, 0x06, 0x0d, 0x0c, 0x0b, 0x0a, 0x09, 0x00};
static const uint8_t coin_b[] = {0xf0, 0x80, 0x50, 0x20, 0x40, 0x10, 0x30, 0x70,
                                 0xe0, 0x60, 0xd0, 0xc0, 0xb0, 0xa0, 0x90, 0x00};

static const char *const lives_names[] = {"2", "3", "5", "7"};
static const uint8_t lives_values[] = {0x03, 0x02, 0x01, 0x00};

static const char *const bonus_names[] = {"30k, 70k", "40k, 80k", "40k", "50k"};
static const uint8_t bonus_values[] = {0x18, 0x10, 0x08, 0x00};

static const char *const difficulty_names[] = {"Easy", "Normal", "Hard", "Hardest"};
static const uint8_t difficulty_values[] = {0x60, 0x40, 0x20, 0x00};

static const char *const off_on_names[] = {"OFF", "ON"};
static const uint8_t demo_values[] = {0x80, 0x00};
static const uint8_t service_values[] = {0x04, 0x00};

static const char *const sound_names[] = {"Stereo", "Mono"};
static const uint8_t sound_values[] = {0x08, 0x00};

static const ct_dip_t dips_contra[] = {
    DIP("Coin A", "Coin slot 1", CT_DIP_DSW1, 0x0f, coin_a_names, coin_a),
    DIP("Coin B", "Coin slot 2", CT_DIP_DSW1, 0xf0, coin_b_names, coin_b),
    DIP("Lives", "Lives at start", CT_DIP_DSW2, 0x03, lives_names, lives_values),
    DIP("Bonus life", "Extra lives", CT_DIP_DSW2, 0x18, bonus_names, bonus_values),
    DIP("Difficulty", "Game difficulty", CT_DIP_DSW2, 0x60, difficulty_names, difficulty_values),
    DIP("Demo sounds", "Sound in attract", CT_DIP_DSW2, 0x80, off_on_names, demo_values),
    DIP("Sound", "Stereo or mono", CT_DIP_DSW3, 0x08, sound_names, sound_values),
    DIP("Service mode", "Board test mode", CT_DIP_DSW3, 0x04, off_on_names, service_values),
};

const ct_set_info_t ct_sets[CT_SET_COUNT] = {
    [CT_SET_CONTRA] =
        {
            .title = "Contra",
            .folder = "CONTRA",
            .mameset = "contra",
            .variant_set = {"contra", "contra1", "contrae", "contraj", "contraj1", "gryzor", "gryzor1"},
            .variant_name = {"US / Asia, set 1", "US / Asia, set 2", "US / Asia, set 3", "Japan, set 1",
                             "Japan, set 2", "Europe, set 1", "Europe, set 2"},
            .nvariants = 7,
            .files = files_contra,
            .nfiles = N(files_contra),
            .region_size =
                {
                    [CT_R_MAIN] = 0x20000,
                    [CT_R_SOUND] = 0x8000,
                    [CT_R_GFX1_EVEN] = 0x40000,
                    [CT_R_GFX1_ODD] = 0x40000,
                    [CT_R_GFX2_EVEN] = 0x40000,
                    [CT_R_GFX2_ODD] = 0x40000,
                    [CT_R_PROMS] = 0x400,
                },
            /* 1 coin 1 credit in both slots; 3 lives, 30k and 70k, normal,
             * demo sounds; flip off, single controls, service off, stereo.
             * The switch MAME calls unused (SW2:3, the cabinet in Gryzor) is
             * on: upright. Bits MAME does not define read 0. */
            .dsw1 = 0xff,
            .dsw2 = 0x5a,
            .dsw3 = 0x0f,
            .dips = dips_contra,
            .ndips = N(dips_contra),
        },
};

const char *ct_variant_title(ct_set_id_t set, int variant)
{
    (void)set;
    return variant >= 5 ? "Gryzor" : "Contra";
}

void ct_dip_defaults(ct_set_id_t set, int variant, uint8_t *ports)
{
    (void)variant;
    ports[CT_DIP_DSW1] = ct_sets[set].dsw1;
    ports[CT_DIP_DSW2] = ct_sets[set].dsw2;
    ports[CT_DIP_DSW3] = ct_sets[set].dsw3;
}

int ct_dip_choice(const ct_dip_t *d, const uint8_t *ports)
{
    for (int c = 0; c < d->count; c++)
        if ((ports[d->port] & d->mask) == d->values[c])
            return c;
    return -1;
}

void ct_dip_select(const ct_dip_t *d, uint8_t *ports, int choice)
{
    ports[d->port] = (uint8_t)((ports[d->port] & ~d->mask) | d->values[choice]);
}

ct_files_t ct_variant_files(ct_set_id_t set, int v)
{
    const ct_set_info_t *s = &ct_sets[set];
    ct_files_t m = 0;
    for (int i = 0; i < s->nfiles; i++)
        if (!s->files[i].variants || (s->files[i].variants & (1u << v)))
            m |= (ct_files_t)1 << i;
    return m;
}

int ct_variant_found(ct_set_id_t set, ct_files_t found)
{
    for (int v = 0; v < ct_sets[set].nvariants; v++)
    {
        const ct_files_t need = ct_variant_files(set, v);
        if ((found & need) == need)
            return v;
    }
    return -1;
}

int ct_variant_nearest(ct_set_id_t set, ct_files_t found)
{
    int best = 0, best_missing = 1000;
    for (int v = 0; v < ct_sets[set].nvariants; v++)
    {
        const ct_files_t missing = ct_variant_files(set, v) & ~found;
        const int n = __builtin_popcountll(missing);
        if (n < best_missing)
        {
            best_missing = n;
            best = v;
        }
    }
    return best;
}
