/*
 * Contra / Gryzor (Konami, 1987), the emulated board, for the Frens family of
 * RP2350 emulators.
 *
 * C and C++ with no Pico dependencies: the same sources build for the board
 * and for the host harness in hosttest/.
 *
 * The board, after MAME's konami/contra.cpp (license BSD-3-Clause; Carlos A.
 * Lozano, Phil Stroffolino) and its devices k007121.cpp (Fabio Priuli, Acho
 * A. Tang, R. Belmont) and k007452.cpp (Sean Gonsalves):
 *   - an HD6309 at 3 MHz with 128 KB of banked program ROM;
 *   - two Konami 007121 video controllers, each with two 32x32 maps of 8x8
 *     tiles and a list of sprites, from 512 KB of graphics ROM each; the
 *     first one also shows the fixed score column;
 *   - a 007452 that multiplies and divides for the CPU;
 *   - a sound board fed by a latch: a 6809 at 1.79 MHz and a YM2151, in
 *     stereo.
 * The raster is 280x224 at 59.19 Hz, turned 90 degrees on the cabinet
 * (ROT90): upright the picture is 224x280.
 *
 * Speed. One frame of the board runs per frame of the display (60 Hz), as in
 * the family's other arcade games: the game runs 1.4% faster than the
 * arcade. The sound chip is rendered at the output rate, so the music keeps
 * its pitch and tempo.
 *
 * Video. The picture is drawn in bands into the canvas of the framework
 * (ct_render), from the machine's RAM as it is, right after a frame of the
 * main CPU (ct_run_frame), which ends at the start of vblank.
 *
 * Sound. The main CPU only ever reaches the sound board through the latch
 * and its interrupt, so the sound board runs a frame after the main CPU,
 * from the frame's list of timestamped writes (ct_sound.cpp). On the board
 * that is on core1.
 */
#ifndef CT_CORE_H
#define CT_CORE_H

#include <stdint.h>

#include "flashstore_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The raster as the hardware draws it, and the upright picture. */
#define CT_RW 280
#define CT_RH 224
#define CT_W CT_RH /* upright: 224 wide */
#define CT_H CT_RW /* and 280 tall */

/* The games: one, with versions. */
typedef enum
{
    CT_SET_CONTRA = 0,
    CT_SET_COUNT
} ct_set_id_t;

/* Pixel format of the canvas: RGB555 on HSTX, RGB565 on the host. */
typedef enum
{
    CT_FMT_RGB555 = 0,
    CT_FMT_RGB444,
    CT_FMT_RGB565
} ct_fmt_t;

/* The value of settings.flags.tateMode, plus CT_ORIENT_UPRIGHT_FULL. As in
 * pico-1943 and pico-galagino: the orientations are defined on the upright
 * picture, so they mean the same monitor position for every vertical game of
 * the family. */
typedef enum
{
    /* Tate off: upright, 224x280, on a canvas `stride` pixels wide and 280
     * rows tall that the display scales to its height (HSTX), the picture
     * centred at x = (stride - 224) / 2. */
    CT_ORIENT_UPRIGHT = 0,
    CT_ORIENT_TATE_CW = 1,  /* Bottom left: for a monitor turned clockwise, 280x224 */
    CT_ORIENT_TATE_CCW = 2  /* Bottom right: the same turned 180 degrees */
} ct_orient_t;

/* Inputs, active high, as the player sees them (the upright picture). */
#define CT_IN_RIGHT 0x01 /* P1 in bits 0..6, P2 the same in bits 8..14 */
#define CT_IN_LEFT 0x02
#define CT_IN_UP 0x04
#define CT_IN_DOWN 0x08
#define CT_IN_B1 0x10 /* fire */
#define CT_IN_B2 0x20 /* jump */
#define CT_IN_B3 0x40 /* not used */
#define CT_IN_P2(b) ((uint32_t)(b) << 8)
#define CT_IN_START1 0x10000u
#define CT_IN_START2 0x20000u
#define CT_IN_COIN1 0x40000u
#define CT_IN_COIN2 0x80000u
#define CT_IN_SERVICE 0x100000u

