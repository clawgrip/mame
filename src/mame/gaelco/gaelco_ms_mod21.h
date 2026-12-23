// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD21_H
#define MAME_GAELCO_GAELCO_MS_MOD21_H

#pragma once

#include "gaelco_ms_bus.h"
#include "gaelco_ms_video.h"

#include "screen.h"


class gaelco_ms_mod21_device : public device_t, public device_palette_interface, public device_gaelco_ms_video_interface,
		public device_gaelco_ms_board_interface
{
public:
	gaelco_ms_mod21_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);

	// the screen, configured with the timing of the PROMs
	template <typename T> void set_screen(T &&tag) { m_screen.set_tag(std::forward<T>(tag)); }
	// lines by which the pictures of all the boards sit higher than the vertical PROM puts them
	void set_vertical_correction(u8 lines) { m_vertical_correction = lines; }

	// the palette RAM: a green and red byte for each entry, and a blue byte for each one with A10 high; 16-bit boards
	// see the even entries on D8-D15
	u16 palette_r(offs_t offset);
	void palette_w(offs_t offset, u16 data, u16 mem_mask = ~0);

	// device_gaelco_ms_board_interface implementation
	virtual void board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) override ATTR_COLD;

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

	// device_palette_interface implementation
	virtual u32 palette_entries() const noexcept override;

private:
	u16 entries(offs_t base) const ATTR_COLD;
	void low_run(offs_t base, u16 entries, u8 bit, u16 &start, u16 &end) const ATTR_COLD;
	u8 palette8_r(offs_t offset);
	void palette8_w(offs_t offset, u8 data);
	void update_pen(offs_t entry);

	required_device<screen_device> m_screen;
	required_region_ptr<u8> m_prom;

	u8 m_vertical_correction;
	u8 m_palette_ram[0x800];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD21, gaelco_ms_mod21_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD21_H
