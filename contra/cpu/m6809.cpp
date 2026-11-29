// license:BSD-3-Clause
// copyright-holders:Nathan Woods
/*
 * Motorola 6809 and Hitachi HD6309, after MAME's src/devices/cpu/m6809; see
 * m6809.h. The functions below are MAME's (m6809inl.h, m6809.cpp,
 * hd6309.cpp) with the device framework taken out.
 */
#include "m6809.h"

#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wunused-label"
#endif

//**************************************************************************
//  m6809_base: life cycle
//**************************************************************************

void m6809_base::start()
{
    m_cc = 0;
    m_pc.w = 0;
    m_ppc.w = 0;
    m_s.w = 0;
    m_u.w = 0;
    m_q.q = 0;
    m_x.w = 0;
    m_y.w = 0;
    m_dp = 0;
    m_temp.w = 0;
    m_opcode = 0;
    m_reg8 = nullptr;
    m_reg16 = nullptr;
    m_reg = 0;
    m_nmi_line = false;
    m_nmi_asserted = false;
    m_firq_line = false;
    m_irq_line = false;
    m_lds_encountered = false;
    m_state = 0;
    m_cond = false;
    m_free_run = false;
    m_addressing_mode = 0;
    m_ea.w = 0;
    m_icount = 0;
}

void m6809_base::reset()
{
    m_nmi_asserted = false;
    m_lds_encountered = false;
    m_free_run = false;

    m_dp = 0x00; // reset direct page register

    m_cc |= CC_I; // IRQ disabled
    m_cc |= CC_F; // FIRQ disabled

    set_ea(VECTOR_RESET_FFFE);

    // reset sub-instruction state
    reset_state();
}

void m6809_base::set_input(int inputnum, int state)
{
    switch (inputnum)
    {
    case INPUT_LINE_NMI:
        // NMI is edge triggered
        m_nmi_asserted = m_nmi_asserted || ((state != CLEAR_LINE) && !m_nmi_line && m_lds_encountered);
        m_nmi_line = (state != CLEAR_LINE);
        break;

    case M6809_FIRQ_LINE:
        // FIRQ is line triggered
        m_firq_line = (state != CLEAR_LINE);
        break;

    case M6809_IRQ_LINE:
        // IRQ is line triggered
        m_irq_line = (state != CLEAR_LINE);
        break;
    }
}

//**************************************************************************
//  m6809_base: helpers (m6809inl.h)
//**************************************************************************

template <class T>
M6809_FORCE_INLINE T m6809_base::rotate_right(T value)
{
    bool new_carry = (value & 1) ? true : false;
    value = value >> 1;

    T high_bit = ((T)1) << (sizeof(T) * 8 - 1);
    if (m_cc & CC_C)
        value |= high_bit;
    else
        value &= ~high_bit;

    if (new_carry)
        m_cc |= CC_C;
    else
        m_cc &= ~CC_C;
    return value;
}

template <class T>
M6809_FORCE_INLINE uint32_t m6809_base::rotate_left(T value)
{
    T high_bit = ((T)1) << (sizeof(T) * 8 - 1);
    bool new_carry = (value & high_bit) ? true : false;

    uint32_t new_value = value;
    new_value <<= 1;

    if (m_cc & CC_C)
        new_value |= 1;
    else
        new_value &= ~1;

    if (new_carry)
        m_cc |= CC_C;
    else
        m_cc &= ~CC_C;
    return new_value;
}

M6809_FORCE_INLINE uint8_t m6809_base::read_operand()
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_EA:
        return read_memory(m_ea.w);
    case ADDRESSING_MODE_IMMEDIATE:
        return read_opcode_arg();
    case ADDRESSING_MODE_REGISTER_A:
        return m_q.r.a;
    case ADDRESSING_MODE_REGISTER_B:
        return m_q.r.b;
    default:
        fatalerror("Unexpected");
        return 0x00;
    }
}

M6809_FORCE_INLINE uint8_t m6809_base::read_operand(int ordinal)
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_EA:
        return read_memory(m_ea.w + ordinal);
    case ADDRESSING_MODE_IMMEDIATE:
        return read_opcode_arg();
    default:
        fatalerror("Unexpected");
        return 0x00;
    }
}