/* --- File access, implemented by the board (FatFs) and the host (stdio) --- */

typedef void (*ct_dir_cb)(void *arg, const char *name, uint32_t size, int is_dir);

typedef struct
{
    void *ctx;
    /* Calls cb for every entry of dir; returns 0 when dir cannot be opened. */
    int (*list_dir)(void *ctx, const char *dir, ct_dir_cb cb, void *arg);
    void *(*open)(void *ctx, const char *path);
    uint32_t (*size)(void *ctx, void *file);
    /* Returns the number of bytes read, or -1. */
    int (*read_at)(void *ctx, void *file, uint32_t offset, void *buf, uint32_t len);
    void (*close)(void *ctx, void *file);
    /* The loader's scratch memory, all freed before it returns: the list of a
     * folder's files, a 4 KB read buffer and the inflate state (about 8 KB).
     * NULL for malloc and free. */
    void *(*alloc)(void *ctx, uint32_t size);
    void (*free)(void *ctx, void *p);
    /* Told of each file loaded, by its size: for a progress bar. NULL: nobody. */
    void (*loaded)(void *ctx, uint32_t size);
} ct_io_t;

/* --- The ROM sets ----------------------------------------------------------- */

/* The regions the files are loaded into. MAME loads each 007121's graphics
 * from two ROMs, a byte from each in turn (ROM_LOAD16_BYTE); here the even
 * and the odd bytes are regions of their own, put together by ct_load. */
typedef enum
{
    CT_R_MAIN = 0, /* the main CPU's ROM, 128 KB: banks 0-15 of 8 KB; 8000-ffff at 0x18000 */
    CT_R_SOUND,    /* the sound CPU's ROM, 8000-ffff */
    CT_R_GFX1_EVEN, /* the first 007121's graphics, the even bytes */
    CT_R_GFX1_ODD,
    CT_R_GFX2_EVEN, /* the second's */
    CT_R_GFX2_ODD,
    CT_R_PROMS, /* the colour lookup PROMs: sprites #0, tiles #0, sprites #1, tiles #1 */
    CT_R_COUNT
} ct_region_t;

typedef struct
{
    const char *name; /* MAME's name, for messages */
    uint32_t crc;
    uint32_t size;
    uint8_t region; /* ct_region_t */
    uint8_t skip;   /* 1: contiguous */
    uint32_t offset; /* in the region */
    /* 0: every variant of the set needs the file; else the variants (bit v)
     * whose own file it is */
    uint8_t variants;
} ct_romfile_t;

#define CT_MAX_VARIANTS 8

/* The DIP switches, as rows of a menu. */
typedef enum
{
    CT_DIP_DSW1 = 0,
    CT_DIP_DSW2,
    CT_DIP_DSW3,
    CT_DIP_PORTS
} ct_dip_port_t;

typedef struct
{
    const char *label;        /* "Lives" */
    const char *help;         /* at most 40 characters */
    uint8_t port;             /* ct_dip_port_t */
    uint8_t mask;             /* its bits in that port */
    uint8_t count;            /* its choices */
    const char *const *names; /* what each choice is shown as */
    const uint8_t *values;    /* the bits of each choice */
} ct_dip_t;

typedef struct
{
    const char *title;   /* "Contra" */
    const char *folder;  /* below /roms/arcade: "CONTRA" */
    const char *mameset; /* "contra": the zip the set is usually found in */
    /* The variants in order of preference: MAME's set names ("contraj"),
     * and what is shown for each ("Japan, set 1"). */
    const char *variant_set[CT_MAX_VARIANTS];
    const char *variant_name[CT_MAX_VARIANTS];
    uint8_t nvariants;
    const ct_romfile_t *files;
    uint8_t nfiles;
    uint32_t region_size[CT_R_COUNT];
    /* MAME's defaults of the DIP switches */
    uint8_t dsw1, dsw2, dsw3;
    /* The switches a menu offers */
    const ct_dip_t *dips;
    uint8_t ndips;
} ct_set_info_t;

