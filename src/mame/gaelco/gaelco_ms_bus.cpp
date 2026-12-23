// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/***************************************************************************

    Gaelco Modular System cage bus

    The CPU board decodes the address space and selects the other boards of
    the cage. The PROMs of the MOD 3 boards (Z80 or 6809s) and the GALs of
    the MOD 6/1 (68000) and COMP 3Z-1 (two Z80s) ones give the same codes in
    every game:
      0-6   parts of the CPU board, 2 being the interrupt acknowledge: any
            access clears the request
      7     RAM of the CPU board
      8     palette: MOD 21/1, MOD 9/2 in the SYSTEM 2 cages, or COMP MOD-A
            in Gals Panic's
      9     sprites: MOD 51
      10    registers of the MOD 7 tile board, or the COMP MOD-A
      11-14 tile boards: each MOD 4 has its own code, the MOD 7 takes 11-13
            and the COMP MOD-A 12-14
      15    sound and inputs: MOD 1, or MOD 9/2 in the SYSTEM 2 cages

    What a MOD 4 board shows at each address (tile map, scroll registers)
    changes from game to game, as each has its own edge sub board, so the
    drivers install those.

***************************************************************************/

#include "emu.h"
#include "gaelco_ms_bus.h"


namespace {

constexpr u8 SEL_PALETTE = 0x8;
constexpr u8 SEL_SPRITES = 0x9;
constexpr u8 SEL_SOUND = 0xf;

} // anonymous namespace


device_gaelco_ms_board_interface::device_gaelco_ms_board_interface(const machine_config &mconfig, device_t &device) :
	device_interface(device, "gaelco_ms_board")
{
}


gaelco_ms_decoder_device_base::gaelco_ms_decoder_device_base(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock) :
	device_t(mconfig, type, tag, owner, clock),
	m_palette_board(*this, finder_base::DUMMY_TAG),
	m_sprite_board(*this, finder_base::DUMMY_TAG),
	m_tile_board(*this, finder_base::DUMMY_TAG),
	m_sound_board(*this, finder_base::DUMMY_TAG),
	m_install_cb(*this),
	m_irq_ack_cb(*this)
{
}

void gaelco_ms_decoder_device_base::device_start()
{
	m_install_cb.resolve();
}


void gaelco_ms_decoder_device_base::install_irq_ack(address_space_installer &space, offs_t start, offs_t end)
{
	space.install_readwrite_handler(start, end,
			read8mo_delegate(*this, FUNC(gaelco_ms_decoder_device_base::irq_ack_r)),
			write8smo_delegate(*this, FUNC(gaelco_ms_decoder_device_base::irq_ack_w)));
}

void gaelco_ms_decoder_device_base::install_board(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	device_gaelco_ms_board_interface *board = nullptr;
	switch (select)
	{
	case SEL_PALETTE: board = m_palette_board; break;
	case SEL_SPRITES: board = m_sprite_board; break;
	case SEL_SOUND:   board = m_sound_board; break;
	default:
		if (select >= SEL_BUS)
			board = m_tile_board;
		break;
	}

	if (board)
		board->board_install(space, start, end, select, lines);
	if (!m_install_cb.isnull())
		m_install_cb(space, start, end, select, lines);
}


u8 gaelco_ms_decoder_device_base::irq_ack_r(address_space &space)
{
	if (!machine().side_effects_disabled())
		irq_ack_w(0);
	return u8(space.unmap());
}

void gaelco_ms_decoder_device_base::irq_ack_w(u8 data)
{
	m_irq_ack_cb(1);
	m_irq_ack_cb(0);
}
