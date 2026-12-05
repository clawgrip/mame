// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 7 tilemap board

    Three tile layers, whose EPROMs are on a MOD 8 board. The CPU board
    selects three areas of the RAM (two 62256) and eight registers.

    The layout of the RAM and the format of the tiles come from PLDs,
    programmed for each game. They take the position of a tile and the bytes
    of its code and attribute words on an 8-bit bus, in several steps, and
    the layer on two pins:

    IC44 (GAL20V8)  RAM address of the tile: its row and then its column, for
                    each half of the address (pin 11)
    IC59 (GAL16V8)  code or attribute word of the tile, and RAM address lines
                    of the CPU board: areas and word lines A0 and A7-A10. The
                    other ones go straight to the RAM
    IC7 (GAL20V8)   row of EPROMs and address lines A11, A12 (8x8 tiles) and
                    A15-A17
    IC55 (GAL16V8)  EPROM address lines A13 and A14, flip X and flip Y
    IC54 (GAL20V8)  colour and priority
    IC9 (GAL16V8)   mixes the layers and the sprites

    The low byte of the code word goes straight to EPROM address lines
    A3-A10. The layers that have no use for the fifth colour line and the
    priority line keep them high.

    On the SYSTEM 2 cages IC9 takes the pen of layer 0 and its priority line,
    whether layer 1 is transparent, and from the sprite board whether there
    is a sprite pixel and its priority line. From the top: layer 1; the pens
    of layer 0 that IC9 shows over the sprites whose priority line is high,
    only in the tiles with the priority line (1-7 on Big Karnak, 8-15 on
    Splash and World Rally); the sprites; layer 0 where its pen isn't 0;
    layer 2. The drivers say which sprites have the priority line. The cages
    with a MOD 21/1 board program IC9 for other lines, and their drivers keep
    their own order of the layers and palette bases.

    Registers 0-1, 2-3 and 6-7 hold the X and Y scroll of the layers, which
    the counters run against. On Toki bit 0 of register 4 swaps the 16x16
    layers. Fitted to the games, with no schematics: the map line is the number
    of lines from the end of the vertical sync pulse, minus the register and 1,
    and the map pixel the number of pixels from the start of the horizontal
    blank, minus the register and 16, 18 or 14, depending on the layer. This
    aligns the layers with the sprites as a real Iron Balls board does, and as
    the original games do on Big Karnak, Splash and World Rally. In the cages
    with a MOD 21/1 board it's up to 3 pixels off.

    The region holds the PLDs every 0x200 bytes, in the order of their
    positions: IC7, IC9, IC44, IC54, IC55 and IC59.

    TODO:
    - the layer mixer of the cages with a MOD 21/1 board
    - the horizontal positions in the cages with a MOD 21/1 board, which the
      drivers correct
    - what the other registers do

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod7.h"

#include "gaelco_ms_gal.h"


namespace {

// PLD outputs of a tile: the EPROM address of the MOD 8 board, flips, colour and priority
constexpr u32 LINES_ADDRESS = 0x1ff800;
constexpr u32 LINES_HALVES = 0x001800; // A11 and A12
constexpr u32 LINES_FLIP_BIT = 21;
constexpr u32 LINES_COLOR_BIT = 23;
constexpr u32 LINES_PRIORITY_BIT = 28;
constexpr u32 LINES_UNUSED_HIGH = 0x18000000; // fifth colour line and priority

// RAM area or layer 0, 1 or 2 as the PLDs take it
constexpr u32 select_code(unsigned which) { return (which + 1) % 3; }

// layer code inputs of the GAL20V8s
constexpr u32 layer_pins(u32 code) { return (BIT(code, 1) << 23) | (BIT(code, 0) << 14); }

} // anonymous namespace


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD7, gaelco_ms_mod7_device, "gaelco_ms_mod7", "Gaelco Modular System MOD 7 tilemap board")


gaelco_ms_mod7_device::gaelco_ms_mod7_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD7, tag, owner, clock),
	m_mod8(*this, finder_base::DUMMY_TAG),
	m_timing(*this, finder_base::DUMMY_TAG),
	m_plds(*this, DEVICE_SELF),
	m_ram(*this, "ram", RAM_WORDS * 2, ENDIANNESS_BIG),
	m_layer{ },
	m_cpu_lines{ },
	m_code_line(0),
	m_attr_line(0),
	m_ram_line(-1),
	m_sprite_mixer(false),
	m_scroll_y(0),
	m_regs{ }
{
}

void gaelco_ms_mod7_device::device_start()
{
	if (!m_timing->device().started())
		throw device_missing_dependencies();

	start_ram();
	start_formats();
	if (m_sprite_mixer)
		start_mixer();

	// the map pixel and line at the first visible ones when the registers hold 0
	constexpr s8 LAYER_X[] = { -16, -18, -14 };
	for (unsigned i = 0; i < m_layer.size(); i++)
		m_layer[i].scroll_x += m_timing->hblank_to_visible() - m_timing->origin_x() + LAYER_X[i];
	m_scroll_y = m_timing->vsync_to_visible() - m_timing->origin_y() - 1;

	save_item(NAME(m_regs));
}

