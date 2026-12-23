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
    A3-A10.

    IC9 picks the pixel of a layer or the one of the sprite board's line
    buffer. It takes the pen of layer 0 on pins 2-5 (bit 3 on pin 2), its
    priority line on pin 7, the fifth colour lines of layers 0 and 2 on pins
    8 and 9, and whether layers 2 and 1 have a pixel, a pen other than 15,
    on pins 1 and 6. Pins 12, 19 and 17 low show layers 0, 1 and 2, and none
    of them the line buffer. Pins 13, 14 and 15 are the lines of the cage
    that choose the palette bank, see gaelco_ms_video.cpp.

    The cage drives pins 13-18 where IC9 doesn't and leaves the others high;
    the drivers say how, deduced from the programs and the original games.
    The sprite board pulls its palette line low for a sprite pixel, pin 14 on
    Shadow Warriors and pin 15 on Automat and the SYSTEM 2 cages, or pin 16,
    and IC9 the palette line, on Toki and Legend of Hero Tonma. On the SYSTEM
    2 cages it also gives its priority line on pin 18, and the IC9s show from
    the top: layer 1; the pens of layer 0 over the sprites whose priority
    line is high, only in the tiles with the priority line (1-7 on Big
    Karnak, 8-15 on Splash and World Rally); the sprites; layer 0 where its
    pen isn't 0; layer 2. On Toki's and Automat's cages bit 0 of register 4
    reaches pin 18 inverted: Toki's program sets it to put layer 0 in front
    of layer 1, and Automat's writes the original game's priority bit there
    inverted.

    Registers 0-1, 2-3 and 6-7 hold the X and Y scroll of the layers, which
    the counters run against. Fitted to the games, with no schematics: the
    map line is the number of lines from the end of the vertical sync pulse,
    minus the register and 1, and the map pixel the number of pixels from
    the start of the horizontal blank, minus the register, 12 and twice the
    layer's code on IC7, IC54 and IC55 (16, 18 and 14 in all for layers 0, 1
    and 2), plus 3 in the cages with a MOD 21/1 board (see
    gaelco_ms_mod21.cpp). The PLDs take the layers in turn, in the order of
    their codes, 2 pixels each, IC44 a code earlier than the others. The
    programs make up for the differences between the layers: when the layers
    don't scroll, the X registers hold 2, 0 and 4 on Iron Balls, 0, -2 and 2
    on World Rally and Xor World, and 51, 49 and 53 on Shadow Warriors. This
    aligns the layers with the sprites as a real Iron Balls board does, and
    as the original games do on Big Karnak, Splash, World Rally and Shadow
    Warriors.

    The region holds the PLDs every 0x200 bytes, in the order of their
    positions: IC7, IC9, IC44, IC54, IC55 and IC59.

    TODO:
    - what each cage drives on IC9
    - the layers of Toki, Automat and Legend of Hero Tonma that the drivers
      correct to the positions of the original games
    - what the other registers do

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod7.h"

#include "gaelco_ms_gal.h"

#include "screen.h"

#include <algorithm>


