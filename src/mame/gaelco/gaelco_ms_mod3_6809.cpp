// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 3 CPU board with the 6809 sub board

    Double Dragon (MOD 3/4) and Gryzor (MOD 3/2) plug a sub board with two
    6809Es (MC68B09EP on Double Dragon's, Motorola SC84014P on Gryzor's)
    into the MOD 3 CPU board. The sub board also holds four '157, two '245,
    a PAL20X4 (P36) and the 512 x 8 decoder PROM, and the MOD 3 board the
    22.1184 MHz crystal, the EPROM sockets IC12-IC14 (27512 on both games)
    and 8 KB of RAM at IC15.

    The one PROM decodes both CPUs from A11-A15 (A12-A15 on Gryzor), the
    three bank bits that the PAL keeps on pins 18-20 and which CPU makes
    the access. Outputs with bit 7 set select a socket: bits 5-6 pick IC12,
    IC13, IC14 or the RAM, bits 2-4 drive A13-A15 of the EPROMs and writes
    with bit 0 low clock the PAL. The other outputs reach the boards of the
    cage, which the driver hooks up.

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
	device_t(mconfig, GAELCO_MS_MOD3_6809, tag, owner, clock),
	m_cpu(*this, "cpu%u", 0U),
	m_decoder(*this, "decoder%u", 0U),
	m_pal(*this, "pal"),
	m_rom(*this, DEVICE_SELF),
	m_ram(*this, "ram", 0x2000, ENDIANNESS_BIG),
	m_install_cb(*this)
{
}

void gaelco_ms_mod3_6809_device::device_add_mconfig(machine_config &config)
{
	MC6809E(config, m_cpu[0], DERIVED_CLOCK(1, 12)); // E clock, divisor unknown
	m_cpu[0]->set_addrmap(AS_PROGRAM, &gaelco_ms_mod3_6809_device::cpu_map<0>);

	MC6809E(config, m_cpu[1], DERIVED_CLOCK(1, 12)); // E clock, divisor unknown
	m_cpu[1]->set_addrmap(AS_PROGRAM, &gaelco_ms_mod3_6809_device::cpu_map<1>);

	for (u32 i = 0; i < m_decoder.size(); i++)
	{
		GAELCO_MS_MOD3_DECODER(config, m_decoder[i]);
		m_decoder[i]->set_select(i);
		m_decoder[i]->set_prom("prom");
		m_decoder[i]->set_latch_reset(false);
		m_decoder[i]->set_install_callback(FUNC(gaelco_ms_mod3_6809_device::install));
	}
	set_prom_a1_bank(false);

	GAELCO_MS_MOD3_PAL(config, m_pal);
}

void gaelco_ms_mod3_6809_device::device_resolve_objects()
{
	m_install_cb.resolve();
}

void gaelco_ms_mod3_6809_device::device_start()
{
	gaelco_ms_mod3_descramble(&m_rom[0], m_rom.bytes());
}


void gaelco_ms_mod3_6809_device::set_prom_a1_bank(bool enable)
{
	using decoder = gaelco_ms_mod3_decoder_device;
	std::array<u8, 9> const lines{
			decoder::latch_bit(3), enable ? decoder::latch_bit(4) : decoder::addr(11), decoder::addr(12), decoder::addr(13),
			decoder::addr(14), decoder::addr(15), decoder::latch_bit(1), decoder::latch_bit(2), decoder::SELECT };
	for (auto &dec : m_decoder)
	{
		dec.lookup()->set_lines(lines);
		dec.lookup()->set_latch_mask(enable ? 0x1e : 0x0e);
	}
}


void gaelco_ms_mod3_6809_device::irq_w(int state)
{
	m_cpu[0]->set_input_line(M6809_IRQ_LINE, state);
	m_cpu[1]->set_input_line(M6809_IRQ_LINE, state);
}

void gaelco_ms_mod3_6809_device::bank_w(u8 data)
{
	// bank bits 0-2 from PAL pins 18-20, the fourth from data bit 4
	m_pal->latch_w(data);
	u8 const latch = m_pal->outputs() | (data & 0x10);
	for (auto &dec : m_decoder)
		dec->latch_w(latch);
}


template <unsigned Which>
void gaelco_ms_mod3_6809_device::cpu_map(address_map &map)
{
	map(0x0000, 0xffff).m(m_decoder[Which], FUNC(gaelco_ms_mod3_decoder_device::map));
}

void gaelco_ms_mod3_6809_device::install(memory_view::memory_view_entry &view, offs_t start, offs_t end, bool write, u8 code, u8 latch)
{
	if (!BIT(code, 7))
	{
		m_install_cb(view, start, end, write, code, latch);
		return;
	}

	if (write && !BIT(code, 0))
	{
		view.install_write_handler(start, end, write8smo_delegate(*this, FUNC(gaelco_ms_mod3_6809_device::bank_w)));
		return;
	}

	// the RAM takes A0-A12, the EPROMs also A13-A15 from the PROM
	if (BIT(code, 5, 2) == 3)
	{
		if (write)
			view.install_writeonly(start, end, &m_ram[start & 0x1fff]);
		else
			view.install_rom(start, end, &m_ram[start & 0x1fff]);
	}
	else if (!write)
	{
		view.install_rom(start, end, &m_rom[(BIT(code, 5, 2) << 16) | (BIT(code, 2, 3) << 13) | (start & 0x1fff)]);
	}
}