void gaelco_ms_mod7_device::start_ram()
{
	gaelco_ms_gal ic44(gaelco_ms_gal::type::GAL20V8_REGISTERED, &m_plds[0x400], 0x157, make_bitmask<u32>(8) << 15, tag());
	gaelco_ms_gal const ic59(gaelco_ms_gal::type::GAL16V8_COMPLEX, &m_plds[0xa00], 0x117, make_bitmask<u32>(8) << 12, tag());

	// the CPU board (pin 9 high): the area on pins 1 and 2, and A10, A7-A9 and A0 on pins 3-7
	for (unsigned area = 0; area < m_cpu_lines.size(); area++)
	{
		for (u32 i = 0; i < m_cpu_lines[area].size(); i++)
		{
			u32 const pins = ic59.pins((1 << 9) | (i << 3) | (select_code(area) << 1));
			m_cpu_lines[area][i] = bitswap<7>(pins, 13, 19, 18, 17, 14, 15, 16) << 8;
		}
	}

	// the display: pin 11 selects the code word
	m_code_line = BIT(ic59.pins(1 << 11), 13) << 14;
	m_attr_line = BIT(ic59.pins(0), 13) << 14;

	tilemap_get_info_delegate const get_info[] = {
			tilemap_get_info_delegate(*this, FUNC(gaelco_ms_mod7_device::get_tile_info<0>)),
			tilemap_get_info_delegate(*this, FUNC(gaelco_ms_mod7_device::get_tile_info<1>)),
			tilemap_get_info_delegate(*this, FUNC(gaelco_ms_mod7_device::get_tile_info<2>)) };

	for (unsigned i = 0; i < m_layer.size(); i++)
	{
		// the RAM address for a position in 8 x 8 pixel units
		auto const address =
				[&ic44, layer = layer_pins(select_code(i))] (u32 x, u32 y) -> u16
				{
					ic44.clock(layer | (y << 2));
					ic44.clock(layer | (1 << 10) | (x << 2));
					u32 const first = ic44.pins(0);
					ic44.clock(layer | (1 << 11) | (y << 2));
					ic44.clock(layer | (1 << 11) | (1 << 10) | (x << 2));
					u32 const second = ic44.pins(0);
					return bitswap<8>(first, 15, 16, 17, 18, 19, 20, 21, 22) | (bitswap<6>(second, 15, 16, 17, 18, 19, 20) << 8);
				};

		// 16x16 tiles don't use the lowest position lines, and smaller maps the highest ones
		u16 const origin = address(0, 0);
		unsigned const size = (address(1, 0) == origin) ? 1 : 0;
		u32 columns = 0x100 >> size;
		while ((columns > 1) && (address((columns >> 1) << size, 0) == origin))
			columns >>= 1;
		u32 rows = 0x100 >> size;
		while ((rows > 1) && (address(0, (rows >> 1) << size) == origin))
			rows >>= 1;

		layer_data &l = m_layer[i];
		l.gfx = size;
		l.address.resize(rows * columns);
		l.tile.resize(RAM_WORDS, 0xffff);
		for (u32 tile = 0; tile < l.address.size(); tile++)
		{
			u16 const word = address((tile % columns) << size, (tile / columns) << size);
			l.address[tile] = word;
			l.tile[word | m_code_line] = l.tile[word | m_attr_line] = tile;
		}

		// the tiles of each value of the priority line are a group
		l.tilemap = &machine().tilemap().create(*m_mod8, get_info[i], TILEMAP_SCAN_ROWS, 8 << size, 8 << size, columns, rows);
		if (l.transparent_pen >= 0)
		{
			for (unsigned group = 0; group < 2; group++)
				l.tilemap->map_pen_to_layer(group, l.transparent_pen, TILEMAP_PIXEL_TRANSPARENT);
		}
	}
}

void gaelco_ms_mod7_device::start_formats()
{
	gaelco_ms_gal ic7(gaelco_ms_gal::type::GAL20V8_REGISTERED, &m_plds[0x000], 0x157, make_bitmask<u32>(8) << 15, tag());
	gaelco_ms_gal ic54(gaelco_ms_gal::type::GAL20V8_REGISTERED, &m_plds[0x600], 0x157, make_bitmask<u32>(8) << 15, tag());
	gaelco_ms_gal ic55(gaelco_ms_gal::type::GAL16V8_REGISTERED, &m_plds[0x800], 0x117, make_bitmask<u32>(4) << 14, tag());

	for (unsigned i = 0; i < m_layer.size(); i++)
	{
		auto const lines =
				[&ic7, &ic54, &ic55, code = select_code(i) + 1] (u8 code_high, u8 attr_low, u8 attr_high) -> u32
				{
					u8 const bytes[] = { 0, attr_high, attr_low, code_high };
					for (u32 step = 1; step <= 3; step++)
					{
						u32 const inputs20 = layer_pins(code) | (step << 10) | (u32(bytes[step]) << 2);
						u32 const inputs16 = (code << 18) | (step << 12) | (u32(bytes[step]) << 2);
						ic7.clock(inputs20);
						ic54.clock(inputs20);
						ic55.clock(inputs16);
					}
					u32 const pins7 = ic7.pins(0);
					u32 const pins54 = ic54.pins(0);
					u32 const pins55 = ic55.pins(0);
					return (BIT(pins7, 21, 2) << 11) | (bitswap<2>(pins55, 16, 17) << 13) | (BIT(pins7, 15, 6) << 15) |
							(bitswap<2>(pins55, 14, 15) << LINES_FLIP_BIT) | (bitswap<5>(pins54, 21, 18, 17, 16, 15) << LINES_COLOR_BIT) |
							(BIT(pins54, 20) << LINES_PRIORITY_BIT);
				};

		layer_data &l = m_layer[i];
		u32 const base = lines(0, 0, 0);
		u32 const clear = (base & LINES_UNUSED_HIGH) | (l.gfx ? LINES_HALVES : 0);
		for (u32 byte = 0; byte < 0x100; byte++)
		{
			l.code[byte] = lines(byte, 0, 0) & ~clear;
			l.attr_low[byte] = lines(0, byte, 0) ^ base;
			l.attr_high[byte] = lines(0, 0, byte) ^ base;
		}
	}
}

