// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 4 tilemap board

    One scrolling tile layer per board: an 8K x 8 SRAM, up to four EPROMs
    (IC17, IC16, IC15 and IC14), one per bitplane and each shifted out by its
    own 74LS299, a PAL16R8 (P0403 and others) and counters. A long thin sub
    board, different for each game, connects one edge to the cage. The board
    has no jumpers, and boards with different palettes carry the same PAL
    (the three of Secret Agent), so it must be that sub board that takes each
    one to its palette line (see gaelco_ms_video.cpp).

    Tile map entries are 16 bits: usually bits 0-11 tile and bits 12-15
    colour, but some games split them differently. 8-bit hosts see the low
    byte (tile code) and the high byte (attribute) one after the other or in
    two areas, as the edge sub board takes A0, A10 or A11 to select them.

    Boards with four EPROMs draw 4bpp tiles in 16 colours, boards with three
    (Twin Cobra's text layer, IC14 empty) 3bpp tiles in 32 colours and boards
    with two 2bpp tiles in 64 colours.

    The tiles are 8x8 or 16x16. 8x8 tiles take the tile row from EPROM A0-A2
    and the tile number from A3 up. 16x16 tiles are made of four 8x8 tiles:
    the lower half comes from A11 and the right half from A12 (A9 and A10 on
    the background boards of Black Tiger, Cabal, Dragon Ninja and Last Duel),
    and the tile number from the other lines from A3 up.

    Black Tiger's background board has an 82S123 added at IC13 (a 74LS273 on
    the other boards) that picks, for each colour, the pens drawn in front
    of the sprites. Its address lines are colour bit 3, pen bits 2 and 3,
    and colour bits 2 and 1. Those pens are drawn with TILEMAP_DRAW_LAYER0
    and all pens with TILEMAP_DRAW_LAYER1. Drivers can give the same split
    for boards without that PROM.

    The EPROMs are interleaved in the region with the most significant
    bitplane first: ROM_LOAD32_BYTE for four EPROMs, ROM_SKIP(2) for three and
    ROM_LOAD16_BYTE for two.

    Each board has an X and a Y scroll register, which the games reach at
    different addresses through the edge sub board, some of them inside the
    RAM area. Most games write bytes in the order X low, X high, Y low and
    Y high, also from the 16-bit hosts, which see the low ones on D8-D15;
    Bad Lands, Gals Panic, Power Spikes, Twin Cobra and two of the Blood
    Bros. boards take words.

    The position follows the video timing: the map pixel shown at the first
    visible pixel is the X scroll plus the pixels from the end of the
    horizontal sync pulse to there, minus 10 in the cages with a MOD 21/1
    board and 13 in the others (see gaelco_ms_mod21.cpp), and the map line
    shown at the first visible line the Y scroll plus the lines from the
    end of the vertical sync pulse, plus 1. This is fitted to what the
    programs write, not measured. With horizontal PROMs 201, 206, 210 and
    211 it matches the original games exactly on Black Tiger, Raiden (also
    its text board, whose registers the program writes once with -64 and
    -1), the Double Dragon background and the Gryzor layers horizontally,
    and within a pixel or a line on Bad Lands, Blood Bros., Cabal, the
    Gryzor layers vertically and the Double Dragon and Gryzor text boards.
    The programs write different values for boards that the original games
    scroll together, which no board type explains, so these may be the
    bootlegs' own misalignment. The vertical formula also gives the values
    Blood Bros. and Power Spikes write to make up for it (-1 and -9). It
    doesn't fit the games with horizontal PROMs 204 and 207 (Last Duel,
    Power Spikes and Twin Cobra), nor the ones in cages with a GAL sync
    generator (Euro League and Gals Panic), and is 2 pixels off on Slap
    Fight's boards, the only ones with the P0400 PAL. Those drivers set
    corrections.

    TODO:
    - how the RAM is organised: the games scan it in different orders, maybe
      set by the edge sub board
    - where the scroll registers are on the board (Secret Agent's has the
      parts printed: 74LS273 latches at IC11-IC13, 74LS283 adders at IC21
      and IC22), and their width

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod4.h"


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD4, gaelco_ms_mod4_device, "gaelco_ms_mod4", "Gaelco Modular System MOD 4 tilemap board")


gaelco_ms_mod4_device::gaelco_ms_mod4_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD4, tag, owner, clock),
	device_gfx_interface(mconfig, *this),
	m_rom(*this, DEVICE_SELF),
	m_prom(*this, "prom"),
	m_video(*this, finder_base::DUMMY_TAG),
	m_ram(*this, "ram", 0x2000, ENDIANNESS_BIG),
	m_tile_cb(*this),
	m_mapper_cb(*this),
	m_tilemap(nullptr),
	m_tile_size(16),
	m_half_line(11),
	m_planes(4),
	m_mapper(TILEMAP_SCAN_ROWS),
	m_columns(32),
	m_rows(32),
	m_step(1),
	m_byte_line(0),
	m_attr_level(1),
	m_palette_lines(0x0f),
	m_front_colors(0),
	m_front_pens(0),
	m_scroll_correction_x(0),
	m_scroll_correction_y(0),
	m_scroll_base_x(0),
	m_scroll_base_y(0),
	m_scroll{ }
{
}

