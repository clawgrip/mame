// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 1 sound board

    Z80, 2 x YM2203C + 2 x Y3014B, one EPROM (IC12), 8 KB RAM, 82S123
    decoder PROM (IC20) and two banks of 8 DIP switches. There's no crystal:
    a plug-in module (C0101, C0102 or C0103) sits next to the 74LS107 and
    74LS74 dividers. Some games add a small sub board with an OKI M5205, a
    384 kHz resonator and a latch; its VCK is then the interrupt source.
    Cabal acknowledges it with writes to the latch area with A1 high.

    Gryzor and Double Dragon use a 6809 version (Motorola SC84014P). Its
    interrupt goes to FIRQ, and its PROMs have outputs 6 and 7 the other way
    round: Double Dragon acknowledges the M5205 interrupt with output 7,
    where the Z80 programs use output 6.

    The memory map comes from the decoder PROM. Deduced from the PROM
    contents and the sound programs: the PROM is addressed by A15, A14, A13,
    latch bit 7 and A11. A12 isn't decoded, so every 2 KB area is mirrored
    4 KB above. EPROM A15 is CPU A15, or output 7 on Cabal's board.
    Outputs, all but bit 0 and the EPROM A15 output active low:
      bit 0  EPROM A14
      bit 1  EPROM select
      bit 2  RAM select
      bit 3  strobe, acknowledges the interrupt (P0102 reads it)
      bit 4  YM2203s: writes +0/+1 #1, +2/+3 #2, +4 interrupt acknowledge;
             reads +8/+9 #1, +A/+B #2
      bit 5  sub board latch: bits 0-3 M5205 data, bit 4 M5205 reset,
             bit 7 bank
      bit 6  strobe, acknowledges the interrupt (with the latch, it's where
             the YM2203s are when the bank bit is set)
      bit 7  strobe, acknowledges the NMI (used with P0101), or EPROM A15

    The top 16 bytes of the RAM are shared with the CPU board. The sound
    programs copy the connector inputs (YM2203 #1 ports) and the DIP
    switches (SW1 on YM2203 #2 port B, SW2 on port A) there and take the
    sound commands from there.

    Known PROMs:
    PROM   ROM               RAM        YM2203  latch  games
    P0101  0000-7fff         c000-dfff  e000    -      Black Tiger, Master Boy (PROM not dumped)
    P0102  0000-3fff         c000-dfff  e000    -      Slap Fight
    105    0000-bfff banked  e000-ffff  c000    8000   Bad Lands, Legend of Hero Tonma, Power Spikes,
                                                       Shadow Warriors (PROM not dumped)
    110    0000-bfff banked  c000-dfff  e000    8000   Automat, Blood Bros., Dragon Ninja, Fighting Fantasy,
                                                       Raiden, Secret Agent, Toki
    112    0000-7fff         8000-9fff  c000    -      Twin Cobra
    112    0000-1fff, 8000-ffff banked
                             2000-3fff  4000    6000   Cabal (other contents, EPROM A15 on output 7)
    116    0000-bfff         e000-ffff  c000    8000   Last Duel
    P0115  0000-7fff, c000-ffff banked
                             8000-9fff  a000    c000   Gals Panic
    P0109  0000-3fff, 8000-ffff
                             6000-7fff  4000    0000   Gryzor (6809 version)
    P0111  4000-ffff, 4000-7fff banked
                             0000-1fff  2000    4000   Double Dragon (6809 version)

    The banked area shows one of two 16 KB EPROM areas (EPROM A14 follows
    the latch bank bit): 8000-bfff or c000-ffff, 0000-3fff or 4000-7fff with
    P0111. On Cabal's board the bank bit drives EPROM A15 instead: the
    0x8000-0xffff window shows EPROM 0x4000-0xbfff, or 0xc000-0xffff and
    0x0000-0x3fff with the bank bit set.

    TODO:
    - clocks (there's no crystal on the board)
    - interrupt source without the M5205 sub board, see gaelco_ms_mod21.cpp.
      Some cages give twice the rate of others: the sound EPROMs of the two
      Master Boy sets differ only in the interrupts per update, 4 or 2
    - Cabal's board: why its 112 PROM differs from Twin Cobra's, and whether
      jumpers or another board revision give EPROM A15 and the latch
      interrupt acknowledge
    - 6809 version: the NMI acknowledge is a guess, no known program uses
      the NMI

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod1.h"

#include "cpu/m6809/m6809.h"
#include "cpu/z80/z80.h"


// player inputs from the 18-pin connector, read through the YM2203 #1 ports
INPUT_PORTS_START( gaelco_ms_mod1 )
	PORT_START("IN0")
	PORT_BIT( 0x01, IP_ACTIVE_LOW, IPT_BUTTON1 ) PORT_PLAYER(2)
	PORT_BIT( 0x02, IP_ACTIVE_LOW, IPT_BUTTON1 ) PORT_PLAYER(1)
	PORT_BIT( 0x04, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT ) PORT_8WAY PORT_PLAYER(1)
	PORT_BIT( 0x08, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT ) PORT_8WAY PORT_PLAYER(1)
	PORT_BIT( 0x10, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN ) PORT_8WAY PORT_PLAYER(1)
	PORT_BIT( 0x20, IP_ACTIVE_LOW, IPT_JOYSTICK_UP ) PORT_8WAY PORT_PLAYER(1)
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x80, IP_ACTIVE_LOW, IPT_START1 )

	PORT_START("IN1")
	PORT_BIT( 0x01, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT ) PORT_8WAY PORT_PLAYER(2)
	PORT_BIT( 0x02, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT ) PORT_8WAY PORT_PLAYER(2)
	PORT_BIT( 0x04, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN ) PORT_8WAY PORT_PLAYER(2)
	PORT_BIT( 0x08, IP_ACTIVE_LOW, IPT_JOYSTICK_UP ) PORT_8WAY PORT_PLAYER(2)
	PORT_BIT( 0x10, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x20, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_BUTTON2 ) PORT_PLAYER(2)
	PORT_BIT( 0x80, IP_ACTIVE_LOW, IPT_BUTTON2 ) PORT_PLAYER(1)
INPUT_PORTS_END


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD1, gaelco_ms_mod1_device, "gaelco_ms_mod1", "Gaelco Modular System MOD 1 sound board")
DEFINE_DEVICE_TYPE(GAELCO_MS_MOD1_ADPCM, gaelco_ms_mod1_adpcm_device, "gaelco_ms_mod1_adpcm", "Gaelco Modular System MOD 1 sound board with M5205 sub board")
DEFINE_DEVICE_TYPE(GAELCO_MS_MOD1_6809, gaelco_ms_mod1_6809_device, "gaelco_ms_mod1_6809", "Gaelco Modular System MOD 1 sound board (6809 version)")
DEFINE_DEVICE_TYPE(GAELCO_MS_MOD1_6809_ADPCM, gaelco_ms_mod1_6809_adpcm_device, "gaelco_ms_mod1_6809_adpcm", "Gaelco Modular System MOD 1 sound board (6809 version) with M5205 sub board")


gaelco_ms_mod1_device_base::gaelco_ms_mod1_device_base(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock, int int_line, u8 int_ack, u8 nmi_ack) :
	device_t(mconfig, type, tag, owner, clock),
	device_mixer_interface(mconfig, *this),
	device_gaelco_ms_board_interface(mconfig, *this),
	m_cpu(*this, "cpu"),
	m_msm(*this, "msm"),
	m_ym(*this, "ym%u", 1U),
	m_rom(*this, DEVICE_SELF),
	m_prom(*this, "prom"),
	m_ram(*this, "ram", 0x2000, ENDIANNESS_LITTLE),
	m_view(*this, "view"),
	m_in_cb(*this, 0xff),
	m_int_line(int_line),
	m_int_ack(int_ack),
	m_nmi_ack(nmi_ack),
	m_int_period(attotime::zero),
	m_host_nmi(false),
	m_rom_a15_output(false),
	m_latch_int_ack(false)
{
}

void gaelco_ms_mod1_device_base::device_add_mconfig(machine_config &config)
{
	YM2203(config, m_ym[0], DERIVED_CLOCK(1, 1));
	m_ym[0]->port_a_read_callback().set([this] () -> u8 { return m_in_cb[0](); });
	m_ym[0]->port_b_read_callback().set([this] () -> u8 { return m_in_cb[1](); });
	m_ym[0]->add_route(ALL_OUTPUTS, *this, 0.15);

	YM2203(config, m_ym[1], DERIVED_CLOCK(1, 1));
	m_ym[1]->port_a_read_callback().set([this] () -> u8 { return m_in_cb[2](); });
	m_ym[1]->port_b_read_callback().set([this] () -> u8 { return m_in_cb[3](); });
	m_ym[1]->add_route(ALL_OUTPUTS, *this, 0.15);
}

void gaelco_ms_mod1_device_base::add_adpcm(machine_config &config)
{
	MSM5205(config, m_msm, 384_kHz_XTAL);
	m_msm->set_prescaler_selector(msm5205_device::S48_4B);
	m_msm->vck_callback().set(FUNC(gaelco_ms_mod1_device_base::int_w));
	m_msm->add_route(ALL_OUTPUTS, *this, 0.24);
}

void gaelco_ms_mod1_device_base::device_start()
{
	// with EPROM A15 on output 7, that output isn't a strobe
	u8 const strobes = m_rom_a15_output ? 0x7f : 0xff;

	// one view for each value of the bank bit, built from the PROM in 2 KB pages
	for (u32 bank = 0; bank < 2; bank++)
	{
		for (offs_t start = 0x0000; start < 0x10000; start += 0x800)
		{
			offs_t const end = start + 0x7ff;
			u8 const data = m_prom[(BIT(start, 13, 3) << 2) | (bank << 1) | BIT(start, 11)];
			u8 const sel = ~data & strobes;

			if (BIT(sel, 2))
			{
				m_view[bank].install_ram(start, end, &m_ram[start & 0x1fff]);
				continue;
			}

			if (BIT(sel, 1))
			{
				offs_t const a15 = m_rom_a15_output ? BIT(data, 7) : BIT(start, 15);
				m_view[bank].install_rom(start, end, &m_rom[((start & 0x3fff) | (BIT(data, 0) << 14) | (a15 << 15)) & (m_rom.length() - 1)]);
			}

			bool const ym = BIT(sel, 4);
			bool const latch = BIT(sel, 5);
			bool const intack = sel & m_int_ack;
			bool const nmiack = sel & m_nmi_ack;

			if (!BIT(sel, 1) && (ym || intack || nmiack))
			{
				m_view[bank].install_read_handler(start, end, read8sm_delegate(*this, [this, ym, intack, nmiack] (offs_t offset) -> u8
				{
					u8 const data = ym ? ym_r(offset) : 0xff;
					if (!machine().side_effects_disabled())
					{
						if (intack)
							int_ack();
						if (nmiack)
							nmi_ack();
					}
					return data;
				}, "decoder_r"));
			}

			if (ym || latch || intack || nmiack)
			{
				m_view[bank].install_write_handler(start, end, write8sm_delegate(*this, [this, ym, latch, intack, nmiack] (offs_t offset, u8 data)
				{
					if (ym)
						ym_w(offset, data);
					if (latch)
					{
						if (m_latch_int_ack && BIT(offset, 1))
							int_ack();
						else
							latch_w(data);
					}
					if (intack)
						int_ack();
					if (nmiack)
						nmi_ack();
				}, "decoder_w"));
			}
		}
	}

	m_int_timer = timer_alloc(FUNC(gaelco_ms_mod1_device_base::int_tick), this);
	if (m_int_period != attotime::zero)
		m_int_timer->adjust(m_int_period, 0, m_int_period);
}

void gaelco_ms_mod1_device_base::device_reset()
{
	m_view.select(0);
	m_cpu->set_input_line(m_int_line, CLEAR_LINE);
	m_cpu->set_input_line(INPUT_LINE_NMI, CLEAR_LINE);
}


void gaelco_ms_mod1_device_base::program_map(address_map &map)
{
	map(0x0000, 0xffff).view(m_view);
	m_view[0];
	m_view[1];
}


void gaelco_ms_mod1_device_base::board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	// the board takes A0-A3
	if (space.data_width() == 16)
	{
		space.install_readwrite_handler(start, end, 0x0f, 0, 0,
				read16sm_delegate(*this, FUNC(gaelco_ms_mod1_device_base::host16_r)), write16s_delegate(*this, FUNC(gaelco_ms_mod1_device_base::host16_w)));
	}
	else
	{
		space.install_readwrite_handler(start, end, 0x0f, 0, 0,
				read8sm_delegate(*this, FUNC(gaelco_ms_mod1_device_base::host_r)), write8sm_delegate(*this, FUNC(gaelco_ms_mod1_device_base::host_w)));
	}
}

