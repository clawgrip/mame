// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 51 sprite board

    Line buffer logic, four EPROM sockets (or a MODULAR SYSTEM 2 MOD 5/1 ROM
    board on top), an 82S129 PROM (IC10), 502 in every known set, and a
    GAL16V8 (IC46, 503) or a PAL16R6 with the same logic (P0503). The board
    inverts the EPROM pixels. Four 1K x 4 RAMs (IC1, IC2, IC18, IC19) hold
    the sprite list: 2 KB on every board seen.

    The PROM decides which pixels are written into the line buffer: its
    outputs are all low for pen 15 (0 in the EPROMs) in all 16 rows.

    The sprite list has 4 bytes for each 16x16 sprite: code bits 0-7, Y,
    X bits 0-7 and attributes, and on most boards a colour byte for each
    sprite: 0x200 bytes after a list of 128 sprites, or 0x400 bytes after
    one of 256 on some boards. Iron Balls' list has 256 sprites in two
    halves 0x400 bytes apart, with the colour bytes 0x200 bytes after each,
    and Cabal's 256 sprites and no colour bytes. Which attribute and colour
    bits give the other code bits, the flips, X bit 8 and the palette changes
    from game to game, also between games with the same board (flip X is bit
    5 on Double Dragon and bit 4 on Gryzor), so it probably goes through each
    game's EPROM sub board. The drivers give it, deduced from the programs
    and the original games.

    Entry 0 isn't drawn: every program writes its X on purpose (at boot or
    every frame), and the line buffer starts from it. Fitted to the games,
    with no schematics: a sprite appears X - X0 - (pixels from the start of
    the horizontal blank to the first visible pixel) + 2 pixels right of the
    first visible pixel, and its top line is 241 - Y lines after the end of
    the vertical sync pulse, the lines the MOD 4 boards count from: 225 - Y
    lines below the first visible line with vertical PROM 202, 233 - Y with
    205, where the entries some programs park at Y 0xf8 show their last row
    on the first visible line. The lines count modulo 256, as the bottom of
    Secret Agent's title shows. With horizontal PROMs 201, 206, 210 and 211
    this matches the original games within a pixel horizontally and 2 lines
    vertically on Bad Lands, Black Tiger, Blood Bros., Cabal, Double Dragon,
    Fighting Fantasy, Gryzor, Raiden, Secret Agent, Shadow Warriors and
    Toki, and vertically on Dragon Ninja and on Automat against Robocop,
    whose programs write X origins 3 and 4 lower than Fighting Fantasy's
    and put the sprites that many pixels further right. With PROM 204 it
    matches Legend of Hero Tonma exactly and Power Spikes within the same
    margins, which its driver corrects, but not Last Duel, whose driver sets
    corrections like Twin Cobra's (207). With vertical PROM 203 the pictures
    of all the boards sit a line higher (see gaelco_ms_mod21.cpp).
    In the cages with a GAL sync generator, whose pin 17 is the vertical
    sync of the boards (see gaelco_ms_video.cpp), it gives the positions
    fitted for Gals Panic exactly, and aligns the sprites with the tile
    layers as a real Iron Balls board does, as the original games do on Big
    Karnak, Splash and World Rally, and within 2 pixels on Euro League. The
    lower entries are drawn over the higher ones.

    The line buffer keeps the pixel of the lowest entry, and the tilemap
    board can put it behind a tile layer: IC9 of the MOD 7 board mixes them
    (see gaelco_ms_mod7.cpp). With other tilemap boards, drivers can give the
    priority mask of each entry and draw the tile layers into the screen
    priority bitmap first, so a sprite behind a layer also hides the higher
    entries there.

    TODO:
    - what drives PROM address bits 4-7
    - which attribute and colour lines are fixed on the board
    - the position constants, measured on a board
    - whether the list RAM repeats over the rest of the CPU board's window

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod51.h"

#include <algorithm>


namespace {

// each EPROM gives a bitplane, the right half of a sprite follows the 16 rows of the left half
constexpr gfx_layout sprite_layout =
{
	16, 16,
	RGN_FRAC(1, 1),
	4,
	{ STEP4(0, 8) },
	{ STEP8(0, 1), STEP8(16 * 32, 1) },
	{ STEP16(0, 32) },
	16 * 16 * 4
};

GFXDECODE_START( gfx_mod51 )
	GFXDECODE_DEVICE( DEVICE_SELF, 0, sprite_layout, 0, 16 )
GFXDECODE_END

} // anonymous namespace


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD51, gaelco_ms_mod51_device, "gaelco_ms_mod51", "Gaelco Modular System MOD 51 sprite board")


ROM_START( gaelco_ms_mod51 )
	ROM_REGION( 0x100, "prom", 0 )
	ROM_LOAD( "mod_51_p0502_82s129.ic10", 0x000, 0x100, CRC(15085e44) SHA1(646e7100fcb112594023cf02be036bd3d42cc13c) )

	ROM_REGION( 0x117, "pld", 0 )
	ROM_LOAD( "51_503_gal16v8.ic46", 0x000, 0x117, CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) )
ROM_END


gaelco_ms_mod51_device::gaelco_ms_mod51_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD51, tag, owner, clock),
	device_gfx_interface(mconfig, *this, gfx_mod51),
	device_gaelco_ms_board_interface(mconfig, *this),
	m_prom(*this, "prom"),
	m_video(*this, finder_base::DUMMY_TAG),
	m_ram(*this, "ram", 0x800, ENDIANNESS_LITTLE),
	m_sprite_cb(*this),
	m_priority_cb(*this),
	m_transmask(0),
	m_palette_lines(0x0f),
	m_entries(128),
	m_color_offset(0x200),
	m_x_bit8(true),
	m_correction_x(0),
	m_correction_y(0),
	m_x_delta(0),
	m_y_base(0),
	m_origin_x(0),
	m_origin_y(0)
{
}

