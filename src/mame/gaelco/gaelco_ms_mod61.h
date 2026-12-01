// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD61_H
#define MAME_GAELCO_GAELCO_MS_MOD61_H

#pragma once

#include <array>


class gaelco_ms_mod61_decoder_device : public device_t
{
public:
	// installs the handlers of the boards on the bus for an area with the same decoder outputs: select is the code on pins
	// 15-18 (pin 15 is bit 0), lines the upper address lines on pins 12 (bit 0) and 19 (bit 1)
	using install_delegate = device_delegate<void (address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)>;

	gaelco_ms_mod61_decoder_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	// the 68000 address space and the region with the EPROMs of the CPU board
	template <typename T> void set_space(T &&tag, int spacenum) { m_space.set_tag(std::forward<T>(tag), spacenum); }
	// pin 1 takes A23, or FC0 on boards whose decoder tells data accesses from opcode fetches: these go to this space
	template <typename T> void set_opcodes_space(T &&tag, int spacenum) { m_opcodes.set_tag(std::forward<T>(tag), spacenum); }
	template <typename T> void set_rom(T &&tag) { m_rom.set_tag(std::forward<T>(tag)); }
	// the EPROMs that a select code enables: where their contents start in the region and how many bytes they hold
	void set_eproms(u8 select, offs_t offset, offs_t length);
	template <typename... T> void set_install_callback(T &&... args) { m_install_cb.set(std::forward<T>(args)...); }

	// pulsed on every access to the interrupt acknowledge area
	auto irq_ack() { return m_irq_ack_cb.bind(); }

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;

private:
	struct eproms
	{
		offs_t offset = 0;
		offs_t length = 0;
	};

	u16 irq_ack_r();
	void irq_ack_w(u16 data);

	void build(address_space &space, int pin1) ATTR_COLD;
	void install(address_space &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;

	required_address_space m_space;
	optional_address_space m_opcodes;
	required_region_ptr<u16> m_rom;
	required_region_ptr<u8> m_gal;
	memory_share_creator<u16> m_ram;
	install_delegate m_install_cb;
	devcb_write_line m_irq_ack_cb;

	std::array<eproms, 8> m_eproms;
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD61_DECODER, gaelco_ms_mod61_decoder_device)

#endif // MAME_GAELCO_GAELCO_MS_MOD61_H
