// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 3 CPU board

    A crystal, three EPROM sockets (IC12-IC14, and also IC18 and IC19 on the
    MOD 3/4), a RAM socket (IC15) and a socket for a Z80, or for the sub
    boards with a CPU and an 82S147 PROM that decodes its address space. The
    PROM takes the upper address lines, the bits of a bank latch (Ln) and,
    on the 6809 sub board, which of its two CPUs has the bus:
    P0312  Z80 sub board   A8 A9 A10 A11 A12 A13 A14 A15 L0   Slap Fight
    P0318  6809 sub board  L3 L4 A12 A13 A14 A15 L1 L2 CPU    Gryzor
    P0320  6809 sub board  L3 A11 A12 A13 A14 A15 L1 L2 CPU   Double Dragon
    P0322  Z80 sub board   L4 A11 A12 A13 A14 A15 L0 L1 L2    Black Tiger

    The outputs mean the same on all of them. Bits 5-7 select a part of the
    board:
      0, 1  EPROMs IC19 and IC18
      2     interrupt acknowledge
      3     a board on the bus, bits 2-4 being the lower bits of its code
            (see gaelco_ms_bus.cpp)
      4-6   EPROMs IC12, IC13 and IC14
      7     RAM
    Every revision has two 74LS138 (IC7 and IC8) that may decode the two
    groups of bits. Bits 2-4 are also the upper address lines of the EPROMs
    and the RAM, bit 1 is low for the boards on the bus and bit 0 where the
    writes clock the bank latch.

    The revisions differ in the lines of the memories:
             EPROM A13-A15            RAM
    MOD 3    A13 and A14 of the CPU   6264
    MOD 3/2  PROM                     6264
    MOD 3/4  PROM                     62256 (Black Tiger) or 6264 (Double
                                      Dragon), A12-A14 from the PROM
    Double Dragon's PROM always keeps the RAM line of bit 3 high, where the
    6264 has its second chip select. The Z80 sub board of the MOD 3 also
    clocks the bank latch in another way, with the writes to IC14.

    All the boards swap the data lines and address lines A0-A11 between the
    CPU and the EPROMs.

    The device takes the memories from the PROM and installs the boards on
    the bus, in a memory view with an entry for each value of the latch bits
    that reach the PROM. The region holds the EPROMs every 0x10000 bytes, in
    the order IC12, IC13, IC14, IC18 and IC19.

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod3.h"

#include <algorithm>
#include <vector>


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD3_DECODER, gaelco_ms_mod3_decoder_device, "gaelco_ms_mod3_decoder", "Gaelco Modular System MOD 3 address decoder")


