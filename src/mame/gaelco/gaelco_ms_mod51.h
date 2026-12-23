// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD51_H
#define MAME_GAELCO_GAELCO_MS_MOD51_H

#pragma once

#include "gaelco_ms_bus.h"
#include "gaelco_ms_video.h"


class gaelco_ms_mod51_device : public device_t, public device_gfx_interface, public device_gaelco_ms_board_interface
{
public:
	// receives the attribute and colour bytes of a list entry, with code preset to the code byte and palette
	// to the low half of the colour byte
	using sprite_delegate = device_delegate<void (u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)>;
	// receives the attribute and colour bytes of a list entry and returns the GFX_PMASK_n bits of the
	// priority bitmap values whose tile layer pixels cover the sprite
	using priority_delegate = device_delegate<u32 (u8 attr, u8 color)>;

	gaelco_ms_mod51_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	// the board with the video timing, which the line buffer follows, and the palette
	template <typename T> void set_video_board(T &&tag) { set_palette(tag); m_video.set_tag(std::forward<T>(tag)); }
	// the palette line of the cage that the board pulls low, none if not set; a MOD 7 board takes the bank from its IC9
	void set_palette_line(u8 line) { m_palette_lines = 0x0f & ~(1 << line); }
	// list length, how far the colour byte of an entry is (0 for none) and whether X has a bit 8
	void set_list(u16 entries, offs_t color_offset, bool x_bit8)
	{
		m_entries = entries;
		m_color_offset = color_offset;
		m_x_bit8 = x_bit8;
	}
	// added to the sprite positions for the games whose pictures the fitted positions don't explain
	void set_position_correction(int x, int y) { m_correction_x = x; m_correction_y = y; }
	// the attribute and colour bits each game's EPROM sub board takes the other code bits, the flips, X bit 8
	// and the palette from
	template <typename... T> void set_sprite_callback(T &&... args) { m_sprite_cb.set(std::forward<T>(args)...); }
	// the attribute and colour bits that put each game's sprites behind tile layers
	template <typename... T> void set_priority_callback(T &&... args) { m_priority_cb.set(std::forward<T>(args)...); }

	// the list RAM: code, Y, X and attributes for each entry, and the colour bytes; 16-bit boards see the even bytes on
	// D8-D15
	u16 list_r(offs_t offset);
	void list_w(offs_t offset, u16 data, u16 mem_mask = ~0);

	void draw(bitmap_ind16 &bitmap, const rectangle &cliprect);
	// with the tile layers already drawn into the priority bitmap
	void draw(bitmap_ind16 &bitmap, const rectangle &cliprect, bitmap_ind8 &priority);

	// device_gaelco_ms_board_interface implementation
	virtual void board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) override ATTR_COLD;

protected:
	// device_t implementation
	virtual const tiny_rom_entry *device_rom_region() const override ATTR_COLD;
	virtual void device_start() override ATTR_COLD;

private:
	u8 list8_r(offs_t offset);
	void list8_w(offs_t offset, u8 data);

	void entry(u32 index, u32 &code, u32 &color, bool &flipx, bool &flipy, u16 &x, u8 &y, u32 &pmask) const;
	void draw_list(bitmap_ind16 &bitmap, const rectangle &cliprect, bitmap_ind8 *priority);

	required_region_ptr<u8> m_prom;
	required_device<device_gaelco_ms_video_interface> m_video;
	memory_share_creator<u8> m_ram;
	sprite_delegate m_sprite_cb;
	priority_delegate m_priority_cb;

	u32 m_transmask;
	u8 m_palette_lines;
	u16 m_entries;
	offs_t m_color_offset;
	bool m_x_bit8;
	int m_correction_x;
	int m_correction_y;
	int m_x_delta;
	int m_y_base;
	int m_origin_x;
	int m_origin_y;
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD51, gaelco_ms_mod51_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD51_H
