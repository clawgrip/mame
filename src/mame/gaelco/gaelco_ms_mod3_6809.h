// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD3_6809_H
#define MAME_GAELCO_GAELCO_MS_MOD3_6809_H

#pragma once

#include "gaelco_ms_mod3.h"
#include "gaelco_ms_mod3_pal.h"


class gaelco_ms_mod3_6809_device : public device_t
{
public:
	gaelco_ms_mod3_6809_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);

	// PROM A1 from the fourth bank bit instead of CPU A11
	void set_prom_a1_bank(bool enable);
	// installs the handlers for the PROM outputs without bit 7, which reach the boards of the cage
	template <typename... T> void set_install_callback(T &&... args) { m_install_cb.set(std::forward<T>(args)...); }

	// interrupt input of both CPUs
	void irq_w(int state);

protected:
	// device_t implementation
	virtual void device_add_mconfig(machine_config &config) override ATTR_COLD;
	virtual void device_resolve_objects() override ATTR_COLD;
	virtual void device_start() override ATTR_COLD;

private:
	template <unsigned Which> void cpu_map(address_map &map) ATTR_COLD;
	void install(memory_view::memory_view_entry &view, offs_t start, offs_t end, bool write, u8 code, u8 latch) ATTR_COLD;
	void bank_w(u8 data);

	required_device_array<cpu_device, 2> m_cpu;
	required_device_array<gaelco_ms_mod3_decoder_device, 2> m_decoder;
	required_device<gaelco_ms_mod3_pal_device> m_pal;
	required_region_ptr<u8> m_rom;
	memory_share_creator<u8> m_ram;
	gaelco_ms_mod3_decoder_device::install_delegate m_install_cb;
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD3_6809, gaelco_ms_mod3_6809_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD3_6809_H