gaelco_ms_mod3_device_base::gaelco_ms_mod3_device_base(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_decoder_device_base(mconfig, type, tag, owner, clock),
	m_rom(*this, DEVICE_SELF),
	m_prom(*this, "prom"),
	m_ram(*this, "ram", 0x8000, ENDIANNESS_LITTLE),
	m_board(board::MOD3),
	m_lines{ }
{
}

void gaelco_ms_mod3_device_base::device_start()
{
	gaelco_ms_decoder_device_base::device_start();

	gaelco_ms_mod3_descramble(&m_rom[0], m_rom.bytes());
}


void gaelco_ms_mod3_device_base::add_views(address_map &map, memory_view &view)
{
	map(0x0000, 0xffff).view(view);
	for (u32 i = 0; i < views(); i++)
		view[i];
}

void gaelco_ms_mod3_device_base::install_views(memory_view &view, bool second_cpu)
{
	for (u32 i = 0; i < views(); i++)
	{
		// the areas end with the 4 KB page, whose lines the boards on the bus and the MOD 3/4 RAM tell apart
		scan_areas(0x100, 0x100,
				[this, i, second_cpu] (u32 page) -> u16 { return (BIT(page, 4, 4) << 8) | prom_output(page << 8, i, second_cpu); },
				[this, &view, i] (offs_t start, offs_t end, u16 outputs) { install(view[i], start, end, outputs & 0xff); });
	}
}

u32 gaelco_ms_mod3_device_base::views() const
{
	return 1U << std::count_if(m_lines.begin(), m_lines.end(), [] (u8 line) { return line & LATCH_BIT; });
}

u32 gaelco_ms_mod3_device_base::latch_view(u8 latch) const
{
	// the latch bits that reach the PROM, in the order of its address lines
	u32 view = 0;
	u32 n = 0;
	for (u8 const line : m_lines)
	{
		if (line & LATCH_BIT)
			view |= BIT(latch, line & 0x07) << n++;
	}
	return view;
}

u8 gaelco_ms_mod3_device_base::prom_output(offs_t address, u32 view, bool second_cpu) const
{
	offs_t index = 0;
	u32 n = 0;
	for (u32 i = 0; i < m_lines.size(); i++)
	{
		bool level;
		if (m_lines[i] & LATCH_BIT)
			level = BIT(view, n++);
		else if (m_lines[i] == SECOND_CPU)
			level = second_cpu;
		else
			level = BIT(address, m_lines[i]);
		index |= offs_t(level) << i;
	}
	return m_prom[index];
}

void gaelco_ms_mod3_device_base::install(address_space_installer &space, offs_t start, offs_t end, u8 code)
{
	constexpr u8 SEL_BOARD = 3;
	constexpr u8 SEL_IC14 = 6;

	u8 const select = BIT(code, 5, 3);
	u8 const lines = BIT(code, 2, 3);
	if (select == SEL_BOARD)
	{
		install_board(space, start, end, SEL_BUS | lines, BIT(start, 12, 2));
	}
	else if (select == SEL_IRQ_ACK)
	{
		install_irq_ack(space, start, end);
	}
	else if (select == SEL_RAM)
	{
		space.install_ram(start, end, &m_ram[(m_board == board::MOD3_4) ? ((offs_t(lines) << 12) + (start & 0x0fff)) : (start & 0x1fff)]);
	}
	else
	{
		// IC19, IC18, IC12, IC13 and IC14
		constexpr offs_t SOCKETS[] = { 0x40000, 0x30000, 0, 0, 0x00000, 0x10000, 0x20000 };
		offs_t const offset = SOCKETS[select] + ((m_board == board::MOD3) ? (start & 0x7fff) : ((offs_t(lines) << 13) + (start & 0x1fff)));
		if (offset < m_rom.bytes())
			space.install_rom(start, end, &m_rom[offset]);

		if ((m_board == board::MOD3) ? (select == SEL_IC14) : !BIT(code, 0))
			space.install_write_handler(start, end, write8smo_delegate(*this, FUNC(gaelco_ms_mod3_device_base::latch_w)));
	}
}


// Z80 sub boards

gaelco_ms_mod3_decoder_device::gaelco_ms_mod3_decoder_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	gaelco_ms_mod3_device_base(mconfig, GAELCO_MS_MOD3_DECODER, tag, owner, clock),
	m_view(*this, "view")
{
}

void gaelco_ms_mod3_decoder_device::map(address_map &map)
{
	add_views(map, m_view);
}

void gaelco_ms_mod3_decoder_device::device_start()
{
	gaelco_ms_mod3_device_base::device_start();

	install_views(m_view, false);
}

void gaelco_ms_mod3_decoder_device::device_reset()
{
	gaelco_ms_mod3_device_base::device_reset();

	latch_w(0);
}

void gaelco_ms_mod3_decoder_device::latch_w(u8 data)
{
	m_view.select(latch_view(data));
}


void gaelco_ms_mod3_descramble(u8 *rom, offs_t length)
{
	for (offs_t i = 0; i < length; i++)
		rom[i] = bitswap<8>(rom[i], 5, 3, 7, 2, 0, 1, 4, 6);

	std::vector<u8> const buffer(rom, rom + length);
	for (offs_t i = 0; i < length; i++)
		rom[i] = buffer[(i & ~offs_t(0xfff)) | bitswap<12>(i, 10, 8, 6, 4, 0, 2, 7, 3, 1, 9, 11, 5)];
}
