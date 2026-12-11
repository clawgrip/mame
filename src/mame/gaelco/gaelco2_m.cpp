// license:BSD-3-Clause
// copyright-holders:Manuel Abadia
/***************************************************************************

    Gaelco CG-1V/GAE1 based games

    Functions to emulate general aspects of the machine (RAM, ROM, interrupts,
    I/O ports)

***************************************************************************/

#include "emu.h"
#include "gaelco2.h"

#include "machine/eepromser.h"

#include "endianness.h"


/***************************************************************************

    Split even/odd bytes from ROMs in 16 bit mode to different memory areas

***************************************************************************/

void gaelco2_state::ROM16_split_gfx(const char *src_reg, const char *dst_reg, int start, int length, int dest1, int dest2)
{
	/* get a pointer to the source data */
	u8 *src = (u8 *)memregion(src_reg)->base();

	/* get a pointer to the destination data */
	u8 *dst = (u8 *)memregion(dst_reg)->base();

	/* fill destination areas with the proper data */
	for (int i = 0; i < length/2; i++){
		dst[dest1 + i] = src[start + i*2 + 0];
		dst[dest2 + i] = src[start + i*2 + 1];
	}
}


/***************************************************************************

    Driver init routines

***************************************************************************/

void gaelco2_state::init_alighunt()
{
	/*
	For "gfx_temp" we have this memory map:
	    0x0000000-0x03fffff ROM u48
	    0x0400000-0x07fffff ROM u47
	    0x0800000-0x0bfffff ROM u50
	    0x0c00000-0x0ffffff ROM u49

	and we are going to construct this one for "gfx":
	    0x0000000-0x01fffff ROM u48 even bytes
	    0x0200000-0x03fffff ROM u47 even bytes
	    0x0400000-0x05fffff ROM u48 odd bytes
	    0x0600000-0x07fffff ROM u47 odd bytes
	    0x0800000-0x09fffff ROM u50 even bytes
	    0x0a00000-0x0bfffff ROM u49 even bytes
	    0x0c00000-0x0dfffff ROM u50 odd bytes
	    0x0e00000-0x0ffffff ROM u49 odd bytes
	*/

	/* split ROM u48 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0000000, 0x0400000, 0x0000000, 0x0400000);

	/* split ROM u47 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0400000, 0x0400000, 0x0200000, 0x0600000);

	/* split ROM u50 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0800000, 0x0400000, 0x0800000, 0x0c00000);

	/* split ROM u49 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0c00000, 0x0400000, 0x0a00000, 0x0e00000);
}


void desitec_mcu_sim_state::init_chmppool()
{
	init_play2000();
	m_ticket_motor_bit = 7;
	m_protocol = protocol::PLAY2000;
	m_save_flag = 0x400c;
	m_load_flag = 0x400b;
}

void desitec_mcu_sim_state::init_jungleani()
{
	init_play2000();
	m_protocol = protocol::JUNGLEANI;
}

void desitec_mcu_sim_state::init_luckyclrs()
{
	init_play2000();
	m_protocol = protocol::PLAY2000;
	m_save_flag = 0x400e;
	m_load_flag = 0x400f;
}

void desitec_mcu_sim_state::init_srollnd()
{
	init_play2000();
	m_protocol = protocol::SROLLND;
}


void gaelco2_dual_state::init_touchgo()
{
	/*
	For "gfx_temp" we have this memory map:
	    0x0000000-0x03fffff ROM ic65
	    0x0400000-0x05fffff ROM ic66
	    0x0800000-0x0bfffff ROM ic67

	and we are going to construct this one for "gfx":
	    0x0000000-0x01fffff ROM ic65 even bytes
	    0x0200000-0x02fffff ROM ic66 even bytes
	    0x0400000-0x05fffff ROM ic65 odd bytes
	    0x0600000-0x06fffff ROM ic66 odd bytes
	    0x0800000-0x09fffff ROM ic67 even bytes
	    0x0c00000-0x0dfffff ROM ic67 odd bytes
	*/

	/* split ROM ic65 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0000000, 0x0400000, 0x0000000, 0x0400000);

	/* split ROM ic66 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0400000, 0x0200000, 0x0200000, 0x0600000);

	/* split ROM ic67 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0800000, 0x0400000, 0x0800000, 0x0c00000);
}


void snowboar_state::init_snowboara()
{
	/*
	For "gfx_temp" we have this memory map:
	    0x0000000-0x03fffff ROM sb44
	    0x0400000-0x07fffff ROM sb45
	    0x0800000-0x0bfffff ROM sb46

	and we are going to construct this one for "gfx":
	    0x0000000-0x01fffff ROM sb44 even bytes
	    0x0200000-0x03fffff ROM sb45 even bytes
	    0x0400000-0x05fffff ROM sb44 odd bytes
	    0x0600000-0x07fffff ROM sb45 odd bytes
	    0x0800000-0x09fffff ROM sb46 even bytes
	    0x0c00000-0x0dfffff ROM sb46 odd bytes
	*/

	/* split ROM sb44 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0000000, 0x0400000, 0x0000000, 0x0400000);

	/* split ROM sb45 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0400000, 0x0400000, 0x0200000, 0x0600000);

	/* split ROM sb46 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0800000, 0x0400000, 0x0800000, 0x0c00000);
}


void wrally2_state::init_wrally2()
{
	/*
	For "gfx_temp" we have this memory map:
	    0x0000000-0x03fffff ROM wr2_ic69.ic69
	    0x0400000-0x05fffff ROM wr2_ic70.ic70

	and we are going to construct this one for "gfx":
	    0x0000000-0x01fffff ROM wr2_ic69.ic69 even bytes
	    0x0200000-0x03fffff ROM wr2_ic69.ic69 odd bytes
	    0x0400000-0x04fffff ROM wr2_ic70.ic70 even bytes
	    0x0600000-0x06fffff ROM wr2_ic70.ic70 odd bytes
	*/

	/* split ROM wr2_ic69.ic69 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0000000, 0x0400000, 0x0000000, 0x0200000);

	/* split ROM wr2_ic70.ic70 */
	ROM16_split_gfx("gfx_temp", "gfx", 0x0400000, 0x0200000, 0x0400000, 0x0600000);
}


