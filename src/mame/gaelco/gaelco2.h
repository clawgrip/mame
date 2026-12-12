// license:BSD-3-Clause
// copyright-holders:Manuel Abadia, David Haywood
#ifndef MAME_GAELCO_GAELCO2_H
#define MAME_GAELCO_GAELCO2_H

#pragma once

#include "cpu/m68000/m68000.h"
#include "machine/74259.h"
#include "machine/eepromser.h"
#include "machine/microtch.h"
#include "machine/nvram.h"
#include "machine/ticket.h"
#include "machine/timer.h"
#include "video/bufsprite.h"

#include "diserial.h"
#include "emupal.h"
#include "tilemap.h"


class gaelco2_state : public driver_device
{
public:
	gaelco2_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_mainlatch(*this, "mainlatch"),
		m_spriteram(*this, "spriteram"),
		m_eeprom(*this, "eeprom"),
		m_gfxdecode(*this, "gfxdecode"),
		m_palette(*this, "palette"),
		m_vregs(*this, "vregs"),
		m_paletteram(*this, "paletteram"),
		m_shareram(*this, "shareram"),
		m_global_spritexoff(0)
	{ }

	void maniacsq_d5002fp(machine_config &config) ATTR_COLD;
	void alighunt(machine_config &config) ATTR_COLD;
	void alighunt_d5002fp(machine_config &config) ATTR_COLD;
	void maniacsq(machine_config &config) ATTR_COLD;
	void saltcrdi(machine_config &config) ATTR_COLD;

	void init_alighunt() ATTR_COLD;

protected:
	virtual void video_start() override ATTR_COLD;

	void vram_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	void vregs_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	void palette_w(offs_t offset, u16 data, u16 mem_mask = ~0);

	void wrally2_latch_w(offs_t offset, u16 data);

	void shareram_w(offs_t offset, u8 data);
	u8 shareram_r(offs_t offset);
	void alighunt_coin_w(u16 data);

	template <unsigned Which> void coin_counter_w(int state);

	void ROM16_split_gfx(const char *src_reg, const char *dst_reg, int start, int length, int dest1, int dest2);

	template <unsigned Layer> TILE_GET_INFO_MEMBER(get_tile_info);
	void draw_sprites(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, int mask);
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void mcu_hostmem_map(address_map &map) ATTR_COLD;

	required_device<m68000_device> m_maincpu;
	optional_device<ls259_device> m_mainlatch;
	required_device<buffered_spriteram16_device> m_spriteram;
	optional_device<eeprom_serial_93cxx_device> m_eeprom;
	required_device<gfxdecode_device> m_gfxdecode;
	required_device<palette_device> m_palette;

	required_shared_ptr<u16> m_vregs;
	required_shared_ptr<u16> m_paletteram;
	optional_shared_ptr<u16> m_shareram;

	u16 *m_videoram = nullptr;
	tilemap_t *m_pant[2]{};
	bool m_dual_monitor = false;
	int m_global_spritexoff;

private:
	void alighunt_map(address_map &map) ATTR_COLD;
	void maniacsq_map(address_map &map) ATTR_COLD;
	void saltcrdi_map(address_map &map) ATTR_COLD;
};

// with hopper, ticket dispenser, lamps and meters
class play2000_state : public gaelco2_state
{
public:
	play2000_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco2_state(mconfig, type, tag),
		m_hopper(*this, "hopper"),
		m_ticket(*this, "ticket"),
		m_lamps(*this, "lamp%u", 0U)
	{ }

	void play2000(machine_config &config) ATTR_COLD;

protected:
	void play2000_base(machine_config &config) ATTR_COLD;

	u8 m_ticket_motor_bit = 13;

private:
	void outputs_w(u16 data);

	void play2000_map(address_map &map) ATTR_COLD;

	required_device<hopper_device> m_hopper;
	required_device<hopper_device> m_ticket;
	output_finder<8> m_lamps;
};

// Nova Desitec games with an undumped DS5002FP: its side of the shared RAM protocol is simulated
class desitec_mcu_sim_state : public play2000_state, public device_serial_interface
{
public:
	desitec_mcu_sim_state(const machine_config &mconfig, device_type type, const char *tag) :
		play2000_state(mconfig, type, tag),
		device_serial_interface(mconfig, *this),
		m_nvram(*this, "nvram")
	{
		rx_w(1);
	}

	void chmppool(machine_config &config) ATTR_COLD;
	void jungleani(machine_config &config) ATTR_COLD;
	void srollnd(machine_config &config) ATTR_COLD;

protected:
	enum class protocol : u8
	{
		PLAY2000, // the protocol of the dumped Play 2000 program
		SROLLND,
		JUNGLEANI
	};

	virtual void machine_start() override ATTR_COLD;
	virtual void machine_reset() override ATTR_COLD;

	void desitec_mcu_sim(machine_config &config) ATTR_COLD;

	// device_serial_interface implementation
	virtual void tra_complete() override;
	virtual void rcv_complete() override;

	protocol m_protocol = protocol::PLAY2000;
	offs_t m_save_flag = 0;
	offs_t m_load_flag = 0;

private:
	enum : u8
	{
		MCU_RESET,
		MCU_READY, // waiting for the 68000 to clear the ready flag
		MCU_RUN,
		MCU_BUSY // jungleani: waiting for the 68000 to clear the command
	};

