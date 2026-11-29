/*
 * Contra core internals: the machine state shared by the core's files.
 *
 * One machine runs at a time; its state is a single struct, `m`, for the main
 * CPU and the video, and `snd` (ct_sound.cpp) for the sound board, which may
 * run on another core.
 */
#ifndef CT_INTERNAL_H
#define CT_INTERNAL_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ct.h"
#include "ct_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The board's timing: 384 x 264 pixels at 6 MHz (59.19 Hz). The main CPU at
 * 3 MHz runs 192 cycles a line; the sound 6809 at 1.79 MHz 30240 a frame.
 * Lines 16..239 are the picture, vblank starts at line 240. */
#define CT_LINES 264
#define CT_MAIN_PER_LINE 192
#define CT_VBLANK_LINE 240
#define CT_FIRST_LINE 16
#define CT_SOUND_PER_FRAME 30240

/* Where things are in the main CPU's RAM (m.ram, 0000-5fff as addressed). */
#define CT_PALETTE 0x0c00 /* 128 colours, xBGR555, low byte first */
#define CT_CRAM0 0x2000   /* the first 007121's attributes */
#define CT_VRAM0 0x2400   /* and codes */
#define CT_CRAM2 0x2800   /* the score column (the first 007121's second map) */
#define CT_VRAM2 0x2c00
#define CT_SPR0 0x3000 /* the first 007121's sprite RAM, two banks of 2 KB */
#define CT_CRAM1 0x4000 /* the second 007121's */
#define CT_VRAM1 0x4400
#define CT_SPR1 0x5000

/* A 007121: its registers, its row/column scroll RAM, and the sprite list it
 * latched at the start of vblank (the chip draws sprites a frame late). */
typedef struct
{
    uint8_t ctrl[8];
    uint8_t scroll[0x40];
    uint8_t sprites[0x800];
} k007121_t;

typedef struct
{
    int set; /* ct_set_id_t, or -1 */
    int variant;
    ct_fmt_t fmt;
    int samplerate;

    /* the data, see ct_part_t */
    const uint8_t *part[CT_P_COUNT];
    uint32_t part_size[CT_P_COUNT];

    /* the main CPU's RAM, palette and video RAM as addressed: 0000-5fff (the
     * pages that are not RAM are not used) */
    uint8_t ram[0x6000];

    k007121_t k[2];
    /* the 007452 */
    uint8_t math_regs[6];
    uint16_t multiply_result, divide_quotient, divide_remainder;

    uint8_t bank;
    uint8_t dsw1, dsw2, dsw3;
    uint32_t inputs;
    uint8_t palette_dirty;
    uint8_t irq; /* the main CPU's IRQ line, from the first 007121 */
    uint32_t frame;
    int32_t frame_cycle; /* main CPU cycles of the frame done at the start of the slice being run */

    ct_event_t events[CT_MAX_EVENTS];
    int nevents;

    ct_stats_t stats;
    uint32_t fast_bytes;
} ct_t;

extern ct_t m;

/* ct.cpp: the cycle of the frame the main CPU is at now */
uint32_t ct_main_cycle_now(void);

/* ct_video.c */
void ct_video_init(void);
void ct_video_reset(void);
/* at the start of vblank: each 007121 latches its sprite list */
void ct_video_vblank(void);

/* ct_sound.cpp */
void ct_sound_start(void);

/* --- Profiling ---------------------------------------------------------------
 * In CT_FRAME_STATS builds: CPU cycles summed per part of the frame into
 * ct_prof[]: 0 the main CPU, 1 the sound board (2 included), 2 the YM2151,
 * 4 drawing (5 the tile layers and 6 the sprites included). The board
 * provides ct_cycles() and prints the sums. */
#if CT_FRAME_STATS
#define CT_NPROF 8
extern uint32_t ct_prof[CT_NPROF];
uint32_t ct_cycles(void);
#define CT_PROF_START(t) const uint32_t t = ct_cycles()
#define CT_PROF_ADD(i, t) (ct_prof[i] += ct_cycles() - (t))
#else
#define CT_PROF_START(t) ((void)0)
#define CT_PROF_ADD(i, t) ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif
