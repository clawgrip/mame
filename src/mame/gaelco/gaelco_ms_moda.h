// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MODA_H
#define MAME_GAELCO_GAELCO_MS_MODA_H

#pragma once

#include "gaelco_ms_bus.h"
#include "gaelco_ms_video.h"

#include "screen.h"


class gaelco_ms_moda_device : public device_t, public device_palette_interface, public device_gaelco_ms_video_interface,
		public device_gaelco_ms_board_interface
{
public:
	gaelco_ms_moda_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);

	// the screen, configured with the timing of the GAL
	template <typename T> void set_screen(T &&tag) { m_screen.set_tag(std::forward<T>(tag)); }

	void draw(bitmap_ind16 &bitmap, const rectangle &cliprect);

	// device_gaelco_ms_board_interface implementation
	virtual void board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) override ATTR_COLD;

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

	// device_palette_interface implementation
	virtual u32 palette_entries() const noexcept override;

private:
	static constexpr u32 PALETTE_SIZE = 0x800;

	u16 palette_r(offs_t offset);
	void palette_w(offs_t offset, u16 data, u16 mem_mask = ~0);

	required_device<screen_device> m_screen;
	required_region_ptr<u8> m_timing;
	required_region_ptr<u8> m_encoder;
	memory_share_creator<u16> m_front;
	memory_share_creator<u16> m_back;

	u16 m_palette_ram[PALETTE_SIZE];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MODA, gaelco_ms_moda_device)

#endif // MAME_GAELCO_GAELCO_MS_MODA_H