/***************************************************************************

    MCU communication

***************************************************************************/

void gaelco2_state::shareram_w(offs_t offset, u8 data)
{
	// why isn't there address map functionality for this?
	util::big_endian_cast<u8>(m_shareram.target())[offset] = data;
}

u8 gaelco2_state::shareram_r(offs_t offset)
{
	// why isn't there address map functionality for this?
	return util::big_endian_cast<u8 const>(m_shareram.target())[offset];
}


/***************************************************************************

    Play 2000 outputs

***************************************************************************/

// lamps 0-7: HOLD1-5, Incassa, START, PLAY (chmppool uses the Incassa bit for its ticket motor)
void play2000_state::outputs_w(u16 data)
{
	machine().bookkeeping().coin_counter_w(0, BIT(data, 0));
	machine().bookkeeping().coin_counter_w(1, BIT(data, 1));
	machine().bookkeeping().coin_counter_w(2, BIT(data, 10));
	machine().bookkeeping().coin_counter_w(3, BIT(data, 11));

	for (unsigned i = 0; i < 8; i++)
		if ((i + 2) != m_ticket_motor_bit)
			m_lamps[i] = BIT(data, i + 2);

	m_ticket->motor_w(BIT(data, m_ticket_motor_bit));
	m_hopper->motor_w(BIT(data, 14));
}


/***************************************************************************

    Nova Desitec DS5002FP simulation

    Only the Play 2000 DS5002FP is dumped. After reset its program sends a
    bitstream out of port 1, flags that it is ready and waits for the 68000
    to clear the flag. Then it polls a mailbox in the shared RAM: it saves
    and restores 4 KB of the 68000's RAM in its battery-backed SRAM, drives
    its serial port and reports power failures. The other games talk to
    their MCUs in the same way through other mailboxes.

    Offsets in the shared RAM (the MCU sees it at 0x8000):

    Play 2000 protocol (also chmppool and luckyclrs)
    0x4001       ping from the 68000, cleared by the MCU
    0x4006       set by the MCU on a power failure
    0x4008       save request (chmppool 0x400c, luckyclrs 0x400e)
    0x4009       load request (chmppool 0x400b, luckyclrs 0x400f)
    0x4020       serial command from the 68000:
                   1 = send 0x4021, 2 = receive into 0x4021,
                   5 = TH1 = 0x4021, 6 = mode = 0x4021
                 status from the MCU:
                   0 = done, 0x80 = receive timeout,
                   4 = line received at 0x4021 (ended by CR), 9 = ready
    0x4021-40ff  serial data

    srollnd
    0x4001       ping
    0x4004/4005  save/load 0x500 bytes (texts)
    0x4009/4010  save/load 0x300 bytes

    jungleani (words)
    0x400        0x4444 from the 68000 after reset, the MCU answers 0x1899
                 and puts its ID (0xc5) at 0x3ff
    0x402        command: 1 = check a play result (0x406 = 0 accepts it),
                 2 = save 0x000-0x3fe, 3 = load 0x000-0x3fe
    0x404        status: 2 when done, cleared by the 68000

    Before command 1 jungleani copies its game state to 0x1000, 0x2000,
    0x3000 and 0x4000 and reads it back from 0x3000 afterwards. The
    simulation accepts every result and leaves the state alone.

***************************************************************************/

void desitec_mcu_sim_state::machine_start()
{
	play2000_state::machine_start();

	m_nvram_data = std::make_unique<u8[]>(NVRAM_SIZE);
	m_nvram->set_base(m_nvram_data.get(), NVRAM_SIZE);

	m_mcu_timer = timer_alloc(FUNC(desitec_mcu_sim_state::mcu_poll), this);
	m_rx_timer = timer_alloc(FUNC(desitec_mcu_sim_state::rx_timeout), this);

	rx_w(1);

	save_pointer(NAME(m_nvram_data), NVRAM_SIZE);
	save_item(NAME(m_mcu_state));
	save_item(NAME(m_th1));
	save_item(NAME(m_serial_mode));
	save_item(NAME(m_tb8));
	save_item(NAME(m_tx_busy));
	save_item(NAME(m_rx_wait));
	save_item(NAME(m_rx_full));
	save_item(NAME(m_rx_byte));
	save_item(NAME(m_line_ptr));
}

void desitec_mcu_sim_state::machine_reset()
{
	m_mcu_state = MCU_RESET;
	m_th1 = 0xf4;
	m_serial_mode = 0;
	m_tb8 = false;
	m_tx_busy = false;
	m_rx_wait = false;
	m_rx_full = false;
	m_line_ptr = 0x21;
	serial_setup();

	m_rx_timer->adjust(attotime::never);
	m_mcu_timer->adjust(attotime::from_msec(500)); // the bitstream takes several seconds on the Play 2000 board
}

TIMER_CALLBACK_MEMBER(desitec_mcu_sim_state::mcu_poll)
{
	if (m_mcu_state == MCU_RESET)
	{
		if (m_protocol == protocol::PLAY2000)
			shareram_w(0x4020, 0x09);
		m_mcu_state = MCU_READY;
		m_mcu_timer->adjust(attotime::from_usec(100), 0, attotime::from_usec(100));
		return;
	}

	switch (m_protocol)
	{
	case protocol::PLAY2000:  play2000_poll();  break;
	case protocol::SROLLND:   srollnd_poll();   break;
	case protocol::JUNGLEANI: jungleani_poll(); break;
	}
}

void desitec_mcu_sim_state::save_area(offs_t nvram_offset, u32 length)
{
	for (offs_t i = 0; i < length; i++)
		m_nvram_data[nvram_offset + i] = shareram_r(i);
}

void desitec_mcu_sim_state::load_area(offs_t nvram_offset, u32 length)
{
	for (offs_t i = 0; i < length; i++)
		shareram_w(i, m_nvram_data[nvram_offset + i]);
}