M6809_FORCE_INLINE void m6809_base::write_operand(uint8_t data)
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_IMMEDIATE: /* do nothing */
        break;
    case ADDRESSING_MODE_EA:
        write_memory(m_ea.w, data);
        break;
    case ADDRESSING_MODE_REGISTER_A:
        m_q.r.a = data;
        break;
    case ADDRESSING_MODE_REGISTER_B:
        m_q.r.b = data;
        break;
    default:
        fatalerror("Unexpected");
        break;
    }
}

M6809_FORCE_INLINE void m6809_base::write_operand(int ordinal, uint8_t data)
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_IMMEDIATE: /* do nothing */
        break;
    case ADDRESSING_MODE_EA:
        write_memory(m_ea.w + ordinal, data);
        break;
    default:
        fatalerror("Unexpected");
        break;
    }
}

M6809_FORCE_INLINE void m6809_base::daa()
{
    uint16_t t, cf = 0;
    uint8_t msn = m_q.r.a & 0xF0;
    uint8_t lsn = m_q.r.a & 0x0F;

    // compute the carry
    if (lsn > 0x09 || m_cc & CC_H)
        cf |= 0x06;
    if (msn > 0x80 && lsn > 0x09)
        cf |= 0x60;
    if (msn > 0x90 || m_cc & CC_C)
        cf |= 0x60;

    // calculate the result
    t = m_q.r.a + cf;

    m_cc &= ~CC_V;
    if (t & 0x0100) // keep carry from previous operation
        m_cc |= CC_C;

    // and put it back into A
    m_q.r.a = set_flags(CC_NZ, (uint8_t)t);
}

M6809_FORCE_INLINE void m6809_base::mul()
{
    // perform multiply
    uint16_t result = ((uint16_t)m_q.r.a) * ((uint16_t)m_q.r.b);

    // set result and Z flag
    m_q.r.d = set_flags(CC_Z, result);

    // set C flag
    if (m_q.r.d & 0x0080)
        m_cc |= CC_C;
    else
        m_cc &= ~CC_C;
}

M6809_FORCE_INLINE uint16_t &m6809_base::ireg()
{
    switch (m_opcode & 0x60)
    {
    case 0x00:
        return m_x.w;
    case 0x20:
        return m_y.w;
    case 0x40:
        return m_u.w;
    case 0x60:
        return m_s.w;
    default:
        fatalerror("Unexpected");
        return m_x.w;
    }
}

template <class T>
inline T m6809_base::set_flags(uint8_t mask, T a, T b, uint32_t r)
{
    T hi_bit = (T)(1 << (sizeof(T) * 8 - 1));

    m_cc &= ~mask;
    if (mask & CC_H)
        m_cc |= ((a ^ b ^ r) & 0x10) ? CC_H : 0;
    if (mask & CC_N)
        m_cc |= (r & hi_bit) ? CC_N : 0;
    if (mask & CC_Z)
        m_cc |= (((T)r) == 0) ? CC_Z : 0;
    if (mask & CC_V)
        m_cc |= ((a ^ b ^ r ^ (r >> 1)) & hi_bit) ? CC_V : 0;
    if (mask & CC_C)
        m_cc |= (r & (hi_bit << 1)) ? CC_C : 0;
    return (T)r;
}

template <class T>
inline T m6809_base::set_flags(uint8_t mask, T r)
{
    return set_flags(mask, (T)0, r, r);
}

M6809_FORCE_INLINE uint16_t m6809_base::get_pending_interrupt()
{
    if (m_nmi_asserted)
        return VECTOR_NMI;
    else if (!(m_cc & CC_F) && m_firq_line)
        return VECTOR_FIRQ;
    else if (!(m_cc & CC_I) && m_irq_line)
        return VECTOR_IRQ;
    else
        return 0;
}

uint16_t m6809_base::read_tfr_exg_816_register(uint8_t reg)
{
    uint16_t result;

    switch (reg & 0x0F)
    {
    case 0:
        result = m_q.r.d;
        break; // D
    case 1:
        result = m_x.w;
        break; // X
    case 2:
        result = m_y.w;
        break; // Y
    case 3:
        result = m_u.w;
        break; // U
    case 4:
        result = m_s.w;
        break; // S
    case 5:
        result = m_pc.w;
        break; // PC
    case 8:
        result = ((uint16_t)0xff00) | m_q.r.a;
        break; // A
    case 9:
        result = ((uint16_t)0xff00) | m_q.r.b;
        break; // B
    case 10:
        result = ((uint16_t)m_cc) << 8 | m_cc;
        break; // CC
    case 11:
        result = ((uint16_t)m_dp) << 8 | m_dp;
        break; // DP
    default:
        result = 0xffff;
        break;
    }
    return result;
}

