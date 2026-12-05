// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 6/1 address decoder

    The 68000 CPU board (MOD 6/1, MOD-6M) decodes the whole address space in
    4 KB pages with a GAL16V8 (IC7, labelled 6 and the game code): pins 2-9
    take A22-A15, pin 11 A14, pin 13 A13 and pin 14 A12, and pin 1 A23 or,
    on Twin Cobra's board, FC0 (high for data accesses). Pins 15-18 give a
    select code (pin 15 is bit 0), pins 12 and 19 two upper address lines
    (bits 0 and 1).

    With pin 18 low the code selects a part of the CPU board:
      2  interrupt acknowledge, any access clears the request
      4  EPROMs IC26 and IC25
      5  EPROMs IC17 and IC8
      6  EPROMs IC20 and IC11
      7  RAM IC23 and IC14 (two 62256)
    and the other codes nothing. The CPU drives A1-A15 of the EPROMs and
    A1-A13 of the RAM, the upper lines take the place of the next two
    address lines, and the lines above A17 go straight to the EPROMs (New
    Quiz's 27C020s). Some decoders give the same part of the RAM to two
    areas. Each decoder fits the EPROMs of its board: Cabal's keeps pin 12
    high for its 27C256s, Blood Bros.'s takes IC17/IC8 and IC20/IC11 for one
    256 KB area, pin 19 choosing the pair, and Twin Cobra's gives opcode
    fetches and data reads different halves of IC17/IC8. Iron Balls'
    development board (MOD 6-ESP) has the same decoder, with RAM sockets on
    code 6.

    With pin 18 high the code selects a board on the bus: 8 the palette
    (MOD 21/1, or MOD 9/2 in the SYSTEM 2 cages), 9 the sprites (MOD 51) and
    15 the sound board (MOD 1 or MOD 9/2) in every game, the other codes the
    tile boards. The upper lines seem to be the A12 and A13 the boards see:
    Shadow Warriors' decoder takes the tile maps of two layers from pages
    that differ only in pin 12. Pages that no board uses give code 3 on some
    decoders and code 15 on others, where the MOD 1 board then answers. The
    decoders of Big Karnak, Splash, Iron Balls and Xor World give them code
    12 with pin 12 high, the second half of the MOD 7 board's area 1.

    The device installs the parts of the CPU board and leaves the codes of
    the boards on the bus to the driver.

    TODO:
    - what the boards on the bus decode of the address lines they get

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod61.h"

#include "gaelco_ms_gal.h"

#include <algorithm>
#include <bit>


namespace {

constexpr u8 SEL_IRQ_ACK = 0x2;
constexpr u8 SEL_RAM = 0x7;
constexpr u8 SEL_BUS = 0x8; // pin 18 high

} // anonymous namespace


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD61_DECODER, gaelco_ms_mod61_decoder_device, "gaelco_ms_mod61_decoder", "Gaelco Modular System MOD 6/1 address decoder")


gaelco_ms_mod61_decoder_device::gaelco_ms_mod61_decoder_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD61_DECODER, tag, owner, clock),
	m_space(*this, finder_base::DUMMY_TAG, -1, 16),
	m_opcodes(*this, finder_base::DUMMY_TAG, -1, 16),
	m_rom(*this, finder_base::DUMMY_TAG),
	m_gal(*this, DEVICE_SELF),
	m_ram(*this, "ram", 0x10000, ENDIANNESS_BIG),
	m_install_cb(*this),
	m_irq_ack_cb(*this),
	m_eproms{ }
{
}

void gaelco_ms_mod61_decoder_device::set_eproms(u8 select, offs_t offset, offs_t length)
{
	assert((select < SEL_BUS) && (select != SEL_IRQ_ACK) && (select != SEL_RAM));
	assert(std::has_single_bit(length));
	m_eproms[select] = { offset, length };
}

void gaelco_ms_mod61_decoder_device::device_start()
{
	m_install_cb.resolve();

	for (eproms const &e : m_eproms)
	{
		if (e.length && ((e.offset + e.length) > m_rom.bytes()))
			throw emu_fatalerror("%s: EPROMs at %x-%x are outside the ROM region\n", tag(), e.offset, e.offset + e.length - 1);
	}

	if (m_opcodes)
	{
		// FC0 on pin 1: high for data accesses
		build(*m_space, 1);
		build(*m_opcodes, 0);
	}
	else
	{
		build(*m_space, -1);
	}
}


// pin1: the level of pin 1, or A23 if negative
void gaelco_ms_mod61_decoder_device::build(address_space &space, int pin1)
{
	// pins 12 and 15-19 are outputs, pins 13 and 14 inputs
	gaelco_ms_gal const gal(gaelco_ms_gal::type::GAL16V8_COMPLEX, m_gal.target(), m_gal.bytes(), (1U << 12) | (make_bitmask<u32>(5) << 15), tag());
	auto const outputs = [&gal, pin1] (offs_t page) -> u8
	{
		u32 const level1 = (pin1 < 0) ? BIT(page, 11) : pin1;
		u32 const inputs = (level1 << 1) | (bitswap<8>(page, 3, 4, 5, 6, 7, 8, 9, 10) << 2) | (BIT(page, 2) << 11) | (BIT(page, 1) << 13) |
				(BIT(page, 0) << 14);
		u32 const pins = gal.pins(inputs);
		return (BIT(pins, 15, 4) << 2) | (BIT(pins, 19) << 1) | BIT(pins, 12);
	};

	// runs of pages with the same outputs
	offs_t start = 0;
	u8 code = outputs(0);
	for (offs_t page = 1; page <= 0x1000; page++)
	{
		u8 const next = (page < 0x1000) ? outputs(page) : code;
		if ((page == 0x1000) || (next != code))
		{
			install(space, start << 12, (page << 12) - 1, code >> 2, code & 3);
			start = page;
			code = next;
		}
	}
}


void gaelco_ms_mod61_decoder_device::install(address_space &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	if (select == SEL_IRQ_ACK)
	{
		space.install_read_handler(start, end, read16smo_delegate(*this, FUNC(gaelco_ms_mod61_decoder_device::irq_ack_r)));
		space.install_write_handler(start, end, write16smo_delegate(*this, FUNC(gaelco_ms_mod61_decoder_device::irq_ack_w)));
	}
	else if (select == SEL_RAM)
	{
		for (offs_t area = start; area <= end; area = (area | 0x3fff) + 1)
			space.install_ram(area, std::min<offs_t>(end, area | 0x3fff), &m_ram[((offs_t(lines) << 14) | (area & 0x3fff)) >> 1]);
	}
	else if ((select < SEL_BUS) && m_eproms[select].length)
	{
		eproms const &e = m_eproms[select];
		offs_t const mirror = std::min<offs_t>(e.length, 0x10000) - 1;
		for (offs_t area = start; area <= end; area = (area | mirror) + 1)
		{
			offs_t const offset = ((area & ~offs_t(0x30000)) | (offs_t(lines) << 16)) & (e.length - 1);
			space.install_rom(area, std::min<offs_t>(end, area | mirror), &m_rom[(e.offset + offset) >> 1]);
		}
	}
	else
	{
		m_install_cb(space, start, end, select, lines);
	}
}


u16 gaelco_ms_mod61_decoder_device::irq_ack_r()
{
	if (!machine().side_effects_disabled())
	{
		m_irq_ack_cb(1);
		m_irq_ack_cb(0);
	}
	return u16(m_space->unmap());
}

void gaelco_ms_mod61_decoder_device::irq_ack_w(u16 data)
{
	m_irq_ack_cb(1);
	m_irq_ack_cb(0);
}
