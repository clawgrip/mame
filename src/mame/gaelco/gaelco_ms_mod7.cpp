// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 7 tilemap board

    Three tile layers, whose EPROMs are on a MOD 8 board. The CPU board
    selects three RAM areas of 8K words and eight registers on the board.
    Six PLDs, programmed for each game, fetch the tiles from the RAM and the
    pixels from the EPROMs (GAL20V8s IC7, IC54 and IC44), latch the tile
    attributes (GAL16V8 IC55) and mix the layers (GAL16V8s IC9 and IC59).
    Their pinouts aren't known, so the layers are configured for each game:

    MOD 7/4 and World Rally's MOD 7/3 (Gaelco SYSTEM 2 games): one area for
    each layer, a code word and an attribute word for each tile, with the
    colour in attribute bits 0-4 and flip X and Y in bits 6 and 7.

    Shadow Warriors' MOD 7/3: the text layer in the first area, attributes
    first, the attributes of the two 16x16 layers in the second area and
    their codes in the third.

    Toki's board and Automat's MOD 7/8: one word for each tile.

    Legend of Hero Tonma's MOD 7/4: one area for each scrolling layer, with
    the flips in code bits 14 and 15. The third layer takes the status bar
    from the first area.

    Registers 0-3 and 6-7 hold the X and Y scroll of the layers, which the
    counters run against: the map pixel at the first visible one is a
    constant minus the register. Which pair each layer takes depends on the
    game; Shadow Warriors, Toki, Automat and Legend of Hero Tonma keep the
    text layer or status bar on registers 6 and 7, which their programs write
    with no scroll. On Toki bit 0 of register 4 swaps the 16x16 layers.

    TODO:
    - the scroll constants are fitted to each game, not taken from the video
      timing
    - what the other registers do

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod7.h"

#include <utility>


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD7, gaelco_ms_mod7_device, "gaelco_ms_mod7", "Gaelco Modular System MOD 7 tilemap board")


gaelco_ms_mod7_device::gaelco_ms_mod7_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD7, tag, owner, clock),
	m_gfxdecode(*this, finder_base::DUMMY_TAG),
	m_ram(*this, "ram%u", 0U, AREA_WORDS * 2, ENDIANNESS_BIG),
	m_layer{ layer_config(*this), layer_config(*this), layer_config(*this) },
	m_regs{ }
{
}

void gaelco_ms_mod7_device::set_layer(unsigned layer, u8 gfx, u8 tile_size, u16 columns, u16 rows)
{
	layer_config &l = m_layer[layer];
	l.gfx = gfx;
	l.tile_size = tile_size;
	l.columns = columns;
	l.rows = rows;
}

void gaelco_ms_mod7_device::set_layer_ram(unsigned layer, u8 code_area, offs_t code_offset, u8 attr_area, offs_t attr_offset, u8 step)
{
	layer_config &l = m_layer[layer];
	l.code_area = code_area;
	l.code_offset = code_offset;
	l.attr_area = attr_area;
	l.attr_offset = attr_offset;
	l.step = step;
}

void gaelco_ms_mod7_device::set_layer_scroll(unsigned layer, int xreg, int yreg, int x, int y)
{
	layer_config &l = m_layer[layer];
	l.xreg = xreg;
	l.yreg = yreg;
	l.x = x;
	l.y = y;
}

void gaelco_ms_mod7_device::device_start()
{
	tilemap_get_info_delegate const get_info[] = {
			tilemap_get_info_delegate(*this, FUNC(gaelco_ms_mod7_device::get_tile_info<0>)),
			tilemap_get_info_delegate(*this, FUNC(gaelco_ms_mod7_device::get_tile_info<1>)),
			tilemap_get_info_delegate(*this, FUNC(gaelco_ms_mod7_device::get_tile_info<2>)) };

	for (unsigned i = 0; i < m_layer.size(); i++)
	{
		layer_config &l = m_layer[i];
		l.tile_cb.resolve();
		if (l.gfx < 0)
			continue;

		tilemap_get_info_delegate const &info = get_info[i];
		if (l.mapper_cb.isnull())
		{
			l.tilemap = &machine().tilemap().create(*m_gfxdecode, info, TILEMAP_SCAN_ROWS, l.tile_size, l.tile_size, l.columns, l.rows);
		}
		else
		{
			l.mapper_cb.resolve();
			l.tilemap = &machine().tilemap().create(*m_gfxdecode, info, l.mapper_cb, l.tile_size, l.tile_size, l.columns, l.rows);
		}
		if (l.transparent_pen >= 0)
			l.tilemap->set_transparent_pen(l.transparent_pen);
	}

	save_item(NAME(m_regs));
}


template <unsigned Layer>
TILE_GET_INFO_MEMBER(gaelco_ms_mod7_device::get_tile_info)
{
	layer_config const &l = m_layer[Layer];
	u16 const code_word = m_ram[l.code_area][(l.code_offset + tile_index * l.step) & (AREA_WORDS - 1)];
	u16 const attr_word = m_ram[l.attr_area][(l.attr_offset + tile_index * l.step) & (AREA_WORDS - 1)];
	u32 code = code_word;
	u32 color = attr_word & 0x1f;
	u8 flags = TILE_FLIPYX(BIT(attr_word, 6, 2));
	u8 category = 0;
	if (!l.tile_cb.isnull())
		l.tile_cb(code_word, attr_word, code, color, flags, category);

	tileinfo.set(l.gfx, code, color, flags);
	tileinfo.category = category;
}

void gaelco_ms_mod7_device::write_ram(unsigned area, offs_t offset, u16 data, u16 mem_mask)
{
	offset &= AREA_WORDS - 1;
	COMBINE_DATA(&m_ram[area][offset]);
	mark_dirty(area, offset);
}

void gaelco_ms_mod7_device::mark_dirty(unsigned area, offs_t offset)
{
	for (layer_config &l : m_layer)
	{
		if (!l.tilemap)
			continue;

		u32 const tiles = l.columns * l.rows;
		for (auto const &[source_area, source_offset] : { std::make_pair(l.code_area, l.code_offset), std::make_pair(l.attr_area, l.attr_offset) })
		{
			offs_t const word = (offset - source_offset) & (AREA_WORDS - 1);
			if ((source_area == area) && !(word % l.step) && ((word / l.step) < tiles))
				l.tilemap->mark_tile_dirty(word / l.step);
		}
	}
}

void gaelco_ms_mod7_device::draw(unsigned layer, screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u32 flags, u8 priority)
{
	layer_config &l = m_layer[layer];
	l.tilemap->set_scrollx(0, l.x - ((l.xreg >= 0) ? m_regs[l.xreg] : 0));
	l.tilemap->set_scrolly(0, l.y - ((l.yreg >= 0) ? m_regs[l.yreg] : 0));
	l.tilemap->draw(screen, bitmap, cliprect, flags, priority);
}

