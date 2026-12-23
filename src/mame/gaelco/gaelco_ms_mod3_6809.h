// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD3_6809_H
#define MAME_GAELCO_GAELCO_MS_MOD3_6809_H

#pragma once

#include "gaelco_ms_mod3.h"
#include "gaelco_ms_mod3_pal.h"


class gaelco_ms_mod3_6809_device : public gaelco_ms_mod3_device_base
{
public:
	gaelco_ms_mod3_6809_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);

	// PROM A1 from the fourth bank bit instead of CPU A11
	void set_prom_a1_bank(bool enable);

	// interrupts both CPUs at the start of the vertical blank, until one of them acknowledges it
	void vblank_w(int state);

protected:
	// device_t implementation
	virtual void device_add_mconfig(machine_config &config) override ATTR_COLD;
	virtual void device_start() override ATTR_COLD;

	// gaelco_ms_mod3_device_base implementation
	virtual void latch_w(u8 data) override;

private:
	template <unsigned Which> void cpu_map(address_map &map) ATTR_COLD;

	required_device_array<cpu_device, 2> m_cpu;
	required_device<gaelco_ms_mod3_pal_device> m_pal;
	memory_view m_view[2];
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD3_6809, gaelco_ms_mod3_6809_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD3_6809_H
