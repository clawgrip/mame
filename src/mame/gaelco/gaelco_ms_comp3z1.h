// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_COMP3Z1_H
#define MAME_GAELCO_GAELCO_MS_COMP3Z1_H

#pragma once

#include "gaelco_ms_bus.h"


class gaelco_ms_comp3z1_device : public gaelco_ms_decoder_device_base
{
public:
	gaelco_ms_comp3z1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);

	// the interrupt line of the cage, which goes to both CPUs
	void irq_w(int state);

protected:
	// device_t implementation
	virtual void device_add_mconfig(machine_config &config) override ATTR_COLD;
	virtual void device_start() override ATTR_COLD;

private:
	void install(u32 which, offs_t start, offs_t end, u8 select) ATTR_COLD;

	required_device_array<cpu_device, 2> m_cpu;
	required_region_ptr<u8> m_rom;
	required_region_ptr_array<u8, 2> m_gal;
	memory_share_array_creator<u8, 2> m_ram;
	memory_share_creator<u8> m_shared_ram;
	memory_bank_array_creator<2> m_bank;
};


DECLARE_DEVICE_TYPE(GAELCO_MS_COMP3Z1, gaelco_ms_comp3z1_device)

#endif // MAME_GAELCO_GAELCO_MS_COMP3Z1_H
