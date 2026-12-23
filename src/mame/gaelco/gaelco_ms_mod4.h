// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD4_H
#define MAME_GAELCO_GAELCO_MS_MOD4_H

#pragma once

#include "gaelco_ms_video.h"

#include "tilemap.h"

#include <memory>


class gaelco_ms_mod4_device : public device_t, public device_gfx_interface
{
public:
	// receives the tile map entry, with code and color preset to its bits 0-11 and 12-15
	using tile_delegate = device_delegate<void (u16 data, u32 &code, u32 &color, u8 &flags)>;

	gaelco_ms_mod4_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	void set_tile_size(u8 size) { m_tile_size = size; }
	// the EPROM address lines that select the lower and right halves of 16x16 tiles
	void set_half_lines(u8 lower) { m_half_line = lower; }
	void set_planes(u8 planes) { m_planes = planes; }
	// the order of the tile map in the RAM depends on how the cage connects the board
	void set_layout(tilemap_standard_mapper mapper, u16 columns, u16 rows, u8 step = 1)
	{
		m_mapper = mapper;
		m_columns = columns;
		m_rows = rows;
		m_step = step;
	}
	template <typename F> void set_layout(F &&callback, const char *name, u16 columns, u16 rows)
	{
		m_mapper = TILEMAP_STANDARD_COUNT;
		m_mapper_cb.set(std::forward<F>(callback), name);
		m_columns = columns;
		m_rows = rows;
		m_step = 1;
	}
	// the board with the video timing, which the scroll counters follow, and the palette
	template <typename T> void set_video_board(T &&tag) { set_palette(tag); m_video.set_tag(std::forward<T>(tag)); }
	// the palette line of the cage that the board pulls low, none if not set
	void set_palette_line(u8 line) { m_palette_lines = 0x0f & ~(1 << line); }
	// added to the scroll for the games whose pictures the fitted positions don't explain
	void set_scroll_correction(int x, int y) { m_scroll_correction_x = x; m_scroll_correction_y = y; }
	// boards without the front pen PROM: the pens drawn in front for the colours in the mask
	void set_front_pens(u16 colors, u16 pens) { m_front_colors = colors; m_front_pens = pens; }
	// for games that split the tile map entry differently
	template <typename... T> void set_tile_callback(T &&... args) { m_tile_cb.set(std::forward<T>(args)...); }

	// the address line that selects the code or attribute byte of an entry for 8-bit hosts, and its level for the attribute
	void set_byte_line(u8 line, u8 attr_level = 1) { m_byte_line = line; m_attr_level = attr_level; }

	u16 vram_r(offs_t offset);
	void vram_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	u8 vram8_r(offs_t offset);
	void vram8_w(offs_t offset, u8 data);

	// the X and Y scroll registers as words, or as bytes in the order X low, X high, Y low and Y high
	void scroll_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	void scroll8_w(offs_t offset, u8 data) { scroll_w(BIT(offset, 1), data * 0x0101, BIT(offset, 0) ? 0xff00 : 0x00ff); }
	// the same bytes for 16-bit hosts, the low ones on D8-D15
	void scroll_swapped_w(offs_t offset, u16 data, u16 mem_mask = ~0) { scroll_w(offset, swapendian_int16(data), swapendian_int16(mem_mask)); }
	u16 scrollx() const { return m_scroll[0]; }
	u16 scrolly() const { return m_scroll[1]; }

	void mark_all_dirty() { m_tilemap->mark_all_dirty(); }
	// for the games that keep the scroll values in RAM
	void set_scroll_rows(u32 rows) { m_tilemap->set_scroll_rows(rows); }
	void set_scrollx(int which, int value) { m_tilemap->set_scrollx(which, value + m_scroll_base_x); }
	void set_scrollx(int value) { m_tilemap->set_scrollx(value + m_scroll_base_x); }
	void set_scrolly(int value) { m_tilemap->set_scrolly(value + m_scroll_base_y); }
	// the highest pen is transparent, the layer at the back needs TILEMAP_DRAW_OPAQUE
	void draw(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u32 flags = 0, u8 priority = 0);

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

private:
	// the entry and the byte an 8-bit host addresses
	offs_t entry(offs_t offset) const { return BIT(offset, 0, m_byte_line) | ((offset >> (m_byte_line + 1)) << m_byte_line); }
	bool attribute(offs_t offset) const { return BIT(offset, m_byte_line) == m_attr_level; }

	TILE_GET_INFO_MEMBER(get_tile_info);

	required_region_ptr<u8> m_rom;
	optional_region_ptr<u8> m_prom;
	optional_device<device_gaelco_ms_video_interface> m_video;
	memory_share_creator<u16> m_ram;
	tile_delegate m_tile_cb;
	tilemap_mapper_delegate m_mapper_cb;

	std::unique_ptr<u8[]> m_tiles;
	tilemap_t *m_tilemap;

	u8 m_tile_size;
	u8 m_half_line;
	u8 m_planes;
	tilemap_standard_mapper m_mapper;
	u16 m_columns;
	u16 m_rows;
	u8 m_step;
	u8 m_byte_line;
	u8 m_attr_level;
	u8 m_palette_lines;
	u16 m_front_colors;
	u16 m_front_pens;
	int m_scroll_correction_x;
	int m_scroll_correction_y;
	int m_scroll_base_x;
	int m_scroll_base_y;

	u16 m_scroll[2];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD4, gaelco_ms_mod4_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD4_H