void gaelco_ms_mod4_device::device_start()
{
	u16 color_base = 0;
	if (m_video)
	{
		if (!m_video->device().started())
			throw device_missing_dependencies();
		color_base = m_video->palette_bank(m_palette_lines) << 8;

		// the counters start at the end of the sync pulses, the pixels come out 13 pixels after the counter
		// addresses them, less the lead of the cage, and the lines one line ahead; the tile map starts at the
		// bitmap origin
		m_scroll_base_x = m_video->hsync_to_visible() - 13 + m_video->tilemap_lead() - m_video->origin_x() + m_scroll_correction_x;
		m_scroll_base_y = m_video->vsync_to_visible() + 1 - m_video->origin_y() + m_scroll_correction_y;
	}

	m_tile_cb.resolve();

	offs_t const length = m_rom.bytes();
	u8 const *tiles = m_rom.target();
	if (m_tile_size == 16)
	{
		// put the 8x8 quarters of each tile together, as the EPROM address wiring does
		u8 const low_bits = m_half_line - 3;
		m_tiles = std::make_unique<u8[]>(length);
		for (offs_t i = 0; i < length; i++)
		{
			offs_t const address = i / m_planes;
			offs_t const tile = BIT(address, 3, low_bits) | ((address >> (m_half_line + 2)) << low_bits);
			offs_t const dest = (tile << 5) | (BIT(address, m_half_line + 1) << 4) | (BIT(address, m_half_line) << 3) | (address & 7);
			m_tiles[dest * m_planes + i % m_planes] = m_rom[i];
		}
		tiles = m_tiles.get();
	}

	gfx_layout layout{};
	layout.width = layout.height = m_tile_size;
	layout.planes = m_planes;
	for (u32 plane = 0; plane < m_planes; plane++)
		layout.planeoffset[plane] = plane * 8;
	for (u32 i = 0; i < m_tile_size; i++)
	{
		// the right half of a 16x16 tile follows the 16 rows of the left half
		layout.xoffset[i] = (i & 7) + (i >> 3) * 16 * 8 * m_planes;
		layout.yoffset[i] = i * 8 * m_planes;
	}
	layout.charincrement = m_tile_size * m_tile_size * m_planes;
	layout.total = length * 8 / layout.charincrement;
	set_gfx(0, std::make_unique<gfx_element>(&palette(), layout, tiles, 0, 0x100 >> m_planes, color_base));

	tilemap_get_info_delegate const get_info(*this, FUNC(gaelco_ms_mod4_device::get_tile_info));
	if (m_mapper == TILEMAP_STANDARD_COUNT)
	{
		m_mapper_cb.resolve();
		m_tilemap = &machine().tilemap().create(*this, get_info, m_mapper_cb, m_tile_size, m_tile_size, m_columns, m_rows);
	}
	else
	{
		m_tilemap = &machine().tilemap().create(*this, get_info, m_mapper, m_tile_size, m_tile_size, m_columns, m_rows);
	}

	u8 const transparent_pen = make_bitmask<u8>(m_planes);
	if (m_prom || m_front_colors)
	{
		// one transparency group per colour
		u16 const transparent = 1 << transparent_pen;
		for (u32 color = 0; color < 16; color++)
		{
			u16 front = BIT(m_front_colors, color) ? m_front_pens : 0;
			if (m_prom)
			{
				for (u32 pen = 0; pen < 16; pen++)
					front |= BIT(m_prom[bitswap<5>((color << 4) | pen, 5, 6, 3, 2, 7)], 0) << pen;
			}
			m_tilemap->set_transmask(color, u16(~front) | transparent, transparent);
		}
	}
	else
	{
		m_tilemap->set_transparent_pen(transparent_pen);
	}
	set_scrollx(0);
	set_scrolly(0);

	save_item(NAME(m_scroll));
}


TILE_GET_INFO_MEMBER(gaelco_ms_mod4_device::get_tile_info)
{
	u16 const data = m_ram[tile_index * m_step];
	u32 code = data & 0x0fff;
	u32 color = data >> 12;
	u8 flags = 0;
	if (!m_tile_cb.isnull())
		m_tile_cb(data, code, color, flags);

	tileinfo.set(0, code, color, flags);
	tileinfo.group = (m_prom || m_front_colors) ? color : 0;
}

u16 gaelco_ms_mod4_device::vram_r(offs_t offset)
{
	return m_ram[offset];
}

void gaelco_ms_mod4_device::vram_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_ram[offset]);
	m_tilemap->mark_tile_dirty(offset / m_step);
}

u8 gaelco_ms_mod4_device::vram8_r(offs_t offset)
{
	u16 const data = m_ram[entry(offset)];
	return attribute(offset) ? (data >> 8) : (data & 0xff);
}

void gaelco_ms_mod4_device::vram8_w(offs_t offset, u8 data)
{
	vram_w(entry(offset), data * 0x0101, attribute(offset) ? 0xff00 : 0x00ff);
}

void gaelco_ms_mod4_device::scroll_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_scroll[offset & 1]);
	if (BIT(offset, 0))
		set_scrolly(m_scroll[1]);
	else
		set_scrollx(m_scroll[0]);
}

void gaelco_ms_mod4_device::draw(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u32 flags, u8 priority)
{
	m_tilemap->draw(screen, bitmap, cliprect, flags, priority);
}