uint16_t m6809_base::read_exg_168_register(uint8_t reg)
{
    uint16_t result;

    switch (reg & 0x0F)
    {
    case 0:
        result = m_q.r.d;
        break; // D
    case 1:
        result = m_x.w;
        break; // X
    case 2:
        result = m_y.w;
        break; // Y
    case 3:
        result = m_u.w;
        break; // U
    case 4:
        result = m_s.w;
        break; // S
    case 5:
        result = m_pc.w;
        break; // PC
    case 8:
        result = ((uint16_t)0xff00) | m_q.r.a;
        break; // A
    case 9:
        result = ((uint16_t)0xff00) | m_q.r.b;
        break; // B
    case 10:
        result = ((uint16_t)0xff00) | m_cc;
        break; // CC
    case 11:
        result = ((uint16_t)0xff00) | m_dp;
        break; // DP
    default:
        result = 0xffff;
        break;
    }
    return result;
}

void m6809_base::write_exgtfr_register(uint8_t reg, uint16_t value)
{
    switch (reg & 0x0F)
    {
    case 0:
        m_q.r.d = value;
        break; // D
    case 1:
        m_x.w = value;
        break; // X
    case 2:
        m_y.w = value;
        break; // Y
    case 3:
        m_u.w = value;
        break; // U
    case 4:
        m_s.w = value;
        break; // S
    case 5:
        m_pc.w = value;
        break; // PC
    case 8:
        m_q.r.a = (uint8_t)value;
        break; // A
    case 9:
        m_q.r.b = (uint8_t)value;
        break; // B
    case 10:
        m_cc = (uint8_t)value;
        break; // CC
    case 11:
        m_dp = (uint8_t)value;
        break; // DP
    }
}

//**************************************************************************
//  The MC6809
//**************************************************************************

void M6809_HOT m6809_cpu::execute_one()
{
    switch (pop_state())
    {
#include "m6809.hxx"
    }
}

void M6809_HOT m6809_cpu::run(int cycles)
{
    m_icount += cycles;
    m_spin.valid = 0;
    m_spin_floor = SPIN_NO_FLOOR;
    while (m_icount > 0)
        execute_one();
}

//**************************************************************************
//  The HD6309 (hd6309.cpp)
//**************************************************************************

void hd6309_cpu::start()
{
    super::start();
    m_v.w = 0xffff; // v is initialized to $ffff at reset
    m_md = 0x00;
    m_temp_im = 0x00;
}

void hd6309_cpu::reset()
{
    super::reset();
    m_md = 0x00;
}

M6809_FORCE_INLINE uint8_t hd6309_cpu::read_operand()
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_EA:
        return read_memory(m_ea.w);
    case ADDRESSING_MODE_IMMEDIATE:
        return read_opcode_arg();
    case ADDRESSING_MODE_REGISTER_A:
        return m_q.r.a;
    case ADDRESSING_MODE_REGISTER_B:
        return m_q.r.b;
    case ADDRESSING_MODE_REGISTER_E:
        return m_q.r.e;
    case ADDRESSING_MODE_REGISTER_F:
        return m_q.r.f;
    default:
        fatalerror("Unexpected");
        return 0x00;
    }
}

M6809_FORCE_INLINE uint8_t hd6309_cpu::read_operand(int ordinal)
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_EA:
        return read_memory(m_ea.w + ordinal);
    case ADDRESSING_MODE_IMMEDIATE:
        return read_opcode_arg();
    case ADDRESSING_MODE_REGISTER_D:
        return (ordinal & 1) ? m_q.r.b : m_q.r.a;
    case ADDRESSING_MODE_REGISTER_W:
        return (ordinal & 1) ? m_q.r.f : m_q.r.e;
    case ADDRESSING_MODE_REGISTER_X:
        return (ordinal & 1) ? m_x.b.l : m_x.b.h;
    case ADDRESSING_MODE_REGISTER_Y:
        return (ordinal & 1) ? m_y.b.l : m_y.b.h;
    case ADDRESSING_MODE_REGISTER_U:
        return (ordinal & 1) ? m_u.b.l : m_u.b.h;
    case ADDRESSING_MODE_REGISTER_S:
        return (ordinal & 1) ? m_s.b.l : m_s.b.h;
    case ADDRESSING_MODE_REGISTER_V:
        return (ordinal & 1) ? m_v.b.l : m_v.b.h;
    case ADDRESSING_MODE_REGISTER_PC:
        return (ordinal & 1) ? m_pc.b.l : m_pc.b.h;
    case ADDRESSING_MODE_ZERO:
        return 0x00;
    default:
        fatalerror("Unexpected");
        return 0x00;
    }
}

