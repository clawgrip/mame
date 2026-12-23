// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_MOD3_H
#define MAME_GAELCO_GAELCO_MS_MOD3_H

#pragma once

#include "gaelco_ms_bus.h"

#include <array>


class gaelco_ms_mod3_device_base : public gaelco_ms_decoder_device_base
{
public:
	// the revisions of the board
	enum class board : u8 { MOD3, MOD3_2, MOD3_4 };

	void set_board(board revision) { m_board = revision; }

protected:
	// what drives each PROM address line
	static constexpr u8 addr(u8 line) { return line; }
	static constexpr u8 latch_bit(u8 bit) { return LATCH_BIT | bit; }
	static constexpr u8 SECOND_CPU = 0x20; // high when the second CPU of the 6809 sub board has the bus

	gaelco_ms_mod3_device_base(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock);

	// device_t implementation
	virtual void device_start() override ATTR_COLD;

	virtual void latch_w(u8 data) = 0;

	// sources of PROM address lines 0-8
	void set_lines(const std::array<u8, 9> &lines) { m_lines = lines; }

	// one view entry for each value of the latch bits that reach the PROM
	void add_views(address_map &map, memory_view &view) ATTR_COLD;
	void install_views(memory_view &view, bool second_cpu) ATTR_COLD;
	u32 latch_view(u8 latch) const;

private:
	static constexpr u8 LATCH_BIT = 0x10;

	u32 views() const ATTR_COLD;
	u8 prom_output(offs_t address, u32 view, bool second_cpu) const ATTR_COLD;
	void install(address_space_installer &space, offs_t start, offs_t end, u8 code) ATTR_COLD;

	required_region_ptr<u8> m_rom;
	required_region_ptr<u8> m_prom;
	memory_share_creator<u8> m_ram;

	board m_board;
	std::array<u8, 9> m_lines;
};


// with one of the Z80 sub boards, whose CPU belongs to the driver
class gaelco_ms_mod3_decoder_device : public gaelco_ms_mod3_device_base
{
public:
	using gaelco_ms_mod3_device_base::addr;
	using gaelco_ms_mod3_device_base::latch_bit;
	using gaelco_ms_mod3_device_base::set_lines;

	gaelco_ms_mod3_decoder_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);

	void map(address_map &map) ATTR_COLD;

protected:
	// device_t implementation
	virtual void device_start() override ATTR_COLD;
	virtual void device_reset() override ATTR_COLD;

	// gaelco_ms_mod3_device_base implementation
	virtual void latch_w(u8 data) override;

private:
	memory_view m_view;
};


DECLARE_DEVICE_TYPE(GAELCO_MS_MOD3_DECODER, gaelco_ms_mod3_decoder_device)


// undoes the data and address line swaps between the CPU and the EPROMs
void gaelco_ms_mod3_descramble(u8 *rom, offs_t length);

#endif // MAME_GAELCO_GAELCO_MS_MOD3_H
