// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD7_H
#define MAME_GAELCO_GAELCO_MS_MOD7_H

#pragma once

#include "gaelco_ms_mod8.h"
#include "gaelco_ms_timing.h"

#include "tilemap.h"

#include <array>
#include <vector>


class gaelco_ms_mod7_device : public device_t
{
public:
	gaelco_ms_mod7_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	// the board with the EPROMs and the one that generates the video timing
	template <typename T> void set_mod8(T &&tag) { m_mod8.set_tag(std::forward<T>(tag)); }
	template <typename T> void set_timing(T &&tag) { m_timing.set_tag(std::forward<T>(tag)); }
	// the word address line that drives the RAM line of IC44 pin 15, which the CPU board keeps high if there is none
	void set_ram_line(int line) { m_ram_line = line; }

	// layers 0, 1 and 2 scroll with registers 0-1, 2-3 and 6-7; the correction is for the ones that the video timing
	// doesn't place right
	void set_scroll_correction(unsigned layer, int x) { m_layer[layer].scroll_x = x; }
	void set_layer_color_base(unsigned layer, u16 base) { m_layer[layer].color_base = base; }
	void set_layer_transparent_pen(unsigned layer, int pen) { m_layer[layer].transparent_pen = pen; }
	// on the SYSTEM 2 cages IC9 also mixes layer 0 with the sprites, and gives its transparent pens
	void set_sprite_mixer() { m_sprite_mixer = true; }

	// the three RAM areas the CPU board selects, and the eight registers
	template <unsigned Area> u16 ram_r(offs_t offset) { return read_ram(Area, offset); }
	template <unsigned Area> void ram_w(offs_t offset, u16 data, u16 mem_mask = ~0) { write_ram(Area, offset, data, mem_mask); }
	u16 read_ram(unsigned area, offs_t offset) const { return m_ram[ram_address(area, offset)]; }
	void write_ram(unsigned area, offs_t offset, u16 data, u16 mem_mask = ~0);
	u16 regs_r(offs_t offset) { return m_regs[offset]; }
	void regs_w(offs_t offset, u16 data, u16 mem_mask = ~0) { COMBINE_DATA(&m_regs[offset]); }
	u16 reg(unsigned which) const { return m_regs[which]; }

	// the tiles with the priority line active are in category 1
	void draw(unsigned layer, screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u32 flags = 0, u8 priority = 0);
	// with the sprite mixer: the pixels of layer 0 that IC9 shows over the sprites whose priority line is high, with
	// this value in the priority bitmap
	void draw_over_sprites(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, u8 priority);

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

private:
	static constexpr unsigned RAM_WORDS = 0x8000;

	struct layer_data
	{
		int scroll_x = 0;
		u16 color_base = 0;
		int transparent_pen = -1;

		tilemap_t *tilemap = nullptr;
		u8 gfx = 0;
		std::vector<u16> address; // of each tile in the RAM
		std::vector<u16> tile; // at each RAM word
		std::array<u32, 0x100> code; // what each byte of the code and attribute words does to the PLD outputs
		std::array<u32, 0x100> attr_low;
		std::array<u32, 0x100> attr_high;
	};

	template <unsigned Layer> TILE_GET_INFO_MEMBER(get_tile_info);

	offs_t ram_address(unsigned area, offs_t offset) const;

	void start_ram() ATTR_COLD;
	void start_formats() ATTR_COLD;
	void start_mixer() ATTR_COLD;

	required_device<gaelco_ms_mod8_device> m_mod8;
	required_device<device_gaelco_ms_timing_interface> m_timing;
	required_region_ptr<u8> m_plds;
	memory_share_creator<u16> m_ram;

	std::array<layer_data, 3> m_layer;
	std::array<std::array<u16, 0x20>, 3> m_cpu_lines; // the RAM lines that IC59 gives the CPU board
	u16 m_code_line;
	u16 m_attr_line;
	int m_ram_line;
	bool m_sprite_mixer;
	int m_scroll_y;

	u16 m_regs[8];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD7, gaelco_ms_mod7_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD7_H