void desitec_mcu_sim_state::play2000_poll()
{
	if (m_mcu_state == MCU_READY)
	{
		if (shareram_r(0x4020))
			return;
		m_mcu_state = MCU_RUN;
	}

	// the program waits for TI or RI inside these commands
	if (m_tx_busy)
		return;

	if (m_rx_wait)
	{
		if (m_rx_full)
		{
			m_rx_full = false;
			m_rx_wait = false;
			m_rx_timer->adjust(attotime::never);
			shareram_w(0x4021, m_rx_byte);
			shareram_w(0x4020, 0x00);
		}
		return;
	}

	if (shareram_r(0x4001) == 1)
		shareram_w(0x4001, 0x00);

	if (shareram_r(m_save_flag) == 1)
	{
		save_area(0, NVRAM_SIZE);
		shareram_w(m_save_flag, 0x00);
	}

	if (shareram_r(m_load_flag) == 1)
	{
		load_area(0, NVRAM_SIZE);
		shareram_w(m_load_flag, 0x00);
	}

	switch (shareram_r(0x4020))
	{
	case 1:
		{
			u8 data = shareram_r(0x4021);
			if (BIT(m_serial_mode, 2))
			{
				m_tb8 = BIT(data, 7);
				data &= 0x7f;
				serial_frame();
			}
			m_tx_busy = true;
			transmit_register_setup(data);
		}
		break;

	case 2:
		// RI is polled 128 * 255 times
		m_rx_wait = true;
		m_rx_timer->adjust(attotime::from_ticks(128 * 1279 * 12, XTAL(11'059'200)));
		break;

	case 5:
		m_th1 = shareram_r(0x4021);
		serial_setup();
		shareram_w(0x4020, 0x00);
		break;

	case 6:
		// writes SCON, which clears RI and TB8
		m_serial_mode = shareram_r(0x4021);
		m_tb8 = false;
		m_rx_full = false;
		serial_setup();
		shareram_w(0x4020, 0x00);
		break;
	}

	if (m_rx_full)
	{
		m_rx_full = false;
		shareram_w(0x4000 + m_line_ptr, m_rx_byte);
		if ((m_rx_byte & 0x7f) == 0x0d)
		{
			m_line_ptr = 0x21;
			shareram_w(0x4020, 0x04);
		}
		else if (!++m_line_ptr)
		{
			m_line_ptr = 0x21;
		}
	}
}

void desitec_mcu_sim_state::srollnd_poll()
{
	if (shareram_r(0x4001) == 1)
		shareram_w(0x4001, 0x00);

	if (shareram_r(0x4009) == 1)
	{
		save_area(0x000, 0x300);
		shareram_w(0x4009, 0x00);
	}

	if (shareram_r(0x4010) == 1)
	{
		load_area(0x000, 0x300);
		shareram_w(0x4010, 0x00);
	}

	if (shareram_r(0x4004) == 1)
	{
		save_area(0x300, 0x500);
		shareram_w(0x4004, 0x00);
	}

	if (shareram_r(0x4005) == 1)
	{
		load_area(0x300, 0x500);
		shareram_w(0x4005, 0x00);
	}
}

void desitec_mcu_sim_state::jungleani_poll()
{
	u16 *const mailbox = &m_shareram[0x400 / 2];

	if (mailbox[0] == 0x4444)
	{
		shareram_w(0x3ff, 0xc5);
		mailbox[0] = 0x1899;
	}

	// the 68000 clears the status before the command, so wait for the command to go too
	if (m_mcu_state == MCU_BUSY)
	{
		if (mailbox[1])
			return;
		m_mcu_state = MCU_RUN;
	}

	if (mailbox[1] && !mailbox[2])
	{
		switch (mailbox[1])
		{
		case 1: mailbox[3] = 0;           break;
		case 2: save_area(0x000, 0x3ff); break;
		case 3: load_area(0x000, 0x3ff); break;
		}
		mailbox[2] = 2;
		m_mcu_state = MCU_BUSY;
	}
}

TIMER_CALLBACK_MEMBER(desitec_mcu_sim_state::rx_timeout)
{
	m_rx_wait = false;
	shareram_w(0x4020, 0x80);
}

