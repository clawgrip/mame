// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD8_H
#define MAME_GAELCO_GAELCO_MS_MOD8_H

#pragma once


class gaelco_ms_mod8_device : public device_t, public device_gfx_interface
{
public:
	gaelco_ms_mod8_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	// for the boards that send the pixels of each byte the other way round
	void set_reversed() { m_reversed = true; }

	// the tile at an address (bits 0-17) of a row of EPROMs (bits 18-20), in graphics element 0 (8x8) or 1 (16x16)
	u32 tile(offs_t address) const { return ((address >> 18) * m_eprom_size + (address & (m_eprom_size - 1))) >> 3; }

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

private:
	required_region_ptr<u8> m_rom;

	u32 m_eprom_size;
	bool m_reversed;
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD8, gaelco_ms_mod8_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD8_H