M6809_FORCE_INLINE void hd6309_cpu::write_operand(uint8_t data)
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_EA:
        write_memory(m_ea.w, data);
        break;
    case ADDRESSING_MODE_REGISTER_A:
        m_q.r.a = data;
        break;
    case ADDRESSING_MODE_REGISTER_B:
        m_q.r.b = data;
        break;
    case ADDRESSING_MODE_REGISTER_E:
        m_q.r.e = data;
        break;
    case ADDRESSING_MODE_REGISTER_F:
        m_q.r.f = data;
        break;
    case ADDRESSING_MODE_ZERO:
        break;
    default:
        fatalerror("Unexpected");
        break;
    }
}

M6809_FORCE_INLINE void hd6309_cpu::write_operand(int ordinal, uint8_t data)
{
    switch (m_addressing_mode)
    {
    case ADDRESSING_MODE_EA:
        write_memory(m_ea.w + ordinal, data);
        break;
    case ADDRESSING_MODE_REGISTER_D:
        *((ordinal & 1) ? &m_q.r.b : &m_q.r.a) = data;
        break;
    case ADDRESSING_MODE_REGISTER_W:
        *((ordinal & 1) ? &m_q.r.f : &m_q.r.e) = data;
        break;
    case ADDRESSING_MODE_REGISTER_X:
        *((ordinal & 1) ? &m_x.b.l : &m_x.b.h) = data;
        break;
    case ADDRESSING_MODE_REGISTER_Y:
        *((ordinal & 1) ? &m_y.b.l : &m_y.b.h) = data;
        break;
    case ADDRESSING_MODE_REGISTER_U:
        *((ordinal & 1) ? &m_u.b.l : &m_u.b.h) = data;
        break;
    case ADDRESSING_MODE_REGISTER_S:
        *((ordinal & 1) ? &m_s.b.l : &m_s.b.h) = data;
        break;
    case ADDRESSING_MODE_REGISTER_V:
        *((ordinal & 1) ? &m_v.b.l : &m_v.b.h) = data;
        break;
    case ADDRESSING_MODE_REGISTER_PC:
        *((ordinal & 1) ? &m_pc.b.l : &m_pc.b.h) = data;
        break;
    case ADDRESSING_MODE_ZERO:
        break;
    default:
        fatalerror("Unexpected");
        break;
    }
}

inline uint8_t &hd6309_cpu::bittest_register()
{
    switch (m_temp_im & 0xC0)
    {
    case 0x00:
        return m_cc;
    case 0x40:
        return m_q.r.a;
    case 0x80:
        return m_q.r.b;
    default:
        return m_temp.b.l;
    }
}

inline bool hd6309_cpu::bittest_source()
{
    return (m_temp.b.l & (1 << ((m_temp_im >> 3) & 0x07))) ? true : false;
}

inline bool hd6309_cpu::bittest_dest()
{
    return (bittest_register() & (1 << ((m_temp_im >> 0) & 0x07))) ? true : false;
}

inline void hd6309_cpu::bittest_set(bool result)
{
    if (result)
        bittest_register() |= (1 << ((m_temp_im >> 0) & 0x07));
    else
        bittest_register() &= ~(1 << ((m_temp_im >> 0) & 0x07));
    eat(4);
}