extern const ct_set_info_t ct_sets[CT_SET_COUNT];

/* The title of a variant: "Contra", or "Gryzor" for the European versions. */
const char *ct_variant_title(ct_set_id_t set, int variant);

/* The ports (CT_DIP_PORTS bytes) a variant starts with: MAME's defaults. */
void ct_dip_defaults(ct_set_id_t set, int variant, uint8_t *ports);

/* The choice these ports hold for a switch, or -1 if they hold none of them. */
int ct_dip_choice(const ct_dip_t *d, const uint8_t *ports);

/* Puts a choice of a switch into the ports. */
void ct_dip_select(const ct_dip_t *d, uint8_t *ports, int choice);

/* A mask of a set's files: bit i = files[i]. */
typedef uint64_t ct_files_t;

/* The files of the set's variant v. */
ct_files_t ct_variant_files(ct_set_id_t set, int v);

/* The first variant (in order of preference) whose files are all in found, or
 * -1. */
int ct_variant_found(ct_set_id_t set, ct_files_t found);

/* The variant closest to complete: for listing the missing files. */
int ct_variant_nearest(ct_set_id_t set, ct_files_t found);

/* The mask of the set's files present in dir (and dir/<mameset>, and
 * dir/<variant set> for an unzipped merged set), from the zip directories and
 * the CRCs of loose files, without loading anything. */
ct_files_t ct_probe(ct_set_id_t set, const ct_io_t *io, const char *dir);

/* The ROM loader: loads the files in `want` from dir, each to dest(arg, i)
 * (i = its index in the set's files), which may return NULL to skip one.
 * Returns the mask of the wanted files found. */
ct_files_t ct_load_files(ct_set_id_t set, ct_files_t want, const ct_io_t *io, const char *dir,
                         uint8_t *(*dest)(void *arg, int i), void *arg);

/* --- The machine's data ---------------------------------------------------
 * What the machine runs from, built from the ROMs in memory from alloc (PSRAM
 * on the board): the programs as they are, the graphics as 4-bit pixels (two
 * a byte, the left one in the low nibble), 8x8 per tile, 32 bytes. */
typedef enum
{
    CT_P_MAIN = 0, /* the main CPU's ROM region */
    CT_P_SOUND,
    CT_P_GFX1, /* the first 007121's tiles and sprites: 16384 tiles of 8x8 */
    CT_P_GFX2, /* the second's */
    CT_P_PROMS, /* 4 x 256 */
    CT_P_COUNT
} ct_part_t;

/* Loads the set's variant v from dir into memory from alloc (about 1.2 MB,
 * plus 1 MB while loading). Fills parts[] (and their sizes) and returns the
 * mask of files found; the parts are complete only when the variant's files
 * are all in it. */
ct_files_t ct_load(ct_set_id_t set, int v, const ct_io_t *io, const char *dir, void *(*alloc)(uint32_t),
                   void (*free_fn)(void *), const uint8_t **parts, uint32_t *part_sizes);

/* --- The flash store (boards without PSRAM; pico_shared's flashstore_core.h)
 * Finds the files in `want` as ct_probe does and notes in locs where each is,
 * so that the store can stream them again without a scan of the folders.
 * Returns the mask of the wanted files found. */
ct_files_t ct_locate(ct_set_id_t set, ct_files_t want, const ct_io_t *io, const char *dir, fs_locs_t *locs);

/* Each part's size for the variant. */
void ct_part_sizes(ct_set_id_t set, int v, uint32_t *sizes);

/* A window of a part, ofs..ofs+size-1 (even), built in buf from the files
 * ct_locate found (rd reads them): the same bytes as ct_load makes. Returns 1
 * when done. */
int ct_load_window(ct_set_id_t set, int v, const fs_reader_t *rd, const fs_locs_t *locs, fs_stream_t *st, int part,
                   uint32_t ofs, uint32_t size, uint8_t *buf);

/* The store's description of a version (ct_flash.c): its parts, and how to
 * build them, from dir through io. ctx must stay while s is used. */
