// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
#ifndef MAME_GAELCO_GAELCO_MS_BUS_H
#define MAME_GAELCO_GAELCO_MS_BUS_H

#pragma once


// a board of the cage that takes the same select codes in every game
class device_gaelco_ms_board_interface : public device_interface
{
public:
	// installs the handlers of the board for an area with one of its codes; lines are the levels of the A12 (bit 0) and
	// A13 (bit 1) it sees
	virtual void board_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) = 0;

protected:
	device_gaelco_ms_board_interface(const machine_config &mconfig, device_t &device);
};


// the address decoder of a CPU board
class gaelco_ms_decoder_device_base : public device_t
{
public:
	using install_delegate = device_delegate<void (address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)>;

	// the boards with the same codes in every game, the tile board being a MOD 7 or a COMP MOD-A
	template <typename T> void set_palette_board(T &&tag) { m_palette_board.set_tag(std::forward<T>(tag)); }
	template <typename T> void set_sprite_board(T &&tag) { m_sprite_board.set_tag(std::forward<T>(tag)); }
	template <typename T> void set_tile_board(T &&tag) { m_tile_board.set_tag(std::forward<T>(tag)); }
	template <typename T> void set_sound_board(T &&tag) { m_sound_board.set_tag(std::forward<T>(tag)); }
	// takes the arguments of board_install for the MOD 4 boards and whatever else a game has, after the handlers of the
	// boards above are installed
	template <typename... T> void set_install_callback(T &&... args) { m_install_cb.set(std::forward<T>(args)...); }

	// pulsed on every access to the interrupt acknowledge area
	auto irq_ack() { return m_irq_ack_cb.bind(); }

protected:
	// the parts of the CPU board
	static constexpr u8 SEL_IRQ_ACK = 0x2;
	static constexpr u8 SEL_RAM = 0x7;
	static constexpr u8 SEL_BUS = 0x8; // the first code of the boards on the bus

	gaelco_ms_decoder_device_base(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock);

	// device_t implementation
	virtual void device_start() override ATTR_COLD;

	// calls install for each area of the address space with the same decoder outputs, which outputs gives for a page
	template <typename T, typename U>
	static void scan_areas(u32 pages, offs_t page_size, T &&outputs, U &&install)
	{
		u32 first = 0;
		auto current = outputs(0);
		for (u32 page = 1; page <= pages; page++)
		{
			auto const next = (page < pages) ? outputs(page) : current;
			if ((page == pages) || (next != current))
			{
				install(first * page_size, page * page_size - 1, current);
				first = page;
				current = next;
			}
		}
	}

	void install_irq_ack(address_space_installer &space, offs_t start, offs_t end) ATTR_COLD;
	void install_board(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;

private:
	u8 irq_ack_r(address_space &space);
	void irq_ack_w(u8 data);

	optional_device<device_gaelco_ms_board_interface> m_palette_board;
	required_device<device_gaelco_ms_board_interface> m_sprite_board;
	optional_device<device_gaelco_ms_board_interface> m_tile_board;
	required_device<device_gaelco_ms_board_interface> m_sound_board;
	install_delegate m_install_cb;
	devcb_write_line m_irq_ack_cb;
};

#endif // MAME_GAELCO_GAELCO_MS_BUS_H
