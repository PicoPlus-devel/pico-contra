/*
 * Contra: the main CPU, the 007452, the frame loop and the start of a set,
 * after MAME's konami/contra.cpp (license BSD-3-Clause; Carlos A. Lozano,
 * Phil Stroffolino), konami/k007121.cpp (Fabio Priuli, Acho A. Tang,
 * R. Belmont) and konami/k007452.cpp (Sean Gonsalves).
 *
 * Main CPU (HD6309E, 3 MHz):
 *   0000-0007  (w) the first 007121's registers
 *   0008-000f  the 007452: 0/1 multiply, 2-5 divide (w); results (r)
 *   0010-0016  inputs: system, P1, P2, -, DSW1, DSW2, DSW3
 *   0018       (w) coin counters
 *   001a       (w) the sound CPU's interrupt
 *   001c       (w) the sound latch
 *   001e       watchdog
 *   0020-005f  the first 007121's scroll RAM
 *   0060-0067  (w) the second 007121's registers
 *   0080-00bf  the second 007121's scroll RAM
 *   0c00-0cff  palette, 128 colours of xBGR555, low byte first
 *   1000-1fff  RAM
 *   2000-2fff  the first 007121's maps: attributes, codes, then the score
 *              column's attributes and codes, 1 KB each
 *   3000-3fff  its sprites
 *   4000-47ff  the second 007121's map: attributes, codes
 *   4800-4fff  RAM
 *   5000-5fff  its sprites
 *   6000-7fff  ROM bank (16 x 8 KB); a write to 7000 selects it
 *   8000-ffff  ROM
 *   Unmapped addresses read ff.
 * Interrupt: IRQ from the first 007121 at the start of vblank, while bit 1
 * of its register 7 is set; the CPU clears it by writing that bit 0. The
 * 007121s' NMI and FIRQ are not connected.
 *
 * Nothing the main CPU can see changes during a frame but the interrupt at
 * its start: no other CPU shares its memory, and it reads no video timing.
 * So the frame runs in one go, from the start of vblank to the next.
 */
#include "ct_internal.h"

#include "cpu/m6809.h"

ct_t m;

static hd6309_cpu maincpu;

static int main_slice_budget; /* the main CPU's icount when its slice started */

/* the main CPU's ROM region, and its fixed part (8000-ffff), copied to SRAM
 * when there is room */
static const uint8_t *main_rom;
static const uint8_t *main_fixed;

#if CT_FRAME_STATS
uint32_t ct_prof[CT_NPROF];
#endif

uint32_t CT_HOT(ct_main_cycle_now)(void)
{
    return (uint32_t)(m.frame_cycle + (main_slice_budget - maincpu.m_icount));
}

static void set_bank(uint8_t bank)
{
    m.bank = bank & 0x0f;
    const uint8_t *base = main_rom + (uint32_t)m.bank * 0x2000;
    for (int p = 0; p < 0x20; p++)
        maincpu.mem.rd[0x60 + p] = base + p * 256;
}

static void set_irq(int state)
{
    m.irq = (uint8_t)state;
    maincpu.set_input(M6809_IRQ_LINE, state ? ASSERT_LINE : CLEAR_LINE);
}

static void add_event(uint8_t kind, uint8_t value)
{
    maincpu.spin_break(); /* an event each time, even when repeated */
    if (m.nevents < CT_MAX_EVENTS)
    {
        ct_event_t *e = &m.events[m.nevents++];
        e->cycle = ct_main_cycle_now();
        e->kind = kind;
        e->value = value;
    }
}

/* ---------------------------------------------------------------------------
 * The 007121s' registers and the 007452
 * ------------------------------------------------------------------------ */

static void k007121_ctrl_w(int chip, int offset, uint8_t data)
{
    k007121_t *k = &m.k[chip];
    offset &= 7;
    if (offset == 7)
    {
        /* clear the interrupt when its enable goes from 1 to 0; only the
         * first chip's IRQ is connected */
        if (chip == 0 && ((~data & k->ctrl[7]) & 0x02))
            set_irq(0);
    }
    k->ctrl[offset] = data;
}

static uint8_t k007452_r(int offset)
{
    switch (offset & 7)
    {
    case 0:
        return (uint8_t)(m.multiply_result & 0xff);
    case 1:
        return (uint8_t)(m.multiply_result >> 8);
    case 2:
        return (uint8_t)(m.divide_remainder & 0xff);
    case 3:
        return (uint8_t)(m.divide_remainder >> 8);
    case 4:
        return (uint8_t)(m.divide_quotient & 0xff);
    case 5:
        return (uint8_t)(m.divide_quotient >> 8);
    default:
        return 0;
    }
}