inline uint16_t hd6309_cpu::read_exgtfr_register(uint8_t reg)
{
    uint16_t result = 0;

    switch (reg & 0x0F)
    {
    case 0:
        result = m_q.r.d;
        break; // D
    case 1:
        result = m_x.w;
        break; // X
    case 2:
        result = m_y.w;
        break; // Y
    case 3:
        result = m_u.w;
        break; // U
    case 4:
        result = m_s.w;
        break; // S
    case 5:
        result = m_pc.w;
        break; // PC
    case 6:
        result = m_q.r.w;
        break; // W
    case 7:
        result = m_v.w;
        break; // V
    case 8:
        result = ((uint16_t)m_q.r.a) << 8 | m_q.r.a;
        break; // A
    case 9:
        result = ((uint16_t)m_q.r.b) << 8 | m_q.r.b;
        break; // B
    case 10:
        result = ((uint16_t)m_cc) << 8 | m_cc;
        break; // CC
    case 11:
        result = ((uint16_t)m_dp) << 8 | m_dp;
        break; // DP
    case 12:
        result = 0;
        break; // 0
    case 13:
        result = 0;
        break; // 0
    case 14:
        result = ((uint16_t)m_q.r.e) << 8 | m_q.r.e;
        break; // E
    case 15:
        result = ((uint16_t)m_q.r.f) << 8 | m_q.r.f;
        break; // F
    }
    return result;
}

inline void hd6309_cpu::write_exgtfr_register(uint8_t reg, uint16_t value)
{
    switch (reg & 0x0F)
    {
    case 0:
        m_q.r.d = value;
        break; // D
    case 1:
        m_x.w = value;
        break; // X
    case 2:
        m_y.w = value;
        break; // Y
    case 3:
        m_u.w = value;
        break; // U
    case 4:
        m_s.w = value;
        break; // S
    case 5:
        m_pc.w = value;
        break; // PC
    case 6:
        m_q.r.w = value;
        break; // W
    case 7:
        m_v.w = value;
        break; // V
    case 8:
        m_q.r.a = (uint8_t)(value >> 8);
        break; // A
    case 9:
        m_q.r.b = (uint8_t)(value >> 0);
        break; // B
    case 10:
        m_cc = (uint8_t)(value >> 0);
        break; // CC
    case 11:
        m_dp = (uint8_t)(value >> 8);
        break; // DP
    case 12:
        break; // 0
    case 13:
        break; // 0
    case 14:
        m_q.r.e = (uint8_t)(value >> 8);
        break; // E
    case 15:
        m_q.r.f = (uint8_t)(value >> 0);
        break; // F
    }
}

inline bool hd6309_cpu::tfr_read(uint8_t opcode, uint8_t arg, uint8_t &data)
{
    PAIR16 *reg;

    switch (arg & 0xF0)
    {
    case 0x00:
        reg = &m_q.p.d;
        break;
    case 0x10:
        reg = &m_x;
        break;
    case 0x20:
        reg = &m_y;
        break;
    case 0x30:
        reg = &m_u;
        break;
    case 0x40:
        reg = &m_s;
        break;
    default:
        return false;
    }

    data = read_memory(reg->w);

    switch (opcode & 0x03)
    {
    case 0x00:
        reg->w++;
        break; // TFM R0+,R1+
    case 0x01:
        reg->w--;
        break; // TFM R0-,R1-
    case 0x02:
        reg->w++;
        break; // TFM R0+,R1
    case 0x03:
        break; // TFM R0,R1+
    }
    return true;
}

inline bool hd6309_cpu::tfr_write(uint8_t opcode, uint8_t arg, uint8_t data)
{
    PAIR16 *reg;

    switch (arg & 0x0F)
    {
    case 0x00:
        reg = &m_q.p.d;
        break;
    case 0x01:
        reg = &m_x;
        break;
    case 0x02:
        reg = &m_y;
        break;
    case 0x03:
        reg = &m_u;
        break;
    case 0x04:
        reg = &m_s;
        break;
    default:
        return false;
    }

    write_memory(reg->w, data);

    switch (opcode & 0x03)
    {
    case 0x00:
        reg->w++;
        break; // TFM R0+,R1+
    case 0x01:
        reg->w--;
        break; // TFM R0-,R1-
    case 0x02:
        break; // TFM R0+,R1
    case 0x03:
        reg->w++;
        break; // TFM R0,R1+
    }
    return true;
}