const tiny_rom_entry *gaelco_ms_mod51_device::device_rom_region() const
{
	return ROM_NAME( gaelco_ms_mod51 );
}

void gaelco_ms_mod51_device::device_start()
{
	if (!m_video->device().started())
		throw device_missing_dependencies();

	decode_gfx();
	gfx(0)->set_colorbase(m_video->palette_bank(m_palette_lines) << 8);

	// the pixel is on address bits 0-3
	m_transmask = 0;
	for (u32 pen = 0; pen < 16; pen++)
	{
		if (!(m_prom[pen] & 0x0f))
			m_transmask |= 1 << pen;
	}

	m_sprite_cb.resolve();
	m_priority_cb.resolve();

	m_x_delta = m_video->hblank_to_visible() - 2;
	m_y_base = 241 - m_video->vsync_to_visible();
	m_origin_x = m_video->origin_x();
	m_origin_y = m_video->origin_y();
}


void gaelco_ms_mod51_device::board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	offs_t const last = std::min<offs_t>(end, start + 0x7ff);
	if (space.data_width() == 16)
	{
		space.install_readwrite_handler(start, last,
				read16sm_delegate(*this, FUNC(gaelco_ms_mod51_device::list_r)), write16s_delegate(*this, FUNC(gaelco_ms_mod51_device::list_w)));
	}
	else
	{
		space.install_readwrite_handler(start, last,
				read8sm_delegate(*this, FUNC(gaelco_ms_mod51_device::list8_r)), write8sm_delegate(*this, FUNC(gaelco_ms_mod51_device::list8_w)));
	}
}

u16 gaelco_ms_mod51_device::list_r(offs_t offset)
{
	return (list8_r(offset << 1) << 8) | list8_r((offset << 1) | 1);
}

void gaelco_ms_mod51_device::list_w(offs_t offset, u16 data, u16 mem_mask)
{
	if (ACCESSING_BITS_8_15)
		list8_w(offset << 1, data >> 8);
	if (ACCESSING_BITS_0_7)
		list8_w((offset << 1) | 1, data & 0xff);
}

u8 gaelco_ms_mod51_device::list8_r(offs_t offset)
{
	return m_ram[offset & 0x7ff];
}

void gaelco_ms_mod51_device::list8_w(offs_t offset, u8 data)
{
	m_ram[offset & 0x7ff] = data;
}


void gaelco_ms_mod51_device::entry(u32 index, u32 &code, u32 &color, bool &flipx, bool &flipy, u16 &x, u8 &y, u32 &pmask) const
{
	// the colour bytes take RAM address line A9 or A10, and bit 7 of the entry number the other one
	u8 const *const data = &m_ram[((index & 0x7f) << 2) | (BIT(index, 7) << ((m_color_offset == 0x200) ? 10 : 9))];
	u8 const attr = data[3];
	u8 const color_byte = m_color_offset ? data[m_color_offset] : 0;
	bool x8 = false;

	code = data[0];
	y = data[1];
	color = color_byte & 0x0f;
	flipx = flipy = false;
	m_sprite_cb(attr, color_byte, code, color, flipx, flipy, x8);
	x = data[2] | (u16(x8) << 8);
	pmask = m_priority_cb.isnull() ? 0 : m_priority_cb(attr, color_byte);
}

void gaelco_ms_mod51_device::draw(bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	draw_list(bitmap, cliprect, nullptr);
}

void gaelco_ms_mod51_device::draw(bitmap_ind16 &bitmap, const rectangle &cliprect, bitmap_ind8 &priority)
{
	draw_list(bitmap, cliprect, &priority);
}

void gaelco_ms_mod51_device::draw_list(bitmap_ind16 &bitmap, const rectangle &cliprect, bitmap_ind8 *priority)
{
	u16 const xmask = m_x_bit8 ? 0x1ff : 0x0ff;
	u32 code, color, pmask;
	bool flipx, flipy;
	u16 x;
	u8 y;

	// the line buffer address of the first visible pixel
	entry(0, code, color, flipx, flipy, x, y, pmask);
	u16 const origin = (x + m_x_delta) & xmask;

	// against the tile layers the lowest entry goes first and keeps its pixels
	for (u32 i = 1; i < m_entries; i++)
	{
		u32 const index = priority ? i : (m_entries - i);
		entry(index, code, color, flipx, flipy, x, y, pmask);
		int sx = (x - origin + m_correction_x) & xmask;
		int const sy = m_origin_y + m_y_base - y + m_correction_y;

		// with X bit 8 partly off the left edge, without it wrapped around within 256 pixels
		if (m_x_bit8 && (sx >= 0x1f0))
			sx -= 0x200;
		for (int wrap = 0; wrap < (m_x_bit8 ? 1 : 2); wrap++)
		{
			int const dx = m_origin_x + sx - (wrap << 8);
			for (int dy = sy; dy <= cliprect.bottom(); dy += 256)
			{
				if (priority)
					gfx(0)->prio_transmask(bitmap, cliprect, code, color, flipx, flipy, dx, dy, *priority, pmask, m_transmask);
				else
					gfx(0)->transmask(bitmap, cliprect, code, color, flipx, flipy, dx, dy, m_transmask);
			}
		}
	}
}