static void k007452_w(int offset, uint8_t data)
{
    offset &= 7;
    if (offset < 6)
        m.math_regs[offset] = data;
    if (offset == 1)
        m.multiply_result = (uint16_t)(m.math_regs[0] * m.math_regs[1]);
    else if (offset == 5)
    {
        const uint16_t dividend = (uint16_t)((m.math_regs[4] << 8) | m.math_regs[5]);
        const uint16_t divisor = (uint16_t)((m.math_regs[2] << 8) | m.math_regs[3]);
        if (!divisor)
        {
            m.divide_quotient = 0xffff;
            m.divide_remainder = 0;
        }
        else
        {
            m.divide_quotient = (uint16_t)(dividend / divisor);
            m.divide_remainder = (uint16_t)(dividend % divisor);
        }
    }
}

/* ---------------------------------------------------------------------------
 * Main CPU memory
 * ------------------------------------------------------------------------ */

static uint8_t inputs_port(int n)
{
    const uint32_t in = m.inputs;
    switch (n)
    {
    case 0: /* SYSTEM: coins, service, starts */
        return (uint8_t)~(((in & CT_IN_COIN1) ? 0x01 : 0) | ((in & CT_IN_COIN2) ? 0x02 : 0) |
                          ((in & CT_IN_SERVICE) ? 0x04 : 0) | ((in & CT_IN_START1) ? 0x08 : 0) |
                          ((in & CT_IN_START2) ? 0x10 : 0));
    case 1: /* P1, P2: left, right, up, down, button 1, button 2 */
    case 2:
    {
        const uint32_t p = (n == 1) ? in : (in >> 8);
        return (uint8_t)~(((p & CT_IN_LEFT) ? 0x01 : 0) | ((p & CT_IN_RIGHT) ? 0x02 : 0) |
                          ((p & CT_IN_UP) ? 0x04 : 0) | ((p & CT_IN_DOWN) ? 0x08 : 0) |
                          ((p & CT_IN_B1) ? 0x10 : 0) | ((p & CT_IN_B2) ? 0x20 : 0));
    }
    case 4:
        return m.dsw1;
    case 5:
        return m.dsw2;
    case 6:
        return m.dsw3;
    }
    return 0xff;
}

static uint8_t CT_HOT(main_read)(void *ctx, uint16_t addr)
{
    (void)ctx;
    if (addr < 0x100)
    {
        if (addr >= 0x08 && addr <= 0x0f)
            return k007452_r(addr - 0x08);
        if (addr >= 0x10 && addr <= 0x16)
            return inputs_port(addr - 0x10);
        if (addr >= 0x20 && addr <= 0x5f)
            return m.k[0].scroll[addr - 0x20];
        if (addr >= 0x80 && addr <= 0xbf)
            return m.k[1].scroll[addr - 0x80];
    }
    return 0xff; /* unmapped, and the write-only registers */
}

static void CT_HOT(main_write)(void *ctx, uint16_t addr, uint8_t data)
{
    (void)ctx;
    if (addr < 0x100)
    {
        if (addr <= 0x07)
            k007121_ctrl_w(0, addr, data);
        else if (addr <= 0x0f)
            k007452_w(addr - 0x08, data);
        else if (addr == 0x1a)
        {
            add_event(CT_EV_IRQ, 0);
            m.stats.sound_irqs++;
        }
        else if (addr == 0x1c)
        {
            add_event(CT_EV_LATCH, data);
            m.stats.latch_writes++;
        }
        else if (addr >= 0x20 && addr <= 0x5f)
            m.k[0].scroll[addr - 0x20] = data;
        else if (addr >= 0x60 && addr <= 0x67)
            k007121_ctrl_w(1, addr, data);
        else if (addr >= 0x80 && addr <= 0xbf)
            m.k[1].scroll[addr - 0x80] = data;
        /* 0018 coin counters, 001e watchdog: nothing to do */
        return;
    }
    if ((addr & 0xff00) == CT_PALETTE)
    {
        m.ram[addr] = data;
        m.palette_dirty = 1;
        return;
    }
    if (addr == 0x7000)
        set_bank(data);
}

