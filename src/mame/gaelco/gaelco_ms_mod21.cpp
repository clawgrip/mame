// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System MOD 21/1 board

    Video timing and palette: a crystal, two 82S129 timing PROMs (IC4
    horizontal, IC12 vertical), the palette RAM, three UM2148 for 1024
    entries of 12 bits that the CPU sees as a green and red byte and a blue
    byte, selected by A10, and a 74LS148 (IC23) that gives the two highest
    bits of the entry, see gaelco_ms_video.cpp.

    The pixel clock is the crystal divided by 4 and each PROM entry lasts two
    pixels or two lines. The entry with bit 3 set is the last one, bit 2 is
    the sync and the picture is blanked by bit 0 of the horizontal PROM and
    bit 1 of the vertical one. Bit 1 of the horizontal PROM opens the window
    in which the other boards fetch their pixels, two entries before the
    visible area. Bit 0 of the vertical PROM pulses 16 times per frame, or 8
    on PROM 203. The drivers configure the screen with this timing, and the
    device checks it against the PROMs.

    The other boards position their pictures from these signals: the MOD 4
    boards count from the end of the sync pulses and the MOD 51 board from
    the start of the horizontal blank. There are no schematics; this fits
    what the games write (see those devices). Against the sprite board, the
    tile layers come out 3 pixels earlier than in the cages with a GAL sync
    generator. This is fitted to the MOD 7 boards: to the three layers of
    Shadow Warriors, whose program spaces their scroll registers as the
    SYSTEM 2 programs do, and to the layer on registers 2-3 of Toki,
    Automat and Legend of Hero Tonma. The MOD 4 boards are assumed to do
    the same.

    Known PROMs (the labels sometimes have a P0 prefix), total and visible
    pixels or lines:
    201  horizontal  320  256  20 MHz  Black Tiger, Cabal, Double Dragon, Dragon Ninja,
                                       Fighting Fantasy, Secret Agent, Shadow Warriors,
                                       Slap Fight, Toki
    204  horizontal  450  356  28 MHz  Last Duel, Legend of Hero Tonma, Power Spikes
    206  horizontal  384  280  24 MHz  Gryzor
    207  horizontal  384  320  24 MHz  Twin Cobra
    210  horizontal  450  338          Bad Lands
    211  horizontal  384  256  24 MHz  Blood Bros., Raiden
    202  vertical    266  224          Black Tiger, Blood Bros., Cabal, Gryzor, Raiden,
                                       Shadow Warriors, Toki
    203  vertical    266  224          Last Duel, Slap Fight
    205  vertical    266  240          Bad Lands, Double Dragon, Dragon Ninja, Fighting Fantasy,
                                       Power Spikes (labelled 209), Secret Agent, Twin Cobra
    209  vertical    278  256          Legend of Hero Tonma

    The pictures of the games with vertical PROM 203 sit a line higher than
    the positions of the other boards give. No PROM entry explains a single
    line, as each lasts two, so their drivers set it.

    TODO:
    - what uses bit 0 of the vertical PROM. It could be the interrupt of the
      MOD 1 boards without the M5205: it's within 6 % of the rate that gives
      Black Tiger, Gryzor and Twin Cobra the tempo of the original games, but
      Slap Fight would play 30 % too fast
    - why the tile layers come out earlier than in the other cages, and why
      vertical PROM 203 moves the pictures a line

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_mod21.h"

#include <algorithm>
#include <bit>


namespace {

// pixels by which the tile layers come out earlier than in the cages with a GAL sync generator, fitted
constexpr u8 TILEMAP_LEAD = 3;

} // anonymous namespace


DEFINE_DEVICE_TYPE(GAELCO_MS_MOD21, gaelco_ms_mod21_device, "gaelco_ms_mod21", "Gaelco Modular System MOD 21/1 board")


gaelco_ms_mod21_device::gaelco_ms_mod21_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, GAELCO_MS_MOD21, tag, owner, clock),
	device_palette_interface(mconfig, *this),
	device_gaelco_ms_video_interface(mconfig, *this, TILEMAP_LEAD),
	device_gaelco_ms_board_interface(mconfig, *this),
	m_screen(*this, finder_base::DUMMY_TAG),
	m_prom(*this, DEVICE_SELF),
	m_vertical_correction(0),
	m_palette_ram{ }
{
}

