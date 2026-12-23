// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System video timing and palette banks

    One board of each cage generates the video timing and has the palette:
    the MOD 21/1 in the earlier cages, the MOD 9/2 ("SYSTEM 2") in the later
    ones and the COMP MOD-A in Gals Panic's. The tile and sprite boards
    position their pictures from its sync and blanking signals.

    Three lines of the cage choose the palette bank, entry bits 8 and up.
    Each tile and sprite board pulls one of them low for its pixels, or none,
    and the MOD 7 does it with pins 13, 14 and 15 of its IC9. On the MOD 21/1
    board a 74LS148 priority encoder (IC23) turns the first line that is low
    into bank 0, 1 or 2, or gives bank 3. On the others it is a GAL16V8, IC42
    on the MOD 9/2, labelled 91 and the game code, and IC47 on the COMP
    MOD-A, labelled a-147. Deduced from their equations and from the colours
    the programs write for each board: pins 5, 18 and 17 take the lines, pin
    3 the fifth colour line of the pixel (only used by Big Karnak's) and pins
    13, 14 and 15 give entry bits 8, 9 and 10; pin 14 of the COMP MOD-A's is
    always high, and those colours have bit 9 clear.

    The MOD 21/1 board takes the video timing from two PROMs, and the others
    from a GAL20V8 sync generator: IC18 on the MOD 9/2, labelled 92 and the
    game code, and IC8 on the COMP MOD-A, labelled a-247.

    The GAL decodes counters clocked by a crystal divided by 4 into the
    blanking and the composite sync, and clears the counters at the end of
    each line and frame. The dumped GALs differ only in where they blank,
    sync and clear the counters. Deduced from them and from the games:
    - pins 2-6 take horizontal counter bits 8-4, pin 7 vertical bit 8,
      pins 8-11 vertical bits 7-4 and pin 14 vertical bit 3
    - pin 22 clears the horizontal counter and pin 20 the vertical one, as
      soon as they go high
    - pin 18 is the blanking and pin 19 the composite sync
    - pin 17 is low from line 256 to the end of the frame, and on Big
      Karnak's, Splash's and World Rally's GALs for lines 0-7 too; the tile
      and sprite boards count lines from its end, as they do from the end
      of the vertical sync pulse in the MOD 21/1 cages (the sprites fit the
      games within 2 lines with it, not with pin 19)

    TODO:
    - what puts the sprites in front of tile boards whose palette line goes
      before theirs, on Bad Lands, Dragon Ninja, Raiden and Twin Cobra
    - pin 21, H6 inverted here: it makes Big Karnak's lines 448 pixels long,
      what its sprites fit, and doesn't change the other games
    - pin 23, high here: Euro League's horizontal sync moves with it
    - what pins 15 and 16 do

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_video.h"

#include "gaelco_ms_gal.h"

#include <vector>


namespace {

// the longest run of set entries, which can wrap around the end: its first entry and the first one after it
bool longest_run(std::vector<bool> const &bits, u16 &start, u16 &end)
{
	u16 const size = bits.size();
	u16 longest = 0;
	start = end = 0;
	for (u16 i = 0; i < size; i++)
	{
		if (bits[i] && !bits[(i ? i : size) - 1])
		{
			u16 length = 0;
			while ((length < size) && bits[(i + length) % size])
				length++;
			if (length > longest)
			{
				longest = length;
				start = i;
				end = (i + length) % size;
			}
		}
	}
	return longest && (longest < size);
}

} // anonymous namespace


device_gaelco_ms_video_interface::device_gaelco_ms_video_interface(const machine_config &mconfig, device_t &device, u8 tilemap_lead) :
	device_interface(device, "gaelco_ms_video"),
	m_origin_x(0),
	m_origin_y(0),
	m_hsync_to_visible(0),
	m_hblank_to_visible(0),
	m_vsync_to_visible(0),
	m_tilemap_lead(tilemap_lead),
	m_palette_bank{ }
{
}


void device_gaelco_ms_video_interface::set_timing(screen_device &screen, u32 pixel_clock, u16 htotal, u16 hvisible,
		u16 hblank, u16 hsync_end, u16 vtotal, u16 vvisible, u16 vblank, u16 vsync_end)
{
	m_hsync_to_visible = (hvisible + htotal - hsync_end) % htotal;
	m_hblank_to_visible = (hvisible + htotal - hblank) % htotal;
	m_vsync_to_visible = (vvisible + vtotal - vsync_end) % vtotal;

	// the visible area of the screen starts at the first visible pixel and line
	u16 const width = (hblank + htotal - hvisible) % htotal;
	u16 const height = (vblank + vtotal - vvisible) % vtotal;
	rectangle const &visarea = screen.visible_area();
	m_origin_x = visarea.left();
	m_origin_y = visarea.top();
	if ((screen.clock() != pixel_clock) || (screen.width() != htotal) || (screen.height() != vtotal) ||
			(visarea.width() != width) || (visarea.height() != height))
	{
		fatalerror("%s: the screen doesn't match the video timing, set_raw(%u, %u, hbend, hbend + %u, %u, vbend, vbend + %u)\n",
				device().tag(), pixel_clock, htotal, width, vtotal, height);
	}
}

void device_gaelco_ms_video_interface::set_timing_from_gal(screen_device &screen, u32 pixel_clock, u8 const *fuses,
		u32 length)
{
	gaelco_ms_gal gal(gaelco_ms_gal::type::GAL20V8_REGISTERED, fuses, length, make_bitmask<u32>(8) << 15, device().tag());

	// the counter bits on the GAL inputs, see the TODO for pins 21 and 23
	auto const inputs = [] (u16 h, u16 v) -> u32
	{
		return (u32(bitswap<5>(h, 4, 5, 6, 7, 8)) << 2) | (u32(bitswap<5>(v, 4, 5, 6, 7, 8)) << 7) | (u32(BIT(v, 3)) << 14) |
				(u32(BIT(~h, 6)) << 21) | (1U << 23);
	};

	// run the counters for three frames and keep pins 18 (bit 0), 19 (bit 1) and 17 (bit 2) of the last one, by
	// counter values
	std::vector<u8> frame(512 * 512, 0xff);
	u16 h = 0, v = 0;
	u32 frames = 0;
	for (u32 step = 0; (frames < 3) && (step < 4 * 512 * 512); step++)
	{
		if (frames == 2)
		{
			u32 const levels = gal.pins(inputs(h, v));
			frame[v * 512 + h] = BIT(levels, 18) | (BIT(levels, 19) << 1) | (BIT(levels, 17) << 2);
		}
		gal.clock(inputs(h, v));
		h = (h + 1) & 0x1ff;
		if (BIT(gal.pins(inputs(h, v)), 22))
			h = 0;
		if (!h)
			v = (v + 1) & 0x1ff;
		if (v && BIT(gal.pins(inputs(h, v)), 20))
		{
			v = 0;
			frames++;
		}
	}

	// a whole line with the most visible pixels, the signals active low: a registered clear of the vertical counter
	// leaves line 0 a pixel short
	u16 line = 0, width = 0, htotal = 0;
	for (u16 y = 0; y < 512; y++)
	{
		u16 visible = 0, total = 0;
		for (u16 x = 0; x < 512; x++)
		{
			u8 const signals = frame[y * 512 + x];
			if (signals != 0xff)
			{
				total++;
				visible += BIT(signals, 0);
			}
		}
		if ((visible > width) || ((visible == width) && (total > htotal)))
		{
			line = y;
			width = visible;
			htotal = total;
		}
	}
	std::vector<bool> visible(htotal), sync(htotal);
	for (u16 x = 0; x < htotal; x++)
	{
		visible[x] = BIT(frame[line * 512 + x], 0);
		sync[x] = !BIT(frame[line * 512 + x], 1);
	}
	u16 hvisible, hblank, hsync, hsync_end;
	if (!width || !longest_run(visible, hvisible, hblank) || !longest_run(sync, hsync, hsync_end))
		fatalerror("%s: the GAL doesn't blank or sync the lines\n", device().tag());

	// down the middle of the visible area, with the vertical sync of the tile and sprite boards
	u16 const middle = (hvisible + width / 2) % htotal;
	u16 vtotal = 0;
	while ((vtotal < 512) && (frame[vtotal * 512 + middle] != 0xff))
		vtotal++;
	visible.resize(vtotal);
	sync.resize(vtotal);
	for (u16 y = 0; y < vtotal; y++)
	{
		visible[y] = BIT(frame[y * 512 + middle], 0);
		sync[y] = !BIT(frame[y * 512 + middle], 2);
	}
	u16 vvisible, vblank, vsync, vsync_end;
	if (!longest_run(visible, vvisible, vblank) || !longest_run(sync, vsync, vsync_end))
		fatalerror("%s: the GAL doesn't blank or sync the frames\n", device().tag());

	set_timing(screen, pixel_clock, htotal, hvisible, hblank, hsync_end, vtotal, vvisible, vblank, vsync_end);
}


void device_gaelco_ms_video_interface::set_palette_banks_from_gal(u8 const *fuses, u32 length, u8 mask)
{
	gaelco_ms_gal const gal(gaelco_ms_gal::type::GAL16V8_COMPLEX, fuses, length, make_bitmask<u32>(3) << 13, device().tag());
	for (u32 lines = 0; lines < m_palette_bank.size(); lines++)
	{
		u32 const pins = gal.pins((BIT(lines, 0) << 5) | (BIT(lines, 1) << 18) | (BIT(lines, 2) << 17) | (BIT(lines, 3) << 3));
		m_palette_bank[lines] = BIT(pins, 13, 3) & mask;
	}
}