	static constexpr u32 NVRAM_SIZE = 0x1000;
	static constexpr XTAL MCU_CLOCK = XTAL(11'059'200); // assumed, gives the MicroTouch's 9600 baud with TH1 = 0xfd

	TIMER_CALLBACK_MEMBER(mcu_poll);
	TIMER_CALLBACK_MEMBER(rx_timeout);

	void play2000_poll();
	void srollnd_poll();
	void jungleani_poll();

	void save_area(offs_t nvram_offset, u32 length);
	void load_area(offs_t nvram_offset, u32 length);
	void serial_frame();
	void serial_setup();

	required_device<nvram_device> m_nvram;

	emu_timer *m_mcu_timer = nullptr;
	emu_timer *m_rx_timer = nullptr;
	u8 m_nvram_data[NVRAM_SIZE];

	u8 m_mcu_state = MCU_RESET;

	// serial port of the Play 2000 protocol
	u8 m_th1 = 0; // timer 1 reload value, sets the baud rate
	u8 m_serial_mode = 0; // bit 0: 9-bit frames, bit 2: data bit 7 goes to the ninth bit
	bool m_tb8 = false;
	bool m_tx_busy = false;
	bool m_rx_wait = false; // command 2 is waiting for a byte
	bool m_rx_full = false; // RI
	u8 m_rx_byte = 0; // SBUF
	u8 m_line_ptr = 0; // offset of the next received byte of a line
};

// with a MicroTouch touchscreen on the DS5002FP serial port
class luckyclrs_state : public desitec_mcu_sim_state
{
public:
	luckyclrs_state(const machine_config &mconfig, device_type type, const char *tag) :
		desitec_mcu_sim_state(mconfig, type, tag),
		m_touch(*this, "touch")
	{ }

	void luckyclrs(machine_config &config) ATTR_COLD;

protected:
	// device_serial_interface implementation
	virtual void tra_callback() override;

private:
	required_device<microtouch_device> m_touch;
};

// with dual monitor
class gaelco2_dual_state : public gaelco2_state
{
public:
	gaelco2_dual_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco2_state(mconfig, type, tag)
	{ }

	void touchgo(machine_config &config) ATTR_COLD;
	void touchgo_d5002fp(machine_config &config) ATTR_COLD;

	void init_touchgo() ATTR_COLD;

protected:
	virtual void video_start() override ATTR_COLD;

	u32 screen_update_left(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	u32 screen_update_right(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

private:
	template<unsigned Layer> TILE_GET_INFO_MEMBER(get_tile_info_dual);
	int get_rowscrollmode_yscroll(bool first_screen);

	u32 dual_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, int index);

	void touchgo_map(address_map &map) ATTR_COLD;
};

// with protection RAM
class snowboar_state : public gaelco2_state
{
public:
	snowboar_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco2_state(mconfig, type, tag),
		m_snowboar_protection(*this, "snowboar_prot")
	{ }

	void maniacsqs(machine_config &config) ATTR_COLD;
	void snowboar(machine_config &config) ATTR_COLD;

	void init_snowboara() ATTR_COLD;

protected:
	virtual void machine_start() override ATTR_COLD;

private:
	u16 snowboar_protection_r();
	void snowboar_protection_w(offs_t offset, u16 data, u16 mem_mask = ~0);

	void snowboar_map(address_map &map) ATTR_COLD;

	required_shared_ptr<u16> m_snowboar_protection;

	u32 m_snowboard_latch = 0U;
};

// with gun IO
class bang_state : public gaelco2_state
{
public:
	bang_state(const machine_config &mconfig, device_type type, const char *tag)
		: gaelco2_state(mconfig, type, tag)
		, m_light_x(*this, "LIGHT%u_X", 0U)
		, m_light_y(*this, "LIGHT%u_Y", 0U)
	{}

	void bang(machine_config &config) ATTR_COLD;

protected:
	virtual void machine_start() override ATTR_COLD;

private:
	template <unsigned Which> u16 gun_x();
	template <unsigned Which> u16 gun_y();
	void bang_clr_gun_int_w(u16 data);
	TIMER_DEVICE_CALLBACK_MEMBER(bang_irq);

	void bang_map(address_map &map) ATTR_COLD;

	required_ioport_array<2> m_light_x;
	required_ioport_array<2> m_light_y;

	bool m_clr_gun_int = false;
};

// with ADC
class wrally2_state : public gaelco2_dual_state
{
public:
	wrally2_state(const machine_config &mconfig, device_type type, const char *tag)
		: gaelco2_dual_state(mconfig, type, tag)
		, m_analog(*this, "ANALOG%u", 0U)
	{}

	void wrally2(machine_config &config) ATTR_COLD;

	void init_wrally2() ATTR_COLD;

	template <int N> int wrally2_analog_bit_r();

private:
	void wrally2_adc_clk(int state);
	void wrally2_adc_cs(int state);

	void wrally2_map(address_map &map) ATTR_COLD;

	required_ioport_array<2> m_analog;

	u8 m_analog_ports[2]{};
};

#endif // MAME_GAELCO_GAELCO2_H