namespace {

// PLD outputs of a tile: the EPROM address of the MOD 8 board, flips, colour and priority
constexpr u32 LINES_ADDRESS = 0x1ff800;
constexpr u32 LINES_HALVES = 0x001800; // A11 and A12
constexpr u32 LINES_FLIP_BIT = 21;
constexpr u32 LINES_COLOR_BIT = 23;
constexpr u32 LINES_PRIORITY_BIT = 28;

// RAM area or layer 0, 1 or 2 as the PLDs take it
constexpr u32 select_code(u32 which) { return (which + 1) % 3; }

// layer 0, 1 or 2 as IC7, IC54 and IC55 take it, a code after IC44
constexpr u32 layer_code(u32 which) { return select_code(which) + 1; }

// layer code inputs of the GAL20V8s
constexpr u32 layer_pins(u32 code) { return (BIT(code, 1) << 23) | (BIT(code, 0) << 14); }

// IC9 pins 12-19 stay high where nothing drives them, and the cage can drive 13-18
constexpr u32 IC9_OUTPUTS = make_bitmask<u32>(8) << 12;
constexpr u32 IC9_CAGE = make_bitmask<u32>(6) << 13;

// mixer table index: the pen of layer 0 in bits 0-3, its priority line in bit 4, the fifth colour lines of the layers in
// bits 5-7, whether layers 1 and 2 have a pixel in bits 8 and 9, the colour of the sprite pixel in bits 10-13, then no
// sprite pixel and the register input
constexpr u32 MIX_COLOR4_SHIFT = 5;
constexpr u32 MIX_SPRITE_SHIFT = 10;
constexpr u32 MIX_NO_SPRITE = 1 << 14;
constexpr u32 MIX_REGISTER = 1 << 15;
constexpr u32 MIX_ENTRIES = 1 << 16;

// what IC9 shows, in the low byte of the table entries; the high byte is the palette bank
enum : u8 { MIX_LAYER0, MIX_LAYER1, MIX_LAYER2, MIX_SPRITE };

constexpr u16 NO_SPRITE = 0xffff;

// most pixels mix() takes at a time
constexpr u32 MIX_RUN = 256;

} // anonymous namespace


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD7, gaelco_ms_mod7_device, "gaelco_ms_mod7", "Gaelco Modular System MOD 7 tilemap board")


gaelco_ms_mod7_device::gaelco_ms_mod7_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD7, tag, owner, clock),
	device_video_interface(mconfig, *this),
	device_gaelco_ms_board_interface(mconfig, *this),
	m_mod8(*this, finder_base::DUMMY_TAG),
	m_mod51(*this, finder_base::DUMMY_TAG),
	m_video(*this, finder_base::DUMMY_TAG),
	m_plds(*this, DEVICE_SELF),
	m_ram(*this, "ram", RAM_WORDS * 2, ENDIANNESS_BIG),
	m_layer{ },
	m_cpu_lines{ },
	m_code_line(0),
	m_attr_line(0),
	m_ram_line(-1),
	m_scroll_y(0),
	m_ic9_cage(*this),
	m_ic9_register_pin(0),
	m_ic9_register(0),
	m_ic9_register_bit(0),
	m_ic9_register_inverted(false),
	m_regs{ }
{
}

void gaelco_ms_mod7_device::device_start()
{
	if (!m_video->device().started())
		throw device_missing_dependencies();

	start_ram();
	start_formats();
	m_ic9_cage.resolve();
	if (!m_ic9_cage.isnull())
		start_mixer();
	screen().register_screen_bitmap(m_sprites);

	// the map pixel and line at the first visible ones when the registers hold 0
	for (u32 i = 0; i < m_layer.size(); i++)
	{
		int const delay = 12 + 2 * layer_code(i);
		m_layer[i].scroll_x += m_video->hblank_to_visible() + m_video->tilemap_lead() - m_video->origin_x() - delay;
	}
	m_scroll_y = m_video->vsync_to_visible() - m_video->origin_y() - 1;

	save_item(NAME(m_regs));
}

