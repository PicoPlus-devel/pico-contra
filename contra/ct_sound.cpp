/*
 * Contra: the sound board, after MAME's konami/contra.cpp (license
 * BSD-3-Clause; Carlos A. Lozano, Phil Stroffolino).
 *
 * A 6809E at 1.79 MHz (3.579545 MHz / 2):
 *   0000  (r)  the latch the main CPU writes
 *   2000-2001  YM2151 (3.579545 MHz)
 *   4000  (w)  clears the CPU's IRQ
 *   6000-67ff  RAM
 *   8000-ffff  ROM
 *   IRQ when the main CPU writes 001a, until the CPU clears it. The YM2151's
 *   interrupt is not connected.
 *   Unmapped addresses read ff.
 *
 * The main CPU only ever reaches this board through the latch and the
 * interrupt, so the board runs a frame at a time after the main CPU, from
 * that frame's writes, timestamped in main CPU cycles (exact: what the sound
 * CPU sees at a given cycle is what the main CPU had done by then). It lets
 * the board run on the same core after each frame, or on core1 a frame
 * behind.
 *
 * The YM2151 is rendered up to the current cycle before each register write
 * and read. MAME routes its two outputs to the two speakers at 0.60 each
 * (the board is stereo); that peaks at 13,200 in play (measured with the
 * host harness over 90 s), so the mix is doubled (MASTER) to peak near
 * full scale, as pico-ddragon does.
 */
#include "ct_internal.h"

#include "cpu/m6809.h"
#include "ym2151.h"

#define YM_CLOCK 3579545

#define YM_GAIN_Q8 154 /* 0.60 */
#define MASTER 2

#define MAX_CHUNK 64
/* Sound CPU cycles per slice: 0.21 ms. After each slice the chip is rendered
 * up to then. Shorter slices render it in smaller pieces, which costs more. */
#define SLICE 384

typedef struct
{
    uint8_t ym_reg; /* the YM2151 register selected, for the stats */
    m6809_cpu cpu;
    uint8_t ram[0x800];
    uint8_t latch;
    ym2151_t ym;

    /* the frame being made */
    int16_t *out;        /* stereo, interleaved */
    int nout, pos;       /* samples in the frame, and made so far */
    int32_t frame_cycle; /* sound CPU cycles of the frame done by the current slice's start */
    int32_t slice_budget; /* the CPU's icount at the start of the slice */
} sound_t;

static sound_t snd;

/* The host harness's choice of what is heard (--only): bit 0 the YM2151. */
extern "C" int ct_snd_mask;
int ct_snd_mask = 1;

/* ---------------------------------------------------------------------------
 * Audio
 * ------------------------------------------------------------------------ */

static inline int16_t CT_HOT(clamp16)(int32_t v)
{
    if (v > 32767)
        return 32767;
    if (v < -32768)
        return -32768;
    return (int16_t)v;
}

/* Renders the chip up to sample `upto` of the frame. */
static void CT_HOT(render_upto)(int upto)
{
    if (upto > snd.nout)
        upto = snd.nout;
    while (snd.pos < upto)
    {
        int n = upto - snd.pos;
        if (n > MAX_CHUNK)
            n = MAX_CHUNK;
        int32_t l[MAX_CHUNK], r[MAX_CHUNK];
        for (int i = 0; i < n; i++)
            l[i] = r[i] = 0;
        CT_PROF_START(t0);
        ym2151_render(&snd.ym, l, r, n);
        CT_PROF_ADD(2, t0);
        const int g = (ct_snd_mask & 1) ? YM_GAIN_Q8 * MASTER : 0;
        int16_t *out = snd.out + 2 * snd.pos;
        for (int i = 0; i < n; i++)
        {
            out[2 * i] = clamp16(l[i] * g >> 8);
            out[2 * i + 1] = clamp16(r[i] * g >> 8);
        }
        snd.pos += n;
    }
}

/* The sample of the frame the sound CPU is at now. */
static inline int CT_HOT(sample_now)(void)
{
    int32_t cycle = snd.frame_cycle + (snd.slice_budget - snd.cpu.m_icount);
    if (cycle < 0)
        cycle = 0;
    /* 30240 * 735 fits in 32 bits: no 64-bit division (in flash) */
    return (int)(((uint32_t)cycle * (uint32_t)snd.nout) / (uint32_t)CT_SOUND_PER_FRAME);
}

/* The status changes with time: the program's main loop polls it for the
 * flag of timer B (8067: LDA 2001, ANDA #2, BEQ 8067). It is skipped like any
 * polling loop (m6809.h, spin_check), but only up to the cycle before the
 * status would change: the first cycle at which sample_now() reaches the
 * sample after the next timer overflow (ym2151_status_horizon). Reads before
 * it see the status as it is now; reads from it on are made by the CPU. */