u8 gaelco_ms_mod1_device_base::host_r(offs_t offset)
{
	return m_ram[0x1ff0 + offset];
}

void gaelco_ms_mod1_device_base::host_w(offs_t offset, u8 data)
{
	m_ram[0x1ff0 + offset] = data;
	if (m_host_nmi)
		m_cpu->set_input_line(INPUT_LINE_NMI, ASSERT_LINE);
}

u16 gaelco_ms_mod1_device_base::host16_r(offs_t offset)
{
	return (m_ram[0x1ff0 + (offset << 1)] << 8) | m_ram[0x1ff1 + (offset << 1)];
}

void gaelco_ms_mod1_device_base::host16_w(offs_t offset, u16 data, u16 mem_mask)
{
	if (ACCESSING_BITS_8_15)
		host_w(offset << 1, data >> 8);
	if (ACCESSING_BITS_0_7)
		host_w((offset << 1) + 1, data & 0xff);
}


u8 gaelco_ms_mod1_device_base::ym_r(offs_t offset)
{
	return m_ym[BIT(offset, 1)]->read(offset & 1);
}

void gaelco_ms_mod1_device_base::ym_w(offs_t offset, u8 data)
{
	if (BIT(offset, 2))
		int_ack();
	else
		m_ym[BIT(offset, 1)]->write(offset & 1, data);
}

