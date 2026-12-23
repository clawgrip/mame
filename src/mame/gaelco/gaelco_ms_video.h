// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_VIDEO_H
#define MAME_GAELCO_GAELCO_MS_VIDEO_H

#pragma once

#include "screen.h"

#include <array>


// the board with the video timing and the palette of a cage (MOD 21/1, MOD 9/2 or COMP MOD-A), which the tile and
// sprite boards position their pictures from
class device_gaelco_ms_video_interface : public device_interface
{
public:
	// where the first visible pixel and line are in the screen bitmap
	u16 origin_x() const { return m_origin_x; }
	u16 origin_y() const { return m_origin_y; }
	// pixels or lines from the end of the sync pulses or the start of the horizontal blank to the first
	// visible ones, for the boards that position their pictures from those signals
	u16 hsync_to_visible() const { return m_hsync_to_visible; }
	u16 hblank_to_visible() const { return m_hblank_to_visible; }
	u16 vsync_to_visible() const { return m_vsync_to_visible; }
	// pixels by which the tilemap boards show their pictures earlier than in the cages with a GAL sync generator,
	// against the sprite board
	u8 tilemap_lead() const { return m_tilemap_lead; }

	// the palette bank, entry bits 8 and up, for the levels of the three palette lines of the cage (bits 0-2) and of the
	// fifth colour line of the pixel (bit 3)
	u8 palette_bank(u8 lines) const { return m_palette_bank[lines]; }

protected:
	device_gaelco_ms_video_interface(const machine_config &mconfig, device_t &device, u8 tilemap_lead);

	// takes the totals of a line and a frame, the first visible and the first blanked pixel and line, and the
	// first ones after the sync pulses, and checks the screen against them
	void set_timing(screen_device &screen, u32 pixel_clock, u16 htotal, u16 hvisible, u16 hblank, u16 hsync_end,
			u16 vtotal, u16 vvisible, u16 vblank, u16 vsync_end) ATTR_COLD;
	// takes them from the fuse map of a GAL20V8 sync generator, laid out as jedutil does
	void set_timing_from_gal(screen_device &screen, u32 pixel_clock, u8 const *fuses, u32 length) ATTR_COLD;

	void set_palette_bank(u8 lines, u8 bank) { m_palette_bank[lines] = bank; }
	// takes the banks from the fuse map of a GAL16V8, whose pins 13-15 give the entry bits 8-10 in the mask
	void set_palette_banks_from_gal(u8 const *fuses, u32 length, u8 mask) ATTR_COLD;

private:
	u16 m_origin_x;
	u16 m_origin_y;
	u16 m_hsync_to_visible;
	u16 m_hblank_to_visible;
	u16 m_vsync_to_visible;
	u8 const m_tilemap_lead;
	std::array<u8, 16> m_palette_bank;
};

#endif // MAME_GAELCO_GAELCO_MS_VIDEO_H