typedef struct
{
    ct_set_id_t set;
    int variant;
    const ct_io_t *io;
    const char *dir;
    fs_reader_t rd;
} ct_flash_ctx_t;
void ct_flash_set(fs_set_t *s, ct_flash_ctx_t *ctx, ct_set_id_t set, int v, const ct_io_t *io, const char *dir);

/* --- Life cycle ------------------------------------------------------------ */

/* Once, before anything else. */
void ct_init(ct_fmt_t fmt, int samplerate);

/* Memory the core keeps for good in SRAM (for the program ROM read most),
 * or NULL when it cannot be had. */
typedef void *(*ct_alloc_fn)(uint32_t size);

/* Starts the machine on the parts (which must stay where they are). Returns
 * 0 when the set is not valid. */
int ct_start(ct_set_id_t set, int variant, const uint8_t *const *parts, const uint32_t *part_sizes,
             ct_alloc_fn fast);

/* The running set, or -1. */
int ct_running(void);

/* Power-on reset. */
void ct_reset(void);

/* The DIP switches (CT_DIP_PORTS bytes), seen the next time the game reads
 * them. ct_start sets the defaults. */
void ct_set_dips(const uint8_t *ports);

/* --- Running ---------------------------------------------------------------
 * A frame is the main CPU's ct_run_frame, then the sound board's frame from
 * the writes it made: ct_sound_frame on the same core, or the same function
 * on another core with the events of ct_take_events. */

/* The main CPU's cycles in a frame: 264 lines of 192. */
#define CT_MAIN_PER_FRAME 50688

/* Runs a frame of the main CPU with these inputs (CT_IN_*): from the start of
 * vblank to the start of the next. */
void ct_run_frame(uint32_t inputs);

/* Something the main CPU did to the sound board, at its cycle in the frame. */
typedef struct
{
    uint32_t cycle;
    uint8_t kind; /* CT_EV_* */
    uint8_t value;
} ct_event_t;

#define CT_EV_LATCH 0 /* the sound latch written */
#define CT_EV_IRQ 1   /* the sound CPU's interrupt raised */
#define CT_MAX_EVENTS 64

/* The events of the frame just run; they stay valid until the next
 * ct_run_frame. */
int ct_take_events(const ct_event_t **events);

/* The sound board: a frame from those events, n stereo samples (left and
 * right interleaved) at the rate given to ct_init. */
void ct_sound_frame(const ct_event_t *events, int nevents, int16_t *audio, int n);

/* The sound board's own reset (with ct_reset when it runs elsewhere). */
void ct_sound_reset(void);

/* --- Video ------------------------------------------------------------------ */

/* The canvas the framework gives: 320x240 for tate, `stride` x 280 for
 * CT_ORIENT_UPRIGHT. */
#define CT_CANVAS_W 320
#define CT_CANVAS_H 240

/* Once per frame, before its bands: the sprite lists and the colours. */
void ct_render_begin(void);

/* Draws the whole picture in the orientation, top to bottom, into the canvas
 * (fb, `stride` pixels a row). after_first, when not NULL, is called once the
 * first band is drawn (the board pushes a frame's sound there). */
void ct_render(ct_orient_t orient, uint16_t *fb, int stride, void (*after_first)(void));

/* Clears what the picture leaves of the canvas in the orientation. */
void ct_render_borders(ct_orient_t orient, uint16_t *fb, int stride);

/* --- Diagnostics ------------------------------------------------------------ */

typedef struct
{
    uint32_t main_pc, sound_pc;
    uint32_t latch_writes;
    uint32_t sprites_drawn; /* last frame: 8x8 cells of both chips */
    uint32_t palette_rebuilds;
    uint32_t main_irqs;
    uint32_t sound_irqs;
    uint32_t ym_keyons; /* the YM2151's key-on writes */
} ct_stats_t;

const ct_stats_t *ct_stats(void);

/* The core's SRAM use: the bytes from `fast` at the last ct_start. */
uint32_t ct_fast_bytes(void);

#ifdef __cplusplus
}
#endif

#endif