void gaelco_ms_mod7_device::start_ram()
{
	gaelco_ms_gal ic44(gaelco_ms_gal::type::GAL20V8_REGISTERED, &m_plds[0x400], 0x157, make_bitmask<u32>(8) << 15, tag());
	gaelco_ms_gal const ic59(gaelco_ms_gal::type::GAL16V8_COMPLEX, &m_plds[0xa00], 0x117, make_bitmask<u32>(8) << 12, tag());

	// the CPU board (pin 9 high): the area on pins 1 and 2, and A10, A7-A9 and A0 on pins 3-7
	for (u32 area = 0; area < m_cpu_lines.size(); area++)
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

	for (u32 i = 0; i < m_layer.size(); i++)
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
		u8 const size = (address(1, 0) == origin) ? 1 : 0;
		u32 columns = 0x100 >> size;
		while ((columns > 1) && (address((columns >> 1) << size, 0) == origin))
			columns >>= 1;
		u32 rows = 0x100 >> size;
		while ((rows > 1) && (address(0, (rows >> 1) << size) == origin))
			rows >>= 1;

		layer_data &l = m_layer[i];
		l.gfx = size;
		l.tiles = rows * columns;
		l.address = make_unique_clear<u16 []>(l.tiles);
		l.tile = make_unique_clear<u16 []>(RAM_WORDS);
		std::fill_n(l.tile.get(), RAM_WORDS, 0xffff);
		for (u32 tile = 0; tile < l.tiles; tile++)
		{
			u16 const word = address((tile % columns) << size, (tile / columns) << size);
			l.address[tile] = word;
			l.tile[word | m_code_line] = l.tile[word | m_attr_line] = tile;
		}

		l.tilemap = &machine().tilemap().create(*m_mod8, get_info[i], TILEMAP_SCAN_ROWS, 8 << size, 8 << size, columns, rows);
	}
}

void gaelco_ms_mod7_device::start_formats()
{
	gaelco_ms_gal ic7(gaelco_ms_gal::type::GAL20V8_REGISTERED, &m_plds[0x000], 0x157, make_bitmask<u32>(8) << 15, tag());
	gaelco_ms_gal ic54(gaelco_ms_gal::type::GAL20V8_REGISTERED, &m_plds[0x600], 0x157, make_bitmask<u32>(8) << 15, tag());
	gaelco_ms_gal ic55(gaelco_ms_gal::type::GAL16V8_REGISTERED, &m_plds[0x800], 0x117, make_bitmask<u32>(4) << 14, tag());

	for (u32 i = 0; i < m_layer.size(); i++)
	{
		auto const lines =
				[&ic7, &ic54, &ic55, code = layer_code(i)] (u8 code_high, u8 attr_low, u8 attr_high) -> u32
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
		u32 const halves = l.gfx ? LINES_HALVES : 0; // the 16x16 graphics elements hold the four quarters
		for (u32 byte = 0; byte < 0x100; byte++)
		{
			l.code[byte] = lines(byte, 0, 0) & ~halves;
			l.attr_low[byte] = lines(0, byte, 0) ^ base;
			l.attr_high[byte] = lines(0, 0, byte) ^ base;
		}
	}
}

void gaelco_ms_mod7_device::start_mixer()
{
	gaelco_ms_gal const ic9(gaelco_ms_gal::type::GAL16V8_COMPLEX, &m_plds[0x200], 0x117, IC9_OUTPUTS, tag());
	u32 const register_pin = m_ic9_register_pin ? (1U << m_ic9_register_pin) : 0;

	m_mixer = make_unique_clear<u16 []>(MIX_ENTRIES);
	for (u32 index = 0; index < MIX_ENTRIES; index++)
	{
		bool const sprite = !(index & MIX_NO_SPRITE);
		u8 const color = BIT(index, MIX_SPRITE_SHIFT, 4);
		if ((!sprite && color) || (!register_pin && (index & MIX_REGISTER)))
			continue;

		// pins 1-9 take index bits 9, 3-0, 8, 4, 5 and 7; the cage can drive its pins from the outputs of IC9
		u32 const levels = (bitswap<9>(index, 7, 5, 4, 8, 0, 1, 2, 3, 9) << 1) | (IC9_OUTPUTS & ~register_pin) |
				((index & MIX_REGISTER) ? register_pin : 0);
		u32 pins = ic9.pins(levels);
		u32 low = 0;
		for (int pass = 0; pass < 8; pass++)
		{
			u32 const next = m_ic9_cage(sprite, color, pins) & IC9_CAGE & ~register_pin;
			if (next == low)
				break;
			low = next;
			pins = ic9.pins(levels & ~low);
		}

		u8 shown = MIX_SPRITE;
		if (!BIT(pins, 12))
			shown = MIX_LAYER0;
		else if (!BIT(pins, 19))
			shown = MIX_LAYER1;
		else if (!BIT(pins, 17))
			shown = MIX_LAYER2;

		bool const color4 = (shown == MIX_SPRITE) || BIT(index, MIX_COLOR4_SHIFT + shown);
		m_mixer[index] = (m_video->palette_bank(BIT(pins, 13, 3) | (color4 << 3)) << 8) | shown;
	}
}