void hd6309_cpu::register_register_op()
{
    uint8_t operand = read_opcode_arg();

    // if the 8/16 bit values are mismatched, we need to promote
    bool promote = ((operand & 0x80) ? true : false) != ((operand & 0x08) ? true : false);

    // we're using m_temp as "register 0"
    m_temp.w = 0;

    // set destination
    switch ((operand >> 0) & 0x0F)
    {
    case 0:
        set_regop16(m_q.p.d);
        break; // D
    case 1:
        set_regop16(m_x);
        break; // X
    case 2:
        set_regop16(m_y);
        break; // Y
    case 3:
        set_regop16(m_u);
        break; // U
    case 4:
        set_regop16(m_s);
        break; // S
    case 5:
        set_regop16(m_pc);
        break; // PC
    case 6:
        set_regop16(m_q.p.w);
        break; // W
    case 7:
        set_regop16(m_v);
        break; // V
    case 8:
        if (promote)
            set_regop16(m_q.p.d);
        else
            set_regop8(m_q.r.a);
        break; // A
    case 9:
        if (promote)
            set_regop16(m_q.p.d);
        else
            set_regop8(m_q.r.b);
        break; // B
    case 10:
        if (promote)
            set_regop16(m_temp);
        else
            set_regop8(m_cc);
        break; // CC
    case 11:
        if (promote)
            set_regop16(m_temp);
        else
            set_regop8(m_dp);
        break; // DP
    case 12:
        if (promote)
            set_regop16(m_temp);
        else
            set_regop8(m_temp.b.l);
        break; // 0
    case 13:
        if (promote)
            set_regop16(m_temp);
        else
            set_regop8(m_temp.b.l);
        break; // 0
    case 14:
        if (promote)
            set_regop16(m_q.p.w);
        else
            set_regop8(m_q.r.e);
        break; // E
    case 15:
        if (promote)
            set_regop16(m_q.p.w);
        else
            set_regop8(m_q.r.f);
        break; // F
    }

    // set source
    switch ((operand >> 4) & 0x0F)
    {
    case 0:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_D;
        break; // D
    case 1:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_X;
        break; // X
    case 2:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_Y;
        break; // Y
    case 3:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_U;
        break; // U
    case 4:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_S;
        break; // S
    case 5:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_PC;
        break; // PC
    case 6:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_W;
        break; // W
    case 7:
        m_addressing_mode = ADDRESSING_MODE_REGISTER_V;
        break; // V
    case 8:
        m_addressing_mode = promote ? ADDRESSING_MODE_REGISTER_D : ADDRESSING_MODE_REGISTER_A;
        break; // A
    case 9:
        m_addressing_mode = promote ? ADDRESSING_MODE_REGISTER_D : ADDRESSING_MODE_REGISTER_B;
        break; // B
    case 10:
        m_addressing_mode = promote ? ADDRESSING_MODE_ZERO : ADDRESSING_MODE_REGISTER_CC;
        break; // CC
    case 11:
        m_addressing_mode = promote ? ADDRESSING_MODE_ZERO : ADDRESSING_MODE_REGISTER_DP;
        break; // DP
    case 12:
        m_addressing_mode = ADDRESSING_MODE_ZERO;
        break; // 0
    case 13:
        m_addressing_mode = ADDRESSING_MODE_ZERO;
        break; // 0
    case 14:
        m_addressing_mode = promote ? ADDRESSING_MODE_REGISTER_W : ADDRESSING_MODE_REGISTER_E;
        break; // E
    case 15:
        m_addressing_mode = promote ? ADDRESSING_MODE_REGISTER_W : ADDRESSING_MODE_REGISTER_F;
        break; // F
    }

    // eat a single CPU cycle
    eat(1);
}

void hd6309_cpu::muld()
{
    uint32_t result;
    result = ((int16_t)m_q.r.d) * ((int16_t)m_temp.w);
    m_q.q = (set_flags<uint32_t>(CC_NZ, result));
    m_cc &= ~CC_VC;
}

