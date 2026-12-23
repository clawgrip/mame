// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System COMP MOD-A board

    The frame buffer board of Gals Panic: RAM for its two bitmap layers, the
    palette, four GALs and a 24 MHz crystal. The crystal divided by 4 clocks
    counters that a GAL20V8 (IC8, labelled a-247) decodes into the blanking
    and the composite sync, 256 x 240 visible pixels, 16 lines more than the
    original game shows, and a GAL16V8 (IC47, labelled a-147) gives the
    palette banks of the sprite and tile boards. Both are the same as on the
    MOD 9/2 board but for their contents, see gaelco_ms_video.cpp.

    The front layer has 2048 colours and shows the back one through those
    with bit 0 of their palette entry set. The back layer has 15-bit RGB
    pixels. The CPU board selects the front buffer with codes 10 and 12, the
    back one with 13 and 14, and gives the board its A12 and A13.

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_moda.h"


DEFINE_DEVICE_TYPE(GAELCO_MS_MODA, gaelco_ms_moda_device, "gaelco_ms_moda", "Gaelco Modular System COMP MOD-A board")


gaelco_ms_moda_device::gaelco_ms_moda_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MODA, tag, owner, clock),
	device_palette_interface(mconfig, *this),
	device_gaelco_ms_video_interface(mconfig, *this, 0),
	device_gaelco_ms_board_interface(mconfig, *this),
	m_screen(*this, finder_base::DUMMY_TAG),
	m_timing(*this, "timing"),
	m_encoder(*this, "encoder"),
	m_front(*this, "front", 0x20000, ENDIANNESS_BIG),
	m_back(*this, "back", 0x20000, ENDIANNESS_BIG),
	m_palette_ram{ }
{
}

void gaelco_ms_moda_device::device_start()
{
	set_timing_from_gal(*m_screen, clock() / 4, m_timing.target(), m_timing.bytes());
	set_palette_banks_from_gal(m_encoder.target(), m_encoder.bytes(), 0x05);

	// the colours of the back layer
	for (u32 i = 0; i < 0x8000; i++)
		set_pen_color(PALETTE_SIZE + i, pal5bit(i >> 5), pal5bit(i >> 10), pal5bit(i));

	save_item(NAME(m_palette_ram));
}

u32 gaelco_ms_moda_device::palette_entries() const noexcept
{
	return PALETTE_SIZE + 0x8000;
}


void gaelco_ms_moda_device::board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	offs_t const address = (lines << 12) + (start & 0xcfff);
	switch (select)
	{
	case 0x8:
		space.install_readwrite_handler(start, start + 0xfff,
				read16sm_delegate(*this, FUNC(gaelco_ms_moda_device::palette_r)), write16s_delegate(*this, FUNC(gaelco_ms_moda_device::palette_w)));
		break;

	case 0xa:
	case 0xc:
		space.install_ram(start, end, &m_front[((BIT(select, 2) << 16) + address) >> 1]);
		break;

	case 0xd:
	case 0xe:
		space.install_ram(start, end, &m_back[((BIT(select, 1) << 16) + address) >> 1]);
		break;
	}
}

u16 gaelco_ms_moda_device::palette_r(offs_t offset)
{
	return m_palette_ram[offset];
}

void gaelco_ms_moda_device::palette_w(offs_t offset, u16 data, u16 mem_mask)
{
	// green in bits 11-15, red in bits 6-10 and blue in bits 1-5
	COMBINE_DATA(&m_palette_ram[offset]);
	data = m_palette_ram[offset];
	set_pen_color(offset, pal5bit(data >> 6), pal5bit(data >> 11), pal5bit(data >> 1));
}


void gaelco_ms_moda_device::draw(bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	for (int y = cliprect.top(); y <= cliprect.bottom(); y++)
	{
		u16 const *const front = &m_front[y << 8];
		u16 const *const back = &m_back[y << 8];
		u16 *const dest = &bitmap.pix(y);
		for (int x = cliprect.left(); x <= cliprect.right(); x++)
		{
			u16 const pen = front[x] & (PALETTE_SIZE - 1);
			dest[x] = BIT(m_palette_ram[pen], 0) ? (PALETTE_SIZE + (back[(x + 1) & 0xff] >> 1)) : pen;
		}
	}
}