void desitec_mcu_sim_state::serial_frame()
{
	// UART mode 1, or mode 3 with TB8 as the ninth bit
	parity_t const ninth = !BIT(m_serial_mode, 0) ? PARITY_NONE : m_tb8 ? PARITY_MARK : PARITY_SPACE;
	set_data_frame(1, 8, ninth, STOP_BITS_1);
}

void desitec_mcu_sim_state::serial_setup()
{
	serial_frame();
	set_rate(XTAL(11'059'200).value(), 384 * (256 - m_th1)); // timer 1 in mode 2, SMOD = 0
}

void desitec_mcu_sim_state::tra_callback()
{
	if (m_touch)
		m_touch->rx(transmit_register_get_data_bit());
}

void desitec_mcu_sim_state::tra_complete()
{
	m_tx_busy = false;
	shareram_w(0x4020, 0x00);
}

void desitec_mcu_sim_state::rcv_complete()
{
	receive_register_extract();

	// a byte received while RI is set is lost
	if (!m_rx_full)
	{
		m_rx_byte = get_received_char();
		m_rx_full = true;
	}
}


/***************************************************************************

    Coin counters/lockouts

***************************************************************************/

void gaelco2_state::wrally2_latch_w(offs_t offset, u16 data)
{
	m_mainlatch->write_bit(offset >> 2, BIT(data, 0));
}

void gaelco2_state::alighunt_coin_w(u16 data)
{
	/* Coin Lockouts */
	machine().bookkeeping().coin_lockout_w(0, BIT(~data, 0));
	machine().bookkeeping().coin_lockout_w(1, BIT(~data, 1));

	/* Coin Counters */
	machine().bookkeeping().coin_counter_w(0, BIT(data, 2));
	machine().bookkeeping().coin_counter_w(1, BIT(data, 3));
}

/***************************************************************************

    Bang

***************************************************************************/

void bang_state::machine_start()
{
	gaelco2_state::machine_start();

	save_item(NAME(m_clr_gun_int));
}

void bang_state::bang_clr_gun_int_w(u16 data)
{
	m_clr_gun_int = true;
}

TIMER_DEVICE_CALLBACK_MEMBER(bang_state::bang_irq)
{
	const int scanline = param;

	if (scanline == 256)
	{
		m_maincpu->set_input_line(2, HOLD_LINE);
		m_clr_gun_int = false;
	}

	if (((scanline % 64) == 0) && m_clr_gun_int)
		m_maincpu->set_input_line(4, HOLD_LINE);
}

/***************************************************************************

    Protection

***************************************************************************/

void snowboar_state::machine_start()
{
	gaelco2_state::machine_start();

	save_item(NAME(m_snowboard_latch));
}

constexpr u16 get_lo(u32 x)
{
	return bitswap<16>(x, 6, 11, 18, 20, 3, 26, 14, 2, 17, 0, 4, 5, 30, 13, 15, 23);
}

constexpr u16 get_hi(u32 x)
{
	return bitswap<16>(x, 31, 22, 1, 12, 29, 10, 19, 21, 8, 27, 24, 16, 7, 28, 25, 9);
}

constexpr u16 get_out(u16 x)
{
	return bitswap<16>(x, 15, 14, 0, 4, 11, 1, 7, 3, 13, 6, 2, 12, 5, 10, 8, 9);
}

constexpr u16 mangle(u32 x)
{
	return get_out(((get_lo(x) ^ 0x0010) - (get_hi(x) ^ 0x0024)) ^ 0x5496);
}

u16 snowboar_state::snowboar_protection_r()
{
	u16 const ret = mangle(m_snowboard_latch);
	return ((ret & 0xff00) >> 8) | ((ret & 0x00ff) << 8);
}

void snowboar_state::snowboar_protection_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_snowboar_protection[offset]);

	m_snowboard_latch = (m_snowboard_latch << 16) | data;

	logerror("%06x: protection write %04x to %04x\n", m_maincpu->pc(), data, offset*2);
}