bool hd6309_cpu::divq()
{
    // internal execution base cycles (excludes addressing mode fetch): 24 native, 25 emulation
    int target_cycles = hd6309_native_mode() ? 24 : 25;

    // check for divide by zero
    if (m_temp.w == 0)
    {
        if (!hd6309_native_mode())
        {
            target_cycles -= 2;
        }
        eat(target_cycles);
        return false;
    }

    uint32_t tmp1 = m_q.q;
    uint16_t tmp2 = m_temp.w;
    bool nsign = false;
    bool vsign = false;

    if ((tmp1 >> 31) & 1)
    {
        tmp1 = ~tmp1 + 1;
        m_q.q = tmp1;
        nsign = true;
        target_cycles += 1; // negative dividend: +1 cycle
    }

    if ((tmp2 >> 15) & 1)
    {
        tmp2 = ~tmp2 + 1;
        vsign = true;
        target_cycles += 1; // negative divisor: +1 cycle
    }

    uint32_t quotient = tmp1 / tmp2;
    uint16_t remainder = tmp1 % tmp2;

    m_cc &= ~(CC_N | CC_Z | CC_V | CC_C);

    if ((quotient >> 16) != 0)
    {
        // range (hard) overflow
        m_cc |= CC_V;
        if (nsign)
        {
            m_cc |= CC_N;
        }
        target_cycles -= 13; // range overflow: -13 cycles
        eat(target_cycles);
        return true;
    }

    if (nsign)
    {
        remainder = ~remainder + 1;
    }

    if (nsign != vsign)
    {
        uint32_t new_quotient = ~quotient + 1;
        if ((new_quotient & 0x8000) && !(quotient & 0x8000))
        {
            quotient = new_quotient;
        }
    }

    m_q.r.d = remainder;
    m_q.r.w = quotient & 0xffffff;

    if (m_q.r.w & 1)
    {
        m_cc |= CC_C;
    }

    // check for 2's complement (soft) overflow
    if ((((quotient >> 31) ^ (m_q.r.w >> 15)) & 1) == 0)
    {
        if (m_q.r.w == 0)
            m_cc |= CC_Z;
        if (m_q.r.w & 0x8000)
            m_cc |= CC_N;
    }
    else
    {
        m_cc |= (CC_N | CC_V);
        target_cycles -= 1; // 2's complement overflow: -1 cycle
    }

    eat(target_cycles);
    return true;
}

bool hd6309_cpu::divd()
{
    // internal execution base cycles (excludes addressing mode fetch): 24 native, 25 emulation
    int target_cycles = hd6309_native_mode() ? 24 : 25;

    // check for divide by zero
    if (m_temp.b.l == 0)
    {
        if (!hd6309_native_mode())
        {
            target_cycles -= 2; // emulation mode div-by-zero is 23 internal execution cycles
        }
        eat(target_cycles);
        return false;
    }

    uint16_t tmp1 = m_q.r.d;
    uint8_t tmp2 = m_temp.b.l;
    bool nsign = false; // dividend sign
    bool vsign = false; // divisor sign

    if ((tmp1 >> 15) & 1)
    {
        tmp1 = ~tmp1 + 1;
        m_q.r.d = tmp1;
        nsign = true;
        target_cycles += 1; // negative dividend: +1 cycle
    }

    if ((tmp2 >> 7) & 1)
    {
        tmp2 = ~tmp2 + 1;
        vsign = true;
        target_cycles += 1; // negative divisor: +1 cycle
    }

    uint16_t quotient = tmp1 / tmp2;
    uint8_t remainder = tmp1 % tmp2;

    m_cc &= ~(CC_N | CC_Z | CC_V | CC_C);

    if ((quotient >> 8) != 0)
    {
        // range (hard) overflow
        m_cc |= CC_V;
        if (nsign)
        {
            m_cc |= CC_N;
        }
        target_cycles -= 13; // range overflow: -13 cycles
        eat(target_cycles);
        return true;
    }

    if (nsign)
    {
        remainder = ~remainder + 1;
    }

    if (nsign != vsign)
    {
        uint16_t new_quotient = ~quotient + 1;
        if ((new_quotient & 0x80) && !(quotient & 0x80))
        {
            quotient = new_quotient;
        }
    }

    m_q.r.a = remainder;
    m_q.r.b = quotient & 0xff;

    if (m_q.r.b & 1)
    {
        m_cc |= CC_C;
    }

    // check for 2's complement (soft) overflow
    if ((((quotient >> 15) ^ (m_q.r.b >> 7)) & 1) == 0)
    {
        if (m_q.r.b == 0)
            m_cc |= CC_Z;
        if (m_q.r.b & 0x80)
            m_cc |= CC_N;
    }
    else
    {
        m_cc |= (CC_N | CC_V);
        target_cycles -= 1; // 2's complement overflow: -1 cycle
    }

    eat(target_cycles);
    return true;
}

void HD6309_HOT hd6309_cpu::execute_one()
{
    switch (pop_state())
    {
#include "hd6309.hxx"
    }
}

void HD6309_HOT hd6309_cpu::run(int cycles)
{
    m_icount += cycles;
    m_spin.valid = 0;
    m_spin_floor = SPIN_NO_FLOOR;
    while (m_icount > 0)
        execute_one();
}