template <u32 Layer>
TILE_GET_INFO_MEMBER(gaelco_ms_mod7_device::get_tile_info)
{
	layer_data const &l = m_layer[Layer];
	u16 const code = m_ram[l.address[tile_index] | m_code_line];
	u16 const attr = m_ram[l.address[tile_index] | m_attr_line];
	u32 const lines = l.code[code >> 8] ^ l.attr_low[attr & 0xff] ^ l.attr_high[attr >> 8];

	tileinfo.set(l.gfx, m_mod8->tile((lines & LINES_ADDRESS) | ((code & 0xff) << 3)), BIT(lines, LINES_COLOR_BIT, 5), BIT(lines, LINES_FLIP_BIT, 2));
	tileinfo.category = BIT(lines, LINES_PRIORITY_BIT); // for IC9 pin 7
}

void gaelco_ms_mod7_device::board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	if (select == 0xa)
	{
		space.install_readwrite_handler(start, start + 0x00f,
				read16sm_delegate(*this, FUNC(gaelco_ms_mod7_device::regs_r)), write16s_delegate(*this, FUNC(gaelco_ms_mod7_device::regs_w)));
	}
	else if (select <= 0xd)
	{
		// the three RAM areas: A1-A11 come from the CPU and A12 from the decoder
		u8 const area = select - 0xb;
		offs_t const base = BIT(lines, 0) << 11;
		space.install_readwrite_handler(start, end,
				read16sm_delegate(*this, [this, area, base] (offs_t offset) -> u16 { return read_ram(area, base + (offset & 0x7ff)); }, "ram_r"),
				write16s_delegate(*this, [this, area, base] (offs_t offset, u16 data, u16 mem_mask) { write_ram(area, base + (offset & 0x7ff), data, mem_mask); }, "ram_w"));
	}
}

offs_t gaelco_ms_mod7_device::ram_address(u32 area, offs_t offset) const
{
	u32 const line = (m_ram_line < 0) ? 1 : BIT(offset, m_ram_line);
	return m_cpu_lines[area][bitswap<5>(offset, 0, 9, 8, 7, 10)] | (line << 7) | (BIT(offset, 11) << 6) | BIT(offset, 1, 6);
}

void gaelco_ms_mod7_device::write_ram(u32 area, offs_t offset, u16 data, u16 mem_mask)
{
	offs_t const address = ram_address(area, offset);
	COMBINE_DATA(&m_ram[address]);
	for (layer_data const &l : m_layer)
	{
		if (l.tile[address] < l.tiles)
			l.tilemap->mark_tile_dirty(l.tile[address]);
	}
}

tilemap_t &gaelco_ms_mod7_device::scroll(u32 layer)
{
	layer_data const &l = m_layer[layer];
	u32 const reg = (layer == 2) ? 6 : (layer * 2);
	l.tilemap->set_scrollx(0, l.scroll_x - m_regs[reg]);
	l.tilemap->set_scrolly(0, m_scroll_y - m_regs[reg + 1]);
	return *l.tilemap;
}

u32 gaelco_ms_mod7_device::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	mix(bitmap, cliprect, nullptr);
	return 0;
}