void gaelco_ms_mod7_device::start_mixer()
{
	// the pen of layer 0 on pins 2-5 (bit 3 on pin 2), layer 1 not transparent on pin 6 and the priority line of layer 0 on
	// pin 7; the sprite board pulls pin 15 low for a sprite pixel and gives its priority line on pin 18; pin 12 low shows
	// layer 0. Pin 16 stays high: Big Karnak's IC9 drives it, Splash's needs it high to show layers 0 and 2
	gaelco_ms_gal const ic9(gaelco_ms_gal::type::GAL16V8_COMPLEX, &m_plds[0x200], 0x117, (make_bitmask<u32>(8) << 12) & ~u32((1 << 15) | (1 << 18)), tag());

	for (u32 priority = 0; priority < 2; priority++)
	{
		for (u32 pen = 0; pen < 16; pen++)
		{
			u32 const inputs = (bitswap<4>(pen, 0, 1, 2, 3) << 2) | (priority << 7) | (1 << 16);
			bool const shown = !BIT(ic9.pins(inputs | (1 << 15)), 12);
			bool const over_sprites = !BIT(ic9.pins(inputs | (1 << 18)), 12);
			m_layer[0].tilemap->map_pen_to_layer(priority, pen,
					(shown ? TILEMAP_PIXEL_LAYER0 : TILEMAP_PIXEL_TRANSPARENT) | (over_sprites ? TILEMAP_PIXEL_LAYER1 : 0));
		}
	}
}


template <unsigned Layer>
TILE_GET_INFO_MEMBER(gaelco_ms_mod7_device::get_tile_info)
{
	layer_data const &l = m_layer[Layer];
	u16 const code = m_ram[l.address[tile_index] | m_code_line];
	u16 const attr = m_ram[l.address[tile_index] | m_attr_line];
	u32 const lines = l.code[code >> 8] ^ l.attr_low[attr & 0xff] ^ l.attr_high[attr >> 8];

	tileinfo.set(l.gfx, m_mod8->tile((lines & LINES_ADDRESS) | ((code & 0xff) << 3)), (l.color_base >> 4) + BIT(lines, LINES_COLOR_BIT, 5), BIT(lines, LINES_FLIP_BIT, 2));
	tileinfo.category = tileinfo.group = BIT(lines, LINES_PRIORITY_BIT);
}

offs_t gaelco_ms_mod7_device::ram_address(unsigned area, offs_t offset) const
{
	u32 const line = (m_ram_line < 0) ? 1 : BIT(offset, m_ram_line);
	return m_cpu_lines[area][bitswap<5>(offset, 0, 9, 8, 7, 10)] | (line << 7) | (BIT(offset, 11) << 6) | BIT(offset, 1, 6);
}

void gaelco_ms_mod7_device::write_ram(unsigned area, offs_t offset, u16 data, u16 mem_mask)
{
	offs_t const address = ram_address(area, offset);
	COMBINE_DATA(&m_ram[address]);
	for (layer_data const &l : m_layer)
	{
		if (l.tile[address] < l.address.size())
			l.tilemap->mark_tile_dirty(l.tile[address]);
	}
}

void gaelco_ms_mod7_device::draw(unsigned layer, screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u32 flags, u8 priority)
{
	layer_data const &l = m_layer[layer];
	unsigned const reg = (layer == 2) ? 6 : (layer * 2);
	l.tilemap->set_scrollx(0, l.scroll_x - m_regs[reg]);
	l.tilemap->set_scrolly(0, m_scroll_y - m_regs[reg + 1]);
	l.tilemap->draw(screen, bitmap, cliprect, flags, priority);
}

void gaelco_ms_mod7_device::draw_over_sprites(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u8 priority)
{
	assert(m_sprite_mixer);
	draw(0, screen, bitmap, cliprect, TILEMAP_DRAW_ALL_CATEGORIES | TILEMAP_DRAW_LAYER1, priority);
}
