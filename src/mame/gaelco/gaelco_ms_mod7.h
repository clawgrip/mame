// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD7_H
#define MAME_GAELCO_GAELCO_MS_MOD7_H

#pragma once

#include "tilemap.h"

#include <array>


class gaelco_ms_mod7_device : public device_t
{
public:
	// receives the code and attribute words of a tile, with code, color and flags preset as the MOD 7/4 boards take
	// them: the code word, attribute bits 0-4 and flip X and Y in attribute bits 6 and 7
	using tile_delegate = device_delegate<void (u16 code_word, u16 attr_word, u32 &code, u32 &color, u8 &flags, u8 &category)>;

	gaelco_ms_mod7_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	// the graphics of the MOD 8 board, decoded by the driver
	template <typename T> void set_gfxdecode(T &&tag) { m_gfxdecode.set_tag(std::forward<T>(tag)); }

	// a layer: its graphics element, tile size and tile map size
	void set_layer(unsigned layer, u8 gfx, u8 tile_size, u16 columns, u16 rows);
	template <typename F> void set_layer_mapper(unsigned layer, F &&callback, const char *name) { m_layer[layer].mapper_cb.set(std::forward<F>(callback), name); }
	// where the code and attribute words of tile n are: a RAM area and the word offset of tile 0, every step words
	void set_layer_ram(unsigned layer, u8 code_area, offs_t code_offset, u8 attr_area, offs_t attr_offset, u8 step);
	// the registers the scroll counters load (-1 for none) and the map pixel and line at the first visible ones when
	// they hold 0; the counters run against the register values
	void set_layer_scroll(unsigned layer, int xreg, int yreg, int x, int y);
	void set_layer_transparent_pen(unsigned layer, int pen) { m_layer[layer].transparent_pen = pen; }
	template <typename... T> void set_tile_callback(unsigned layer, T &&... args) { m_layer[layer].tile_cb.set(std::forward<T>(args)...); }

	// the three RAM areas the CPU board selects, and the eight registers
	template <unsigned Area> u16 ram_r(offs_t offset) { return read_ram(Area, offset); }
	template <unsigned Area> void ram_w(offs_t offset, u16 data, u16 mem_mask = ~0) { write_ram(Area, offset, data, mem_mask); }
	u16 read_ram(unsigned area, offs_t offset) const { return m_ram[area][offset & (AREA_WORDS - 1)]; }
	void write_ram(unsigned area, offs_t offset, u16 data, u16 mem_mask = ~0);
	u16 regs_r(offs_t offset) { return m_regs[offset]; }
	void regs_w(offs_t offset, u16 data, u16 mem_mask = ~0) { COMBINE_DATA(&m_regs[offset]); }
	u16 reg(unsigned which) const { return m_regs[which]; }

	void draw(unsigned layer, screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u32 flags = 0, u8 priority = 0);

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

private:
	static constexpr unsigned AREA_WORDS = 0x1000;

	struct layer_config
	{
		layer_config(device_t &owner) : tile_cb(owner), mapper_cb(owner) { }

		tile_delegate tile_cb;
		tilemap_mapper_delegate mapper_cb;
		tilemap_t *tilemap = nullptr;
		int gfx = -1;
		u8 tile_size = 8;
		u16 columns = 0;
		u16 rows = 0;
		u8 code_area = 0;
		offs_t code_offset = 0;
		u8 attr_area = 0;
		offs_t attr_offset = 0;
		u8 step = 1;
		int xreg = -1;
		int yreg = -1;
		int x = 0;
		int y = 0;
		int transparent_pen = -1;
	};

	template <unsigned Layer> TILE_GET_INFO_MEMBER(get_tile_info);
	void mark_dirty(unsigned area, offs_t offset);

	required_device<gfxdecode_device> m_gfxdecode;
	memory_share_array_creator<u16, 3> m_ram;
	std::array<layer_config, 3> m_layer;
	u16 m_regs[8];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD7, gaelco_ms_mod7_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD7_H