static void map_main(void)
{
    m6809_mem *mem = &maincpu.mem;
    for (int p = 0; p < 256; p++)
    {
        mem->rd[p] = NULL;
        mem->wr[p] = NULL;
    }
    /* the palette: read as RAM, written through main_write */
    mem->rd[CT_PALETTE >> 8] = m.ram + CT_PALETTE;
    /* RAM, the maps and the sprites: 1000-5fff */
    for (int p = 0x10; p < 0x60; p++)
        mem->rd[p] = mem->wr[p] = m.ram + p * 256;
    for (int p = 0x80; p < 0x100; p++)
        mem->rd[p] = main_fixed + (p - 0x80) * 256;
    mem->read = main_read;
    mem->write = main_write;
    mem->ctx = NULL;
    mem->irq_ack = NULL;
}

/* ---------------------------------------------------------------------------
 * Life cycle
 * ------------------------------------------------------------------------ */

void ct_init(ct_fmt_t fmt, int samplerate)
{
    memset(&m, 0, sizeof(m));
    m.set = -1;
    m.fmt = fmt;
    m.samplerate = samplerate;
    ct_video_init();
}

int ct_running(void)
{
    return m.set;
}

const ct_stats_t *ct_stats(void)
{
    return &m.stats;
}

uint32_t ct_fast_bytes(void)
{
    return m.fast_bytes;
}

void ct_set_dips(const uint8_t *ports)
{
    m.dsw1 = ports[CT_DIP_DSW1];
    m.dsw2 = ports[CT_DIP_DSW2];
    m.dsw3 = ports[CT_DIP_DSW3];
}

void ct_reset(void)
{
    if (m.set < 0)
        return;
    memset(m.ram, 0, sizeof(m.ram));
    memset(m.k, 0, sizeof(m.k));
    memset(m.math_regs, 0, sizeof(m.math_regs));
    m.multiply_result = m.divide_quotient = m.divide_remainder = 0;
    m.irq = 0;
    m.palette_dirty = 1;
    m.nevents = 0;
    m.frame = 0;

    map_main();
    set_bank(0);
    maincpu.start();
    maincpu.reset();
    ct_video_reset();
}

int ct_start(ct_set_id_t set, int variant, const uint8_t *const *parts, const uint32_t *part_sizes,
             ct_alloc_fn fast)
{
    if ((int)set < 0 || set >= CT_SET_COUNT)
        return 0;
    m.set = set;
    m.variant = variant;
    m.fast_bytes = 0;
    for (int p = 0; p < CT_P_COUNT; p++)
    {
        m.part[p] = parts[p];
        m.part_size[p] = part_sizes[p];
    }
    main_rom = m.part[CT_P_MAIN];
    main_fixed = main_rom + 0x18000;

    /* The main CPU's fixed ROM, read most of all, in SRAM when there is room
     * (32 KB): 8000-ffff of the CPU, 0x18000 of the region. */
    uint8_t *f = fast ? (uint8_t *)fast(0x8000) : NULL;
    if (f)
    {
        for (uint32_t i = 0; i < 0x8000; i++)
            f[i] = main_rom[0x18000 + i];
        main_fixed = f;
        m.fast_bytes += 0x8000;
    }

    uint8_t dips[CT_DIP_PORTS];
    ct_dip_defaults(set, variant, dips);
    ct_set_dips(dips);
    ct_reset();
    ct_sound_start();
    return 1;
}

/* ---------------------------------------------------------------------------
 * The frame
 * ------------------------------------------------------------------------ */

void CT_HOT(ct_run_frame)(uint32_t inputs)
{
    if (m.set < 0)
        return;
    m.inputs = inputs;
    m.nevents = 0;
    m.frame_cycle = 0;

    /* line 240, the start of vblank: each 007121 latches its sprite list,
     * and the first one interrupts the CPU when allowed */
    ct_video_vblank();
    if (m.k[0].ctrl[7] & 0x02)
    {
        set_irq(1);
        m.stats.main_irqs++;
    }

    CT_PROF_START(t0);
    main_slice_budget = maincpu.m_icount + CT_MAIN_PER_FRAME;
    maincpu.run(CT_MAIN_PER_FRAME);
    m.frame_cycle += CT_MAIN_PER_FRAME;
    CT_PROF_ADD(0, t0);
    m.frame++;
    m.stats.main_pc = maincpu.pc();
}

int ct_take_events(const ct_event_t **events)
{
    *events = m.events;
    return m.nevents;
}
