// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD7_H
#define MAME_GAELCO_GAELCO_MS_MOD7_H

#pragma once

#include "gaelco_ms_bus.h"
#include "gaelco_ms_mod51.h"
#include "gaelco_ms_mod8.h"
#include "gaelco_ms_video.h"

#include "tilemap.h"

#include <array>
#include <memory>


class gaelco_ms_mod7_device : public device_t, public device_video_interface, public device_gaelco_ms_board_interface
{
public:
	// receives whether the sprite board has a pixel, its colour and the levels of the IC9 pins, and returns the pins
	// among 13-18 that the cage pulls low; the others stay high where IC9 doesn't drive them
	using ic9_cage_delegate = device_delegate<u32 (bool sprite, u8 color, u32 pins)>;

	gaelco_ms_mod7_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	// the boards with the EPROMs, the sprites, and the video timing and palette
	template <typename T> void set_mod8(T &&tag) { m_mod8.set_tag(std::forward<T>(tag)); }
	template <typename T> void set_mod51(T &&tag) { m_mod51.set_tag(std::forward<T>(tag)); }
	template <typename T> void set_video_board(T &&tag) { m_video.set_tag(std::forward<T>(tag)); }
	// the word address line that drives the RAM line of IC44 pin 15, which the CPU board keeps high if there is none
	void set_ram_line(int line) { m_ram_line = line; }

	// layers 0, 1 and 2 scroll with registers 0-1, 2-3 and 6-7; the correction is for the ones that the video timing
	// doesn't place right
	void set_scroll_correction(u32 layer, int x) { m_layer[layer].scroll_x = x; }
	// what the cage drives on IC9, for mix()
	template <typename... T> void set_ic9_cage(T &&... args) { m_ic9_cage.set(std::forward<T>(args)...); }
	// a register bit that the cage takes to an IC9 pin
	void set_ic9_register_input(u8 pin, u8 reg, u8 bit, bool inverted)
	{
		m_ic9_register_pin = pin;
		m_ic9_register = reg;
		m_ic9_register_bit = bit;
		m_ic9_register_inverted = inverted;
	}

	// the three RAM areas the CPU board selects, and the eight registers
	template <u32 Area> u16 ram_r(offs_t offset) { return read_ram(Area, offset); }
	template <u32 Area> void ram_w(offs_t offset, u16 data, u16 mem_mask = ~0) { write_ram(Area, offset, data, mem_mask); }
	u16 regs_r(offs_t offset) { return m_regs[offset]; }
	void regs_w(offs_t offset, u16 data, u16 mem_mask = ~0) { COMBINE_DATA(&m_regs[offset]); }

	// the pixels IC9 picks from the layers and the line buffer of the sprite board; another board can take the place of
	// layer 2, with the fifth colour line in bit 8 of its pixels
	void mix(bitmap_ind16 &bitmap, const rectangle &cliprect, bitmap_ind16 const *layer2);
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	// device_gaelco_ms_board_interface implementation
	virtual void board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) override ATTR_COLD;

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

private:
	static constexpr u32 RAM_WORDS = 0x8000;

	struct layer_data
	{
		int scroll_x = 0;

		tilemap_t *tilemap = nullptr;
		u8 gfx = 0;
		u32 tiles = 0;
		std::unique_ptr<u16 []> address; // of each tile in the RAM
		std::unique_ptr<u16 []> tile; // at each RAM word
		std::array<u32, 0x100> code; // what each byte of the code and attribute words does to the PLD outputs
		std::array<u32, 0x100> attr_low;
		std::array<u32, 0x100> attr_high;
	};

	template <u32 Layer> TILE_GET_INFO_MEMBER(get_tile_info);

	offs_t ram_address(u32 area, offs_t offset) const;
	u16 read_ram(u32 area, offs_t offset) const { return m_ram[ram_address(area, offset)]; }
	void write_ram(u32 area, offs_t offset, u16 data, u16 mem_mask);
	tilemap_t &scroll(u32 layer);

	void start_ram() ATTR_COLD;
	void start_formats() ATTR_COLD;
	void start_mixer() ATTR_COLD;

	required_device<gaelco_ms_mod8_device> m_mod8;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<device_gaelco_ms_video_interface> m_video;
	required_region_ptr<u8> m_plds;
	memory_share_creator<u16> m_ram;

	std::array<layer_data, 3> m_layer;
	std::array<std::array<u16, 0x20>, 3> m_cpu_lines; // the RAM lines that IC59 gives the CPU board
	u16 m_code_line;
	u16 m_attr_line;
	int m_ram_line;
	int m_scroll_y;

	ic9_cage_delegate m_ic9_cage;
	u8 m_ic9_register_pin;
	u8 m_ic9_register;
	u8 m_ic9_register_bit;
	bool m_ic9_register_inverted;
	std::unique_ptr<u16 []> m_mixer; // what IC9 shows for each set of levels it takes, and its palette bank
	bitmap_ind16 m_sprites;

	u16 m_regs[8];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD7, gaelco_ms_mod7_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD7_H