void gaelco_ms_mod21_device::device_start()
{
	// the horizontal PROM is at 0x000 and the vertical one at 0x100, two pixels or lines per entry
	u16 const hentries = entries(0x000);
	u16 const ventries = entries(0x100);

	u16 hvisible, hblank, hsync, hsync_end, vvisible, vblank, vsync, vsync_end;
	low_run(0x000, hentries, 0, hvisible, hblank);
	low_run(0x000, hentries, 2, hsync, hsync_end);
	low_run(0x100, ventries, 1, vvisible, vblank);
	low_run(0x100, ventries, 2, vsync, vsync_end);

	// the boards count their lines from the end of the vertical sync pulse, so a correction moves it earlier
	u16 const vtotal = ventries * 2;
	set_timing(*m_screen, clock() / 4, hentries * 2, hvisible * 2, hblank * 2, hsync_end * 2,
			vtotal, vvisible * 2, vblank * 2, (vsync_end * 2 + vtotal - m_vertical_correction) % vtotal);

	// the priority encoder
	for (u32 lines = 0; lines < 16; lines++)
		set_palette_bank(lines, std::min(std::countr_one(lines), 3));

	save_item(NAME(m_palette_ram));
}

u32 gaelco_ms_mod21_device::palette_entries() const noexcept
{
	return 0x400;
}

void gaelco_ms_mod21_device::board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	if (space.data_width() == 16)
	{
		space.install_readwrite_handler(start, start + 0x7ff,
				read16sm_delegate(*this, FUNC(gaelco_ms_mod21_device::palette_r)), write16s_delegate(*this, FUNC(gaelco_ms_mod21_device::palette_w)));
	}
	else
	{
		// the decoder can give other uses to a part of the RAM area
		offs_t const base = start & 0x7ff;
		space.install_readwrite_handler(start, end,
				read8sm_delegate(*this, [this, base] (offs_t offset) -> u8 { return palette8_r(base + offset); }, "palette8_r"),
				write8sm_delegate(*this, [this, base] (offs_t offset, u8 data) { palette8_w(base + offset, data); }, "palette8_w"));
	}
}


u16 gaelco_ms_mod21_device::entries(offs_t base) const
{
	for (u16 i = 0; i < 0x100; i++)
	{
		if (BIT(m_prom[base + i], 3))
			return i + 1;
	}
	fatalerror("%s: no last entry in the timing PROM at %03x\n", tag(), base);
}

void gaelco_ms_mod21_device::low_run(offs_t base, u16 entries, u8 bit, u16 &start, u16 &end) const
{
	// a single run of entries with the bit low, which can wrap around the end
	u32 runs = 0;
	start = end = 0;
	for (u16 i = 0; i < entries; i++)
	{
		bool const low = !BIT(m_prom[base + i], bit);
		bool const previous_low = !BIT(m_prom[base + (i ? i : entries) - 1], bit);
		if (low && !previous_low)
		{
			start = i;
			runs++;
		}
		else if (!low && previous_low)
		{
			end = i;
		}
	}
	if (runs != 1)
		fatalerror("%s: bit %d isn't low in a single run in the timing PROM at %03x\n", tag(), bit, base);
}


u16 gaelco_ms_mod21_device::palette_r(offs_t offset)
{
	return (palette8_r(offset << 1) << 8) | palette8_r((offset << 1) | 1);
}

void gaelco_ms_mod21_device::palette_w(offs_t offset, u16 data, u16 mem_mask)
{
	if (ACCESSING_BITS_8_15)
		palette8_w(offset << 1, data >> 8);
	if (ACCESSING_BITS_0_7)
		palette8_w((offset << 1) | 1, data & 0xff);
}

u8 gaelco_ms_mod21_device::palette8_r(offs_t offset)
{
	return m_palette_ram[offset & 0x7ff];
}

void gaelco_ms_mod21_device::palette8_w(offs_t offset, u8 data)
{
	m_palette_ram[offset & 0x7ff] = data;
	update_pen(offset & 0x3ff);
}

void gaelco_ms_mod21_device::update_pen(offs_t entry)
{
	// red in the low half of the green and red byte, green in the high half, blue in the low half of the blue byte
	u8 const green_red = m_palette_ram[entry];
	u8 const blue = m_palette_ram[0x400 + entry];
	set_pen_color(entry, pal4bit(green_red), pal4bit(green_red >> 4), pal4bit(blue));
}