static void CT_HOT(status_floor)(void)
{
    const int n = ym2151_status_horizon(&snd.ym);
    if (n < 0)
        return;
    const uint32_t change = (uint32_t)(snd.pos + n); /* sample_now() at which it shows */
    if (change > (uint32_t)snd.nout)
        return; /* not in this frame: its end bounds the slice anyway */
    /* the first cycle whose sample_now() is `change`: ceil(change * per_frame / nout) */
    const int32_t cycle = (int32_t)((change * (uint32_t)CT_SOUND_PER_FRAME + (uint32_t)snd.nout - 1) /
                                    (uint32_t)snd.nout);
    /* the CPU may be taken up to cycle - 1, which is icount: */
    snd.cpu.spin_floor(snd.slice_budget + snd.frame_cycle - (cycle - 1));
}

/* ---------------------------------------------------------------------------
 * The 6809's memory
 * ------------------------------------------------------------------------ */

static uint8_t CT_HOT(sound_read)(void *ctx, uint16_t addr)
{
    (void)ctx;
    if (addr == 0x0000)
        return snd.latch;
    if (addr == 0x2001)
    {
        render_upto(sample_now());
        status_floor();
        return ym2151_read(&snd.ym, 1);
    }
    if (addr == 0x2000)
        return ym2151_read(&snd.ym, 0);
    return 0xff;
}

static void CT_HOT(sound_write)(void *ctx, uint16_t addr, uint8_t data)
{
    (void)ctx;
    snd.cpu.spin_break(); /* the chip's registers: not repeated stores */
    if (addr == 0x2000 || addr == 0x2001)
    {
        render_upto(sample_now());
        if (!(addr & 1))
            snd.ym_reg = data;
        else if (snd.ym_reg == 0x08 && (data & 0x78))
            m.stats.ym_keyons++;
        ym2151_write(&snd.ym, addr & 1, data);
    }
    else if (addr == 0x4000)
        snd.cpu.set_input(M6809_IRQ_LINE, CLEAR_LINE);
}

/* ---------------------------------------------------------------------------
 * Life cycle
 * ------------------------------------------------------------------------ */

void ct_sound_start(void)
{
    ym2151_init(&snd.ym, YM_CLOCK, (uint32_t)m.samplerate);
    ct_sound_reset();
}

void ct_sound_reset(void)
{
    memset(snd.ram, 0, sizeof(snd.ram));
    snd.latch = 0;
    ym2151_reset(&snd.ym);
    m6809_mem *mem = &snd.cpu.mem;
    for (int p = 0; p < 256; p++)
    {
        mem->rd[p] = NULL;
        mem->wr[p] = NULL;
    }
    for (int p = 0; p < 8; p++)
        mem->rd[0x60 + p] = mem->wr[0x60 + p] = snd.ram + p * 256;
    for (int p = 0x80; p < 0x100; p++)
        mem->rd[p] = m.part[CT_P_SOUND] + (p - 0x80) * 256;
    mem->read = sound_read;
    mem->write = sound_write;
    mem->ctx = NULL;
    mem->irq_ack = NULL;
    snd.cpu.start();
    snd.cpu.reset();
    snd.cpu.set_input(M6809_IRQ_LINE, CLEAR_LINE);
}

/* ---------------------------------------------------------------------------
 * A frame
 * ------------------------------------------------------------------------ */

/* Runs the sound CPU for `cycles`, a slice at a time; after each slice the
 * chip is brought up to then. */
static void CT_HOT(run_sound)(int cycles)
{
    while (cycles > 0)
    {
        const int n = cycles < SLICE ? cycles : SLICE;
        snd.slice_budget = snd.cpu.m_icount + n;
        snd.cpu.run(n);
        snd.frame_cycle += n;
        cycles -= n;
        snd.slice_budget = snd.cpu.m_icount;
        render_upto(sample_now());
    }
}

/* A main CPU cycle of the frame as a sound CPU cycle. */
static inline int32_t CT_HOT(sound_cycle)(uint32_t main_cycle)
{
    return (int32_t)(((main_cycle >> 2) * (uint32_t)CT_SOUND_PER_FRAME) / (CT_MAIN_PER_FRAME / 4));
}

void CT_HOT(ct_sound_frame)(const ct_event_t *events, int nevents, int16_t *audio, int n)
{
    for (int i = 0; i < 2 * n; i++)
        audio[i] = 0;
    if (m.set < 0)
        return;
    snd.out = audio;
    snd.nout = n;
    snd.pos = 0;
    snd.frame_cycle = 0;
    snd.slice_budget = snd.cpu.m_icount;

    CT_PROF_START(t0);
    int ev = 0;
    int32_t t = 0;
    while (t < CT_SOUND_PER_FRAME)
    {
        int32_t until = CT_SOUND_PER_FRAME;
        if (ev < nevents && sound_cycle(events[ev].cycle) < until)
            until = sound_cycle(events[ev].cycle);
        run_sound(until - t);
        t = until;
        while (ev < nevents && sound_cycle(events[ev].cycle) <= t)
        {
            const ct_event_t *e = &events[ev++];
            if (e->kind == CT_EV_LATCH)
                snd.latch = e->value;
            else if (e->kind == CT_EV_IRQ)
                snd.cpu.set_input(M6809_IRQ_LINE, ASSERT_LINE);
        }
    }
    render_upto(n);
    CT_PROF_ADD(1, t0); /* the whole board, the chip (2) included */
    m.stats.sound_pc = snd.cpu.pc();
}