void gaelco_ms_mod1_device_base::latch_w(u8 data)
{
	// the latch is on the M5205 sub board
	if (m_msm)
	{
		m_msm->data_w(data & 0x0f);
		m_msm->reset_w(BIT(data, 4));
		m_view.select(BIT(data, 7));
	}
}

void gaelco_ms_mod1_device_base::int_w(int state)
{
	if (state)
		m_cpu->set_input_line(m_int_line, ASSERT_LINE);
}

TIMER_CALLBACK_MEMBER(gaelco_ms_mod1_device_base::int_tick)
{
	int_w(1);
}

void gaelco_ms_mod1_device_base::int_ack()
{
	m_cpu->set_input_line(m_int_line, CLEAR_LINE);
}

void gaelco_ms_mod1_device_base::nmi_ack()
{
	m_cpu->set_input_line(INPUT_LINE_NMI, CLEAR_LINE);
}


// Z80 version: INT, acknowledged by PROM outputs 3 and 6, NMI by output 7

gaelco_ms_mod1_device::gaelco_ms_mod1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod1_device(mconfig, GAELCO_MS_MOD1, tag, owner, clock)
{
}

gaelco_ms_mod1_device::gaelco_ms_mod1_device(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod1_device_base(mconfig, type, tag, owner, clock, INPUT_LINE_IRQ0, 0x48, 0x80)
{
}

void gaelco_ms_mod1_device::device_add_mconfig(machine_config &config)
{
	Z80(config, m_cpu, DERIVED_CLOCK(1, 1));
	m_cpu->set_addrmap(AS_PROGRAM, &gaelco_ms_mod1_device::program_map);

	gaelco_ms_mod1_device_base::device_add_mconfig(config);
}


gaelco_ms_mod1_adpcm_device::gaelco_ms_mod1_adpcm_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod1_device(mconfig, GAELCO_MS_MOD1_ADPCM, tag, owner, clock)
{
}

void gaelco_ms_mod1_adpcm_device::device_add_mconfig(machine_config &config)
{
	gaelco_ms_mod1_device::device_add_mconfig(config);

	add_adpcm(config);
}


// 6809 version: FIRQ, acknowledged by PROM outputs 3 and 7, NMI by output 6

gaelco_ms_mod1_6809_device::gaelco_ms_mod1_6809_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod1_6809_device(mconfig, GAELCO_MS_MOD1_6809, tag, owner, clock)
{
}

gaelco_ms_mod1_6809_device::gaelco_ms_mod1_6809_device(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod1_device_base(mconfig, type, tag, owner, clock, M6809_FIRQ_LINE, 0x88, 0x40)
{
}

void gaelco_ms_mod1_6809_device::device_add_mconfig(machine_config &config)
{
	// Motorola SC84014P, the 6809E that Double Dragon's CPU sub board has as MC68B09EP; E and Q come from the
	// board's clock input, divided by 4
	MC6809E(config, m_cpu, DERIVED_CLOCK(1, 4));
	m_cpu->set_addrmap(AS_PROGRAM, &gaelco_ms_mod1_6809_device::program_map);

	gaelco_ms_mod1_device_base::device_add_mconfig(config);
}


gaelco_ms_mod1_6809_adpcm_device::gaelco_ms_mod1_6809_adpcm_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod1_6809_device(mconfig, GAELCO_MS_MOD1_6809_ADPCM, tag, owner, clock)
{
}

void gaelco_ms_mod1_6809_adpcm_device::device_add_mconfig(machine_config &config)
{
	gaelco_ms_mod1_6809_device::device_add_mconfig(config);

	add_adpcm(config);
}
