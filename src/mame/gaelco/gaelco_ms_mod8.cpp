// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 8 graphics EPROM board

    The EPROMs of a MOD 7 tilemap board: 28 sockets in seven rows of four,
    one EPROM for each bitplane. The MOD 7 board picks the row.

                       plane 3  plane 2  plane 1  plane 0
      row 0              IC37     IC30     IC22     IC15
      row 1              IC36     IC29     IC21     IC14
      row 2              IC35     IC28     IC20     IC13
      row 3              IC34     IC27     IC19     IC12
      row 4              IC33     IC26     IC18     IC11
      row 5              IC32     IC25     IC17     IC10
      row 6              IC31     IC24     IC16     IC9

    EPROM A0-A2 take the line of an 8x8 tile and A3 up its number. The 16x16
    tiles are made of four of them: A11 is high in the lower half and A12 in
    the right one.

    The region holds the seven rows in order, with the four EPROMs of each
    one interleaved, plane 3 first.

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod8.h"

#include <bit>


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD8, gaelco_ms_mod8_device, "gaelco_ms_mod8", "Gaelco Modular System MOD 8 graphics EPROM board")


gaelco_ms_mod8_device::gaelco_ms_mod8_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD8, tag, owner, clock),
	device_gfx_interface(mconfig, *this),
	m_rom(*this, DEVICE_SELF),
	m_eprom_size(0),
	m_reversed(false)
{
}

void gaelco_ms_mod8_device::device_start()
{
	m_eprom_size = m_rom.bytes() / (7 * 4);
	assert(std::has_single_bit(m_eprom_size));

	u32 const tiles = m_rom.bytes() / 32;
	gfx_layout const tiles8x8 = {
			8, 8,
			tiles,
			4,
			{ STEP4(0, 8) },
			{ STEP8(0, 1) },
			{ STEP8(0, 32) },
			8 * 32 };
	gfx_layout const tiles16x16 = {
			16, 16,
			tiles - 0x300, // the last quarter is 0x300 tiles after the first one
			4,
			{ STEP4(0, 8) },
			{ STEP8(0, 1), STEP8(0x1000 * 32, 1) },
			{ STEP8(0, 32), STEP8(0x800 * 32, 32) },
			8 * 32 };

	u32 const colors = palette().entries() / 16;
	u32 const xormask = m_reversed ? 7 : 0;
	set_gfx(0, std::make_unique<gfx_element>(&palette(), tiles8x8, m_rom.target(), xormask, colors, 0));
	set_gfx(1, std::make_unique<gfx_element>(&palette(), tiles16x16, m_rom.target(), xormask, colors, 0));
}
