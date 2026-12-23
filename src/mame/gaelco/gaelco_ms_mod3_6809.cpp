// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 3 CPU board with the 6809 sub board

    Double Dragon (MOD 3/4) and Gryzor (MOD 3/2) plug a sub board with two
    6809Es (MC68B09EP on Double Dragon's, Motorola SC84014P on Gryzor's)
    into the MOD 3 CPU board. The sub board also holds four '157 and two
    '245 that give the bus to one CPU at a time, a PAL20X4 (P36) with the
    bank latch on pins 18-20 and the decoder PROM. The crystal of the MOD 3
    board is a 22.1184 MHz one.

    The two CPUs share the RAM, and also the interrupt: Double Dragon's first
    CPU and Gryzor's second one acknowledge it for both.

    TODO:
    - PROM input 1: CPU A11 fits Double Dragon's program and a fourth bank
      bit Gryzor's; what drives PROM pin 2 on each board is unmeasured
    - where the fourth bank bit comes from: Gryzor's program writes each
      bank number twice, in bits 0-3 and then in bits 1-4, and the PAL
      holds three bits; here it's data bit 4 of the last write
    - the E clock divisor

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod3_6809.h"

#include "cpu/m6809/m6809.h"


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD3_6809, gaelco_ms_mod3_6809_device, "gaelco_ms_mod3_6809", "Gaelco Modular System MOD 3 CPU board with 6809 sub board")


gaelco_ms_mod3_6809_device::gaelco_ms_mod3_6809_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod3_device_base(mconfig, GAELCO_MS_MOD3_6809, tag, owner, clock),
	m_cpu(*this, "cpu%u", 0U),
	m_pal(*this, "pal"),
	m_view{ { *this, "view0" }, { *this, "view1" } }
{
	set_prom_a1_bank(false);
}

void gaelco_ms_mod3_6809_device::device_add_mconfig(machine_config &config)
{
	gaelco_ms_mod3_device_base::device_add_mconfig(config);

	MC6809E(config, m_cpu[0], DERIVED_CLOCK(1, 12)); // E clock, divisor unknown
	m_cpu[0]->set_addrmap(AS_PROGRAM, &gaelco_ms_mod3_6809_device::cpu_map<0>);

	MC6809E(config, m_cpu[1], DERIVED_CLOCK(1, 12)); // E clock, divisor unknown
	m_cpu[1]->set_addrmap(AS_PROGRAM, &gaelco_ms_mod3_6809_device::cpu_map<1>);

	irq_ack().set_inputline(m_cpu[0], M6809_IRQ_LINE, CLEAR_LINE);
	irq_ack().append_inputline(m_cpu[1], M6809_IRQ_LINE, CLEAR_LINE);

	GAELCO_MS_MOD3_PAL(config, m_pal);
}

void gaelco_ms_mod3_6809_device::device_start()
{
	gaelco_ms_mod3_device_base::device_start();

	for (u32 i = 0; i < std::size(m_view); i++)
	{
		install_views(m_view[i], i != 0);
		m_view[i].select(0); // the PAL starts with its outputs low
	}
}


void gaelco_ms_mod3_6809_device::set_prom_a1_bank(bool enable)
{
	set_lines({ latch_bit(3), enable ? latch_bit(4) : addr(11), addr(12), addr(13), addr(14), addr(15), latch_bit(1), latch_bit(2), SECOND_CPU });
}

void gaelco_ms_mod3_6809_device::vblank_w(int state)
{
	if (state)
	{
		for (auto &cpu : m_cpu)
			cpu->set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	}
}

void gaelco_ms_mod3_6809_device::latch_w(u8 data)
{
	// bank bits 0-2 from PAL pins 18-20, the fourth from data bit 4
	m_pal->latch_w(data);
	u32 const view = latch_view(m_pal->outputs() | (data & 0x10));
	for (memory_view &v : m_view)
		v.select(view);
}


template <unsigned Which>
void gaelco_ms_mod3_6809_device::cpu_map(address_map &map)
{
	add_views(map, m_view[Which]);
}
