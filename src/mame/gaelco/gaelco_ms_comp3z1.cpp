// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System CPU board with the COMP 3Z-1 sub board

    The COMP 3Z-1 (Euro League) puts two Z80s (Z0840008PSC) in the 68000
    socket of a CPU board. It has a 16 MHz crystal, five 74LS157 that give
    the bus to one CPU at a time and, for each CPU, two EPROMs, a 6264, a
    74LS378 that keeps the bank of the second EPROM and a GAL16V8 that
    decodes the address space: 3138 (IC22) and 3238 (IC24).

    The GALs take A8-A14 on pins 3-9, A15 on pin 11 and /MREQ on pin 2.
    Pin 13 is low for the parts of the sub board, which pins 12 and 19 tell
    apart:
      0 0  first EPROM (IC17, IC19)
      1 0  RAM
      0 1  second EPROM (IC15, IC16), a 2 KB bank
      1 1  bank latch
    With pin 13 high and pin 12 low the CPU accesses a board on the bus,
    with the lower bits of its code on pins 17-15 (see gaelco_ms_bus.cpp).
    With both high it accesses the 6264 of the CPU board below, which the
    two CPUs share, if it waits for the bus: pin 14 is low until pin 1 gives
    it the bus and pin 18 ends the cycle, both active high.

    The region holds the EPROMs every 0x10000 bytes, in the order IC17,
    IC15, IC19 and IC16.

    TODO:
    - the clock divisor of the CPUs

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_comp3z1.h"

#include "gaelco_ms_gal.h"

#include "cpu/z80/z80.h"


namespace {

// the parts of the CPU board, the first four in the order of GAL pins 19 and 12
enum : u8 { SEL_EPROM, SEL_LOCAL_RAM, SEL_BANK, SEL_BANK_LATCH, SEL_SHARED_RAM, SEL_NOTHING };

} // anonymous namespace


DEFINE_DEVICE_TYPE(GAELCO_MS_COMP3Z1, gaelco_ms_comp3z1_device, "gaelco_ms_comp3z1", "Gaelco Modular System CPU board with COMP 3Z-1 sub board")


gaelco_ms_comp3z1_device::gaelco_ms_comp3z1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_decoder_device_base(mconfig, GAELCO_MS_COMP3Z1, tag, owner, clock),
	m_cpu(*this, "cpu%u", 0U),
	m_rom(*this, DEVICE_SELF),
	m_gal(*this, "gal%u", 0U),
	m_ram(*this, "ram%u", 0U, 0x2000U, ENDIANNESS_LITTLE),
	m_shared_ram(*this, "shared_ram", 0x2000, ENDIANNESS_LITTLE),
	m_bank(*this, "bank%u", 0U)
{
}

void gaelco_ms_comp3z1_device::device_add_mconfig(machine_config &config)
{
	gaelco_ms_decoder_device_base::device_add_mconfig(config);

	for (auto &cpu : m_cpu)
		Z80(config, cpu, DERIVED_CLOCK(1, 2)); // divisor unknown
}

void gaelco_ms_comp3z1_device::device_start()
{
	gaelco_ms_decoder_device_base::device_start();

	for (u32 which = 0; which < m_cpu.size(); which++)
	{
		m_bank[which]->configure_entries(0, 0x20, &m_rom[(which * 0x20000) + 0x10000], 0x800);

		gaelco_ms_gal const gal(gaelco_ms_gal::type::GAL16V8_COMPLEX, m_gal[which].target(), m_gal[which].bytes(),
				(make_bitmask<u32>(6) << 12) | (1U << 19), tag());
		// the areas end with the 4 KB page, whose lines the boards on the bus tell apart
		scan_areas(0x100, 0x100,
				[&gal] (u32 page) -> u16
				{
					// /MREQ low and the cycle on the bus finished, with the bus and without it
					u32 const inputs = (BIT(page, 0, 7) << 3) | (BIT(page, 7) << 11) | (1U << 18);
					u32 const pins = gal.pins(inputs | (1U << 1));
					u8 select;
					if (!BIT(pins, 13))
						select = bitswap<2>(pins, 19, 12);
					else if (!BIT(pins, 12))
						select = SEL_BUS | bitswap<3>(pins, 15, 16, 17);
					else
						select = BIT(gal.pins(inputs), 14) ? SEL_NOTHING : SEL_SHARED_RAM;
					return (BIT(page, 4, 4) << 8) | select;
				},
				[this, which] (offs_t start, offs_t end, u16 outputs) { install(which, start, end, outputs & 0xff); });
	}
}


void gaelco_ms_comp3z1_device::install(u32 which, offs_t start, offs_t end, u8 select)
{
	address_space &space = m_cpu[which]->space(AS_PROGRAM);
	switch (select)
	{
	case SEL_EPROM:
		space.install_rom(start, end, &m_rom[(which * 0x20000) + start]);
		break;

	case SEL_LOCAL_RAM:
		space.install_ram(start, end, &m_ram[which][start & 0x1fff]);
		break;

	case SEL_BANK:
		space.install_read_bank(start, end, m_bank[which]);
		break;

	case SEL_BANK_LATCH:
		space.install_write_handler(start, end, write8smo_delegate(*this, [this, which] (u8 data) { m_bank[which]->set_entry(data >> 3); }, "bank_w"));
		break;

	case SEL_SHARED_RAM:
		space.install_ram(start, end, &m_shared_ram[start & 0x1fff]);
		break;

	case SEL_NOTHING:
		break;

	default:
		install_board(space, start, end, select, BIT(start, 12, 2));
		break;
	}
}


void gaelco_ms_comp3z1_device::irq_w(int state)
{
	for (auto &cpu : m_cpu)
		cpu->set_input_line(INPUT_LINE_IRQ0, state);
}