void gaelco_ms_mod7_device::mix(bitmap_ind16 &bitmap, const rectangle &cliprect, bitmap_ind16 const *layer2)
{
	assert(m_mixer);

	m_sprites.fill(NO_SPRITE, cliprect);
	m_mod51->draw(m_sprites, cliprect);

	tilemap_t &tilemap0 = scroll(0);
	tilemap_t &tilemap1 = scroll(1);
	tilemap_t &tilemap2 = scroll(2);
	bitmap_ind16 const &pixmap0 = tilemap0.pixmap();
	bitmap_ind8 const &flagsmap0 = tilemap0.flagsmap();
	bitmap_ind16 const &pixmap1 = tilemap1.pixmap();
	bitmap_ind16 const &pixmap2 = tilemap2.pixmap();
	int const scrollx0 = tilemap0.scrollx(), scrollx1 = tilemap1.scrollx(), scrollx2 = tilemap2.scrollx();
	u32 const width0 = tilemap0.width(), width1 = tilemap1.width(), width2 = tilemap2.width();
	u32 const reg = (m_ic9_register_pin && (BIT(m_regs[m_ic9_register], m_ic9_register_bit) != m_ic9_register_inverted)) ? MIX_REGISTER : 0;
	u16 const *const mixer = m_mixer.get();

	// a run of pixels at a time, in which no layer wraps around: the mixer table indices, then the pixels IC9 shows
	u16 indices[MIX_RUN];
	for (int y = cliprect.top(); y <= cliprect.bottom(); y++)
	{
		u32 const row0 = (y + tilemap0.scrolly()) & (tilemap0.height() - 1);
		u16 const *const row_pixels0 = &pixmap0.pix(row0);
		u8 const *const row_flags0 = &flagsmap0.pix(row0);
		u16 const *const row_pixels1 = &pixmap1.pix((y + tilemap1.scrolly()) & (tilemap1.height() - 1));
		u16 const *const row_pixels2 = &pixmap2.pix((y + tilemap2.scrolly()) & (tilemap2.height() - 1));

		int x = cliprect.left();
		while (x <= cliprect.right())
		{
			u32 const column0 = (x + scrollx0) & (width0 - 1);
			u32 const column1 = (x + scrollx1) & (width1 - 1);
			u32 const column2 = (x + scrollx2) & (width2 - 1);
			u32 const count = std::min({ MIX_RUN, u32(cliprect.right() + 1 - x), width0 - column0, width1 - column1, width2 - column2 });
			u16 const *const pixels0 = &row_pixels0[column0];
			u8 const *const flags0 = &row_flags0[column0];
			u16 const *const pixels1 = &row_pixels1[column1];
			u16 const *const pixels2 = layer2 ? &layer2->pix(y, x) : &row_pixels2[column2];
			u16 const *const sprites = &m_sprites.pix(y, x);
			u16 *const dest = &bitmap.pix(y, x);

			for (u32 i = 0; i < count; i++)
			{
				u16 const pixel0 = pixels0[i];
				u16 const pixel1 = pixels1[i];
				u16 const pixel2 = pixels2[i];
				u16 const sprite = sprites[i];
				indices[i] = (pixel0 & 0x0f) | ((flags0[i] & TILEMAP_PIXEL_CATEGORY_MASK) << 4) |
						(BIT(pixel0, 8) << 5) | (BIT(pixel1, 8) << 6) | (BIT(pixel2, 8) << 7) |
						(u32((pixel1 & 0x0f) != 0x0f) << 8) | (u32((pixel2 & 0x0f) != 0x0f) << 9) |
						((sprite == NO_SPRITE) ? MIX_NO_SPRITE : ((sprite & 0x0f0) << (MIX_SPRITE_SHIFT - 4))) | reg;
			}

			u16 const *const sources[] = { pixels0, pixels1, pixels2, sprites };
			for (u32 i = 0; i < count; i++)
			{
				u16 const shown = mixer[indices[i]];
				dest[i] = (shown & 0xff00) | (sources[shown & 0x00ff][i] & 0x00ff);
			}

			x += count;
		}
	}
}
