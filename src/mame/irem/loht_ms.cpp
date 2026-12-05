// license:BSD-3-Clause
// copyright-holders:Nicola Salmoria, Tomás García-Merás Capote

/*
    Legend of Hero Tonma (Gaelco bootleg, Modular System)

    As with most of the 'Modular System' setups, the hardware is heavily modified from the original
    and consists of a multi-board stack in a cage, hence different driver. The boards are drawn
    above the ROM definition.

    PCB pictures and DIP switches: https://www.recreativas.org/modular-system-legend-of-hero-tonma-4220-gaelco-sa

    The program is the one of lohtb with the hardware accesses moved. It scrolls two of the three tile
    layers of the MOD 7/4 board and fixes the third one over the status bar, the first four rows of the
    front layer. It clears the third RAM area of the board and doesn't write it again. It converts the
    sprites to a list of 127, and drops the rest: parts of the enemies are missing in the final fight.

    TODO:
    - clocks
    - the PLDs of the MOD 7/4 board, read protected: the stand-ins put the third tile layer in front of
      the sprites, and take its rows below the status bar from the third RAM area
*/

#include "emu.h"

#include "../gaelco/gaelco_ms_mod1.h"
#include "../gaelco/gaelco_ms_mod21.h"
#include "../gaelco/gaelco_ms_mod51.h"
#include "../gaelco/gaelco_ms_mod7.h"
#include "../gaelco/gaelco_ms_mod8.h"

#include "cpu/nec/nec.h"

#include "screen.h"
#include "speaker.h"


namespace {

class loht_ms_state : public driver_device
{
public:
	loht_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_mod1(*this, "mod1"),
		m_mod7(*this, "mod7"),
		m_mod8(*this, "mod8"),
		m_mod21(*this, "mod21"),
		m_mod51(*this, "mod51"),
		m_gfxdecode(*this, "gfxdecode"),
		m_spriteram(*this, "spriteram")
	{ }

	void lohtm(machine_config &config) ATTR_COLD;

private:
	enum : u8 { LAYER_BACK, LAYER_FRONT, LAYER_STATUS };

	required_device<cpu_device> m_maincpu;
	required_device<gaelco_ms_mod1_adpcm_device> m_mod1;
	required_device<gaelco_ms_mod7_device> m_mod7;
	required_device<gaelco_ms_mod8_device> m_mod8;
	required_device<gaelco_ms_mod21_device> m_mod21;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gfxdecode_device> m_gfxdecode;
	required_shared_ptr<u16> m_spriteram;

	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	// the cage pulls IC9 pin 16 low for a sprite pixel
	u32 ic9_cage(bool sprite, u8, u32) { return sprite ? (1U << 16) : 0; }
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void program_map(address_map &map) ATTR_COLD;
	void io_map(address_map &map) ATTR_COLD;
};


void loht_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-11 in attribute bits 0-3, flip Y in bit 6, flip X in bit 7 and X bit 8 in colour byte bit 7
	code |= (attr & 0x0f) << 8;
	flipx = BIT(attr, 7);
	flipy = BIT(attr, 6);
	x8 = BIT(color, 7);
}

u32 loht_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	m_mod51->draw(m_mod7->sprite_bitmap(screen, cliprect), cliprect, *m_gfxdecode->gfx(0));
	m_mod7->mix(bitmap, cliprect, m_gfxdecode->gfx(0)->colorbase());

	return 0;
}


void loht_ms_state::program_map(address_map &map)
{
	map(0x00000, 0x7ffff).rom();
	// the V30 sees the bytes of each word swapped
	map(0x80000, 0x803ff).lrw8(NAME([this] (offs_t offset) -> u8 { return m_mod21->green_red_r(offset ^ 1); }), NAME([this] (offs_t offset, u8 data) { m_mod21->green_red_w(offset ^ 1, data); }));
	map(0x80400, 0x807ff).lrw8(NAME([this] (offs_t offset) -> u8 { return m_mod21->blue_r(offset ^ 1); }), NAME([this] (offs_t offset, u8 data) { m_mod21->blue_w(offset ^ 1, data); }));
	map(0xa0000, 0xa7fff).ram();
	map(0xaa000, 0xaa3ff).ram().share(m_spriteram);
	map(0xd0000, 0xd3fff).rw(m_mod7, FUNC(gaelco_ms_mod7_device::ram_r<0>), FUNC(gaelco_ms_mod7_device::ram_w<0>));
	map(0xd8000, 0xdbfff).rw(m_mod7, FUNC(gaelco_ms_mod7_device::ram_r<1>), FUNC(gaelco_ms_mod7_device::ram_w<1>));
	map(0xdc000, 0xdffff).rw(m_mod7, FUNC(gaelco_ms_mod7_device::ram_r<2>), FUNC(gaelco_ms_mod7_device::ram_w<2>));
	map(0xffff0, 0xfffff).rom();
}

void loht_ms_state::io_map(address_map &map)
{
	map(0x0000, 0x000f).mirror(0x0020).rw(m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_r), FUNC(gaelco_ms_mod1_device_base::host16_w));
	map(0x1000, 0x100f).rw(m_mod7, FUNC(gaelco_ms_mod7_device::regs_r), FUNC(gaelco_ms_mod7_device::regs_w));
	map(0x2000, 0x2000).lw8(NAME([this] (u8 data) { m_maincpu->set_input_line(0, CLEAR_LINE); })); // interrupt acknowledge, the last write of the interrupt routine
}


static INPUT_PORTS_START( lohtm )
	PORT_INCLUDE( gaelco_ms_mod1 )

	PORT_START("SW1") // MOD 1 YM2203 #2 port B
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW1:8,7")
	PORT_DIPSETTING(    0x00, "2" )
	PORT_DIPSETTING(    0x03, "3" )
	PORT_DIPSETTING(    0x02, "4" )
	PORT_DIPSETTING(    0x01, "5" )
	PORT_DIPNAME( 0x04, 0x00, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW1:6")
	PORT_DIPSETTING(    0x04, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPUNUSED_DIPLOC( 0x08, 0x08, "SW1:5" )
	// coin mode 1
	PORT_DIPNAME( 0xf0, 0xf0, DEF_STR( Coinage ) ) PORT_CONDITION("SW2", 0x04, NOTEQUALS, 0x00) PORT_DIPLOCATION("SW1:4,3,2,1")
	PORT_DIPSETTING(    0xa0, DEF_STR( 6C_1C ) )
	PORT_DIPSETTING(    0xb0, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0xc0, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0xd0, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 8C_3C ) )
	PORT_DIPSETTING(    0xe0, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 5C_3C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 3C_2C ) )
	PORT_DIPSETTING(    0xf0, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x40, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(    0x90, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x80, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x70, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x60, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x50, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Free_Play ) )
	// coin mode 2
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Coin_A ) ) PORT_CONDITION("SW2", 0x04, EQUALS, 0x00) PORT_DIPLOCATION("SW1:4,3")
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_1C ) )
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Coin_B ) ) PORT_CONDITION("SW2", 0x04, EQUALS, 0x00) PORT_DIPLOCATION("SW1:2,1")
	PORT_DIPSETTING(    0xc0, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x80, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x40, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 1C_6C ) )

	PORT_START("SW2") // MOD 1 YM2203 #2 port A, the program forces the unused switches
	PORT_DIPUNUSED_DIPLOC( 0x01, 0x01, "SW2:8" ) // flip screen in the original game
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x00, "SW2:7" ) // cabinet type in the original game
	PORT_DIPNAME( 0x04, 0x04, "Coin Mode" ) PORT_DIPLOCATION("SW2:6")
	PORT_DIPSETTING(    0x04, "Mode 1" )
	PORT_DIPSETTING(    0x00, "Mode 2" )
	PORT_DIPNAME( 0x18, 0x18, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:5,4")
	PORT_DIPSETTING(    0x00, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x18, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x10, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x08, DEF_STR( Very_Hard ) )
	PORT_DIPUNUSED_DIPLOC( 0x20, 0x20, "SW2:3" ) // stop mode in the original game
	PORT_DIPNAME( 0x40, 0x40, "Invulnerability" ) PORT_DIPLOCATION("SW2:2")
	PORT_DIPSETTING(    0x40, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW2:1" ) // service mode in the original game
INPUT_PORTS_END


static const gfx_layout spritelayout =
{
	16, 16,
	RGN_FRAC(1, 4),
	4,
	{ RGN_FRAC(3, 4), RGN_FRAC(2, 4), RGN_FRAC(1, 4), RGN_FRAC(0, 4) },
	{ STEP8(0, 1), STEP8(16 * 8, 1) },
	{ STEP16(0, 8) },
	32 * 8
};

static GFXDECODE_START( gfx_loht_ms )
	GFXDECODE_ENTRY( "sprites", 0, spritelayout, 0x100, 16 )
GFXDECODE_END


void loht_ms_state::lohtm(machine_config &config)
{
	// basic machine hardware
	V30(config, m_maincpu, 20_MHz_XTAL / 2); // 8 MHz part, divisor unknown
	m_maincpu->set_addrmap(AS_PROGRAM, &loht_ms_state::program_map);
	m_maincpu->set_addrmap(AS_IO, &loht_ms_state::io_map);

	// video hardware
	screen_device &screen(SCREEN(config, "screen"));
	screen.set_raw(28_MHz_XTAL / 4, 450, 0, 356, 278, 0, 256); // MOD 21/1 PROMs 204 and 209
	screen.set_screen_update(FUNC(loht_ms_state::screen_update));
	screen.set_palette(m_mod21);
	screen.screen_vblank().set_inputline(m_maincpu, 0, ASSERT_LINE);

	GFXDECODE(config, m_gfxdecode, m_mod21, gfx_loht_ms);

	GAELCO_MS_MOD21(config, m_mod21, 28_MHz_XTAL);
	m_mod21->set_screen(screen);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod21);
	m_mod51->list_r().set([this] (offs_t offset) { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(loht_ms_state::sprite_cb));

	GAELCO_MS_MOD7(config, m_mod7);
	m_mod7->set_mod8(m_mod8);
	m_mod7->set_timing(m_mod21);
	m_mod7->set_ram_line(12);
	m_mod7->set_scroll_correction(LAYER_BACK, 1);
	m_mod7->set_scroll_correction(LAYER_FRONT, 3);
	m_mod7->set_scroll_correction(LAYER_STATUS, 3);
	m_mod7->set_ic9_cage(FUNC(loht_ms_state::ic9_cage));

	GAELCO_MS_MOD8(config, m_mod8).set_palette(m_mod21);

	// sound hardware
	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD1_ADPCM(config, m_mod1, 4'000'000); // unknown, no crystal on the board
	m_mod1->set_ym_clock(1'750'000); // unknown, gives the pitch and tempo of the original game
	m_mod1->in_callback<0>().set_ioport("IN0");
	m_mod1->in_callback<1>().set_ioport("IN1");
	m_mod1->in_callback<2>().set_ioport("SW2");
	m_mod1->in_callback<3>().set_ioport("SW1");
	m_mod1->add_route(ALL_OUTPUTS, "mono", 1.0);
}


/*  Legend of Hero Tonma for Ervisa Modular System

 ROM Board (51)
 ___________________________________________________________
 |                      ________________  ________________  |
 |                      |               | |               | |
 |                      | LG 506        | | LG 508        | |
 |                      |_______________| |_______________| |
 |           ::::::::   ________________  ________________  |
 |                      |               | |               | |
 | __                   | LG 505        | | LG 507        | |
 | | |                  |_______________| |_______________| |
 | | |     __________   ________________  ________________  |
 | | |     |_GAL16V8|   |               | |               | |
 | | |                  | EMPTY         | | EMPTY         | |
 | | |                  |_______________| |_______________| |
 | | |     __________   ________________  ________________  |
 | | |     |_GAL16V8|   |               | |               | |
 | | |                  | EMPTY         | | EMPTY         | |
 | | |                  |_______________| |_______________| |
 | | |      _________   ________________  ________________  |
 | | |      |74LS138N   |               | |               | |
 | | |                  | EMPTY         | | EMPTY         | |
 | | |                  |_______________| |_______________| |
 | | |________________  ________________                    |
 | |_||               | |               |                   |
 |    | LG 502        | | LG 504        |                   |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |                   |
 |    | LG 501        | | LG 503        |                   |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |     MODULAR       |
 |    | EMPTY         | | EMPTY         |    SYSTEM 2       |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |                   |
 |    | EMPTY         | | EMPTY         |                   |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |                   |
 |    | EMPTY         | | EMPTY         |                   |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |                   |
 |    | EMPTY         | | EMPTY         |                   |
 |    |_______________| |_______________|                   |
 |__________________________________________________________|

 ROM Board (8)
 __________________________________________________________________________________
 |           :::::::: <- Jumpers                                                   |
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS157N | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 |          |_______________| |_______________| |_______________| |_______________||
 | _______  ________________  ________________  ________________  ________________ |
 | 74LS157N |               | |               | |               | |               ||
 |          | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 | _______  |_______________| |_______________| |_______________| |_______________||
 | 74LS157N ________________  ________________  ________________  ________________ |
 |          |               | |               | |               | |               ||
 | _______  | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 | 74LS157N |_______________| |_______________| |_______________| |_______________||
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS157N | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 |          |_______________| |_______________| |_______________| |_______________||
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS157N | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 |          |_______________| |_______________| |_______________| |_______________||
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS157N | LG 802        | | LG 804        | | LG 806        | | LG 808        ||
 |          |_______________| |_______________| |_______________| |_______________||
 | _______  ________________  ________________  ________________  ________________ |
 | 74LS157N |               | |               | |               | |               ||
 |          | LG 801        | | LG 803        | | LG 805        | | LG 807        ||
 |          |_______________| |_______________| |_______________| |_______________||
 |  _____________________________      _______  _________________________________  |
 |__|                            |____74LS138N_|                                |__|
    |____________________________|             |________________________________|

 CPU Board (6)                                       Board 21/1
 _____________________________________________       ______________________________________________
 |             _______________              __|_     |                                             |
 |             |              |             |   |    |                                             |
 |             | KM62256AP-10 |             |   |    |  ________   _______  ________               |
 |             |______________|   _______   |   |    |  |_EMPTY_| |_EMPTY_| |_EMPTY_|              |
 |  _______   ________________    74LS138N  |   |    |                                             |
 | 74LS367AN  |               |             |   |    |                                             |
 |            | LG 606        |             |   |    |                                             |
 |            |_______________|             |   |    |  ________   _______  ________               |
 |            ________________    _______   |   |    |  |74S74N_| |74LS393N |74LS393N              |
 |  _______   |               |   74LS245N  |   |    |                                             |
 | 74LS367AN  | LG 605        |             |   |    |                                             |
 |            |_______________|             |   |    |                                             |
 |            ________________              |   |    |                                             |
 |  _______   |               |   _______   |   |    |  74LS7273N |82S129_| |82S129_|              |
 | 74LS138N   | LG 604        |   74LS374P  |   |    |               209       204                 |
 |            |_______________|             |   |    |                                             |
 |             _______________              |   |    |                                             |
 |             |              |   _______   |___|    |  ________   _______  ________               |
 |  _______    | KM62256AP-10 |   74LS245N    |      |  74LS74AN    XTAL    74LS367AN              |
 |  GAL16V8    |______________|               |      |            28.00000 MHz                     |
 |    686     ________________                |      |                                             |
 |  _______   |               |   _______     |      |  ________   _______  ________               |
 | 74LS174AN  | LG 603        |   74LS374P    |      |  74LS732B1 74LS368AN AM2148-55DC          __|_
 |            |_______________|               |      |                                           |   |
 |  _______   ________________                |      |                                           |   |
 |  GAL16V8   |               |               |      |  ________   _______  ________             |   |
 |   8638     | LG 602        |   _______     |      |  74LS157N  74S112AN  AM2148-55DC          |   |
 |  _______   |_______________|   74LS138N    |      |                                           |   |
 |  GAL16V8   ________________                |      |                                           |   |
 |   8600     |               |               |      |  ________   _______  ________             |   |
 |  _______   | LG 601        |               |      |  74LS148N  74LS368AN AM2148-55DC          |   |
 |  74LS373N  |_______________|   _______     |      |                                           |   |
 |___________________________     74LS32N     |      |                                           |   |
 ||_________________ _______ |                |      |  ________   _______  ________   ________  |   |
 |||                |74LS373N|    _______     |      |  74LS298P  74LS298P  74LS298P   74LS174N  |   |
 ||| NEC V30        |_______ |    74LS20N     |      |                                           |   |
 |||________________|74LS373N|                |      |                                           |   |
 ||__________________________|                |      |  ________   _______  ________   ________  |   |
 |  _______  ______  _______      _______     |      |  74LS245N  74LS245N  |74LS08P   74LS174N  |   |
 |  |74S74N   XTAL  74LS368AN     74LS132N    |      |                                           |___|
 |__________20.000MHz_________________________|      |_____________________________________________|

 Board 5                                             Sound Board 1/3
 _____________________________________________       ______________________________________________
 |                                            |      |                                             |
 | __________  ________ ________ ________     |      |  ________  ________  ________               |
 | |TO SUB 51| 74LS299N 74LS169N UM2149-1     |      |  74LS107AN |74LS3Z_| |_EMPTY_|              |
 | |_________| ________ ________ ________     |      |                                             |
 |             74LS169J 74LS169N UM2149-1     |      |  ________  __________________               |
 |                                            |      | 74LS368AB1 |                 |              |
 | __________  ________ ________ ________     |      |            | EMPTY           |              |
 | |TO SUB 51| 74LS158N 74LS169N |82S129N <- 502     |  ________  |_________________|              |
 | |_________| ________ ________ ________     |      |  74LS74AN  __________________               |
 |             74LS299N 74LS169N 74LS244N     |      |            |  Z8400BB1       |              |
 |                                            |      |  ________  |  Z80 B CPU      |  ________    |
 | __________  ________ ________ ________     |      | 74HCT157E  |_________________|  |CA324E_|   |
 | |TO SUB 51| 74LS299N 74LS169N 74LS244N     |      |            ________________                 |
 | |_________| ________ ________ ________     |      |  ________  |               |             __ |
 |             |74LS20N UM2149-1 74LS298P     |    105->N82S123N  | LG 1          |             |D||
 |                                            |      |  ________  |_______________|             |I||
 | __________  ________ ________ ________     |      | 74HCT157E  ________________              |P||     SOUND SUB
 | |TO SUB 51| 74LS299N UM2149-1 74LS298P     |      | __________ |               | _____ _____ |S|| _________________
 | |_________|                                |      | |         || SRM2064C-15   |Y3014B Y3014B|-|| | ______          |
 |   ________  ________ ________ ________  __ |      | | SOUND   ||_______________|             |D|| | LM358N     ___  |
 |   74LS273P  |74LS00N 74LS86B1 74LS244N  | ||      | |  SUB    |                              |I|| | .......... |  | |
 |                                         | ||      | |         |                              |P|| |            |OKI |
_|_  ________  ________ ________ ________  |T||    __|_|_________|__________________            |S|| | .......... |M5205
|  | 74LS08B1  74LS158N 74LS74AN |74LS20N  |O||    |   |          | YAMAHA          |           |_|| | ________   |__| |
|  |                                       | ||    |   |          | YM2203C         |              | | 74LS377B1       |
|  | ________  ________ ________ ________  |S||    |   |          |_________________|              | |_________________|
IC64->PAL16R6A 74LS393N 74LS368AN 74LS377N |U||    |   |                                           |
|  |                                       |B||    |   | _______  ________                         |
|  | ________  ________ ________ ________  | ||    |   | |EMPTY_| 74LS74AN                         |
|  | 74LS138N  74LS283N AM2148-55DC EMPTY  |5||    |   |                                           |
|  |                                       |1||    |   |                                           |
|  | ________  ________ ________ ________  | ||    |   |          __________________    _____      |
|  | 74LS175P  74LS283N AM2148-55DC 74LS273P ||    |   | _______  | YAMAHA          |  TDA2003     |
|  |                                       | ||    |   | |EMPTY|  | YM2203C         |              |
|  | ________  ________ ________ ________  |_||    |   |          |_________________|              |
|  | 74LS298P  74LS157N 74LS157N 74LS273P     |    |   |                                           |
|  |                                          |    |   |                                           |
|  | ________  ________ ________ ________     |    |   |                                           |
|  | 74LS158N  74LS169N 74LS169N 74LS245P     |    |   |                                           |
|__|                                          |    |___|        __________________________         |
 |____________________________________________|      |__________| |_|_|_|_|_|_|_|_|_|_|_| |________|
                                                                          PRE-JAMMA
 Board 7/4
 __________________________________________________________
 | _________  _________ __________  _________  _________ __|_
 | 74LS163AP| 74LS163AP||_GAL20V8_| |74S174N_| |74S189N_||   |
 |                         7636                          |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS157N| |74LS288N| |74LS273P| 74LS290B1| |74S189N_||   |
 |                                                       |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS393N| 74LS283N_|74HCTLS373N 74LS298B1| |74S189N_||   |
 |                                                       |   |
 | _________  __________  _____________  _________       |   |
 | |74LS157N| |_GAL16V8_| |KM62256AP-10| |74S174N_|      |   |
 |              7536      |____________| _________       |   |
 | _________  __________  _____________  |74S174N_|      |   |
 | |74LS283N| |74LS245P_| |KM62256AP-10| __________      |   |
 | _________  __________  |____________| |74LS245P_|     |   |
 | |74LS20B1| |74LS245P_|                                |   |
 | _________  __________    __________   _________       |   |
 | |74LS20B1| |74LS374N_|   |74LS273P_|  |74LS74AP|      |   |
 | _________  __________    __________   _________       |___|
 | |74LS04N_| |_GAL16V8_|   |74LS374N_|  |74LS157N|        |
 |               7336                                      |
 | _________  __________    __________   _________         |
 | |74LS00N_| |_GAL16V8_|   |74LS273P_|  74LS367AN       __|_
 |               7236                                    |   |
 | _________  __________    __________   _________       |   |
 | |74LS08B1| |74LS273P_|   |74LS374N_|  |GAL16V8_|      |   |
 |                                          7436         |   |
 | _________  __________    __________   _________       |   |
 | |74LS74AP| |74LS273P_|   74LS367AB1|  74HCTLS373N     |   |
 |                                                       |   |
 | _________  __________    __________   _________       |   |
 | |74LS32P_| |74LS374N_|   74LS367AB1| GAL20V8-25LP     |   |
 |                                          7136         |   |
 | _________  _________  _________  _________  _________ |   |
 | 74LS139AN  |_74S74N_| |74LS157N| |74LS20B1| 74HCTLS373N   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS32N_| |74LS157N|74HCTLS597N 74HCTLS597N 74HCTLS597N  |
 | _________  _________  _________  _________  _________ |   |
 | |74LS748P| |74LS86N_|74HCTLS597N 74HCTLS597N 74HCTLS597N  |
 | _________  _________  _________  _________  _________ |   |
 | |74LS748P| |74LS86N_|74HCTLS597N 74HCTLS597N 74HCTLS597N  |
 |            _________  _________  _________  _________ |   |
 |            |74LS377N|74HCTLS597N 74HCTLS597N 74HCTLS597N  |
 |            _________  _________  _________  _________ |___|
 |            |74LS273P| |74LS169N| |74LS169N| |74LS169N|  |
 |_________________________________________________________|

*/
ROM_START( lohtm ) // really similar to lohtb, even if it runs on 'Modular Hardware'
	ROM_REGION( 0x100000, "maincpu", 0 )
	ROM_LOAD16_BYTE( "6_lg_604.ic17", 0x00001, 0x10000, CRC(7e84b6ce) SHA1(a9a54f045917a191b6d6bbe061fc7a3344efb3bb) )
	ROM_LOAD16_BYTE( "6_lg_605.ic20", 0x20001, 0x10000, CRC(abdcd211) SHA1(6ad79c4ef14d908032e4dbded7696a66fe5d31da) )
	ROM_LOAD16_BYTE( "6_lg_601.ic8",  0x00000, 0x10000, CRC(7e080cb8) SHA1(598bcd8ecebe1922735b61cc1305e8839d9d054e) )
	ROM_LOAD16_BYTE( "6_lg_602.ic11", 0x20000, 0x10000, CRC(150d1178) SHA1(71df3c9a49eb74cf40790e9b4cf7c6260fbd07d6) )
	ROM_LOAD16_BYTE( "6_lg_606.ic26", 0x40001, 0x20000, CRC(714778b5) SHA1(e2eaa35d6b5fa5df5163fe0d7b45fa66667f9947) )
	ROM_RELOAD(                       0xc0001, 0x20000 )
	ROM_LOAD16_BYTE( "6_lg_603.ic25", 0x40000, 0x20000, CRC(2f049b03) SHA1(21047cb10912b1fc23795673af3ea7de249328b7) )
	ROM_RELOAD(                       0xc0000, 0x20000 )

	ROM_REGION( 0x10000, "mod1", 0 ) // Z80 program and samples, on MOD 1 board
	ROM_LOAD( "1_lg_1.ic12",  0x00000, 0x10000, CRC(7aa26b54) SHA1(01df7ea6443bbc775d5592edc32816853c857189) )

	ROM_REGION( 0x20, "mod1:prom", 0 )
	ROM_LOAD( "1_105_82s123n.ic20", 0x00, 0x20, CRC(14d72781) SHA1(372dc021d8aaf4aa6fd46e69a3d8f1c68113426f) )

	ROM_REGION( 0x080000, "sprites", ROMREGION_INVERT ) // on MOD 5/1 board
	ROM_LOAD( "5_lg_501.ic5",   0x00000, 0x10000, CRC(df5ac5ee) SHA1(5b45417ada402047d97dfb6cee6545686ad26e37) )
	ROM_LOAD( "5_lg_503.ic14",  0x20000, 0x10000, CRC(45220b01) SHA1(83715cf155f91c82067d69f14b3b01ed77777b7d) )
	ROM_LOAD( "5_lg_505.ic20",  0x40000, 0x10000, CRC(25b85cfc) SHA1(c7a9962165379193dc6553ed1f977795a79e0f78) )
	ROM_LOAD( "5_lg_507.ic26",  0x60000, 0x10000, CRC(763fa4ec) SHA1(2d72b1b41f24ae299fde23869942c0b6bbb82363) )
	ROM_LOAD( "5_lg_502.ic6",   0x10000, 0x10000, CRC(d7ecf849) SHA1(ab86a88eae21e054d4e8a740a60c7c6c198232d4) )
	ROM_LOAD( "5_lg_504.ic15",  0x30000, 0x10000, CRC(35d1a808) SHA1(9378ff000104ecfb842b3b884197be82c43a01b4) )
	ROM_LOAD( "5_lg_506.ic21",  0x50000, 0x10000, CRC(464d8579) SHA1(b5981f4865ee5439f0e330091927e6d97d29933f) )
	ROM_LOAD( "5_lg_508.ic27",  0x70000, 0x10000, CRC(a73568c7) SHA1(8fe1867256708cc1ed76d1bed5566b1852b47c40) )

	// the PLDs of the board are read protected
	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on MOD 7/4 board
	ROM_LOAD( "7_7136_gal20v8-25lp.ic7",  0x000, 0x157, NO_DUMP )
	ROM_LOAD( "7_7436_gal16v8.ic9",       0x200, 0x117, NO_DUMP )
	ROM_LOAD( "7_7636_gal20v8-25lp.ic44", 0x400, 0x157, NO_DUMP )
	ROM_LOAD( "7_7236_gal20v8-25lp.ic54", 0x600, 0x157, NO_DUMP )
	ROM_LOAD( "7_7336_gal16v8.ic55",      0x800, 0x117, NO_DUMP )
	ROM_LOAD( "7_7536_gal16v8.ic59",      0xa00, 0x117, NO_DUMP )
	// not dumped, contents that fit the program and the graphics
	// IC7: back layer in EPROM row 1, the other ones in row 0
	ROM_FILL( 0x000, 0x02, 0x00 )
	ROM_FILL( 0x002, 0x01, 0x0a )
	ROM_FILL( 0x003, 0x01, 0x92 )
	ROM_FILL( 0x009, 0x01, 0xdf )
	ROM_FILL( 0x031, 0x01, 0xfd )
	ROM_FILL( 0x0ad, 0x01, 0xbf )
	ROM_FILL( 0x123, 0x01, 0xfd )
	ROM_FILL( 0x144, 0x0a, 0x00 )
	ROM_FILL( 0x14e, 0x02, 0x02 )
	ROM_FILL( 0x152, 0x05, 0x02 )
	// IC9: from the top, the status layer, the sprites (pin 16), the front layer and the back one
	ROM_FILL( 0x200, 0x02, 0x00 )
	ROM_FILL( 0x202, 0x01, 0x08 )
	ROM_FILL( 0x203, 0x01, 0x92 )
	ROMX_FILL( 0x208, 0x0e1, 0xf7, ROM_SKIP(13) )
	ROMX_FILL( 0x209, 0x0e1, 0xbf, ROM_SKIP(13) )
	ROM_FILL( 0x20a, 0x01, 0xfe )
	ROM_FILL( 0x248, 0x01, 0xfb )
	ROM_FILL( 0x264, 0x01, 0xf3 )
	ROM_FILL( 0x2ea, 0x01, 0xfd )
	ROM_FILL( 0x2ee, 0x17, 0x00 )
	ROM_FILL( 0x30e, 0x03, 0x03 )
	ROM_FILL( 0x311, 0x01, 0x01 )
	// IC44: 64 x 64 tiles a layer, the back one in the second RAM area, the front one in the first, and the status one in the
	// first for rows 0-3 and in the third, which the program keeps blank, below them
	ROM_FILL( 0x400, 0x02, 0x00 )
	ROM_FILL( 0x402, 0x01, 0x0a )
	ROM_FILL( 0x403, 0x20, 0x92 )
	ROM_FILL( 0x427, 0x01, 0xfd )
	ROM_FILL( 0x436, 0x01, 0xdf )
	ROMX_FILL( 0x455, 0x00b, 0xfd, ROM_SKIP(9) )
	ROMX_FILL( 0x458, 0x079, 0xfd, ROM_SKIP(14) )
	ROM_FILL( 0x459, 0x01, 0x7f )
	ROMX_FILL( 0x45d, 0x079, 0xee, ROM_SKIP(14) )
	ROMX_FILL( 0x462, 0x0c4, 0xdf, ROM_SKIP(14) )
	ROMX_FILL( 0x47d, 0x006, 0xdf, ROM_SKIP(4) )
	ROM_FILL( 0x487, 0x01, 0xf7 )
	ROM_FILL( 0x4a5, 0x01, 0x7f )
	ROMX_FILL( 0x4ab, 0x006, 0xfd, ROM_SKIP(4) )
	ROMX_FILL( 0x4ce, 0x00b, 0xdf, ROM_SKIP(9) )
	ROMX_FILL( 0x4d3, 0x052, 0xf7, ROM_SKIP(8) )
	ROM_FILL( 0x4fd, 0x01, 0x6e )
	ROM_FILL( 0x505, 0x01, 0x7f )
	ROM_FILL( 0x520, 0x01, 0xae )
	ROMX_FILL( 0x526, 0x010, 0xf7, ROM_SKIP(4) )
	ROMX_FILL( 0x528, 0x005, 0xbf, ROM_SKIP(3) )
	ROMX_FILL( 0x52a, 0x010, 0xee, ROM_SKIP(4) )
	ROMX_FILL( 0x533, 0x005, 0xfb, ROM_SKIP(3) )
	ROM_FILL( 0x53b, 0x13, 0x00 )
	ROM_FILL( 0x54f, 0x01, 0x04 )
	ROM_FILL( 0x550, 0x04, 0x07 )
	ROMX_FILL( 0x554, 0x003, 0x0a, ROM_SKIP(1) )
	// IC54: colour in attribute bits 0-3
	ROM_FILL( 0x600, 0x02, 0x00 )
	ROM_FILL( 0x602, 0x01, 0x0a )
	ROM_FILL( 0x603, 0x01, 0x92 )
	ROM_FILL( 0x6aa, 0x01, 0xdf )
	ROMX_FILL( 0x6ad, 0x079, 0xfd, ROM_SKIP(9) )
	ROM_FILL( 0x6b0, 0x01, 0x7f )
	ROMX_FILL( 0x6b2, 0x051, 0xfe, ROM_SKIP(9) )
	ROM_FILL( 0x6d2, 0x01, 0xfd )
	ROM_FILL( 0x6d9, 0x01, 0xf7 )
	ROM_FILL( 0x6f9, 0x01, 0xdf )
	ROM_FILL( 0x701, 0x01, 0x7f )
	ROM_FILL( 0x721, 0x01, 0xfd )
	ROM_FILL( 0x72a, 0x01, 0xf6 )
	ROM_FILL( 0x744, 0x0d, 0x00 )
	ROM_FILL( 0x752, 0x05, 0x06 )
	// IC55: flips in code bits 14 and 15
	ROM_FILL( 0x800, 0x02, 0x00 )
	ROM_FILL( 0x802, 0x01, 0x08 )
	ROM_FILL( 0x803, 0x01, 0x92 )
	ROMX_FILL( 0x849, 0x043, 0xfd, ROM_SKIP(5) )
	ROMX_FILL( 0x869, 0x043, 0xdf, ROM_SKIP(5) )
	ROM_FILL( 0x904, 0x0a, 0x00 )
	ROM_FILL( 0x910, 0x07, 0x02 )
	// IC59: RAM areas and word lines of the CPU board
	ROM_FILL( 0xa00, 0x02, 0x00 )
	ROM_FILL( 0xa02, 0x01, 0x08 )
	ROM_FILL( 0xa03, 0x01, 0x92 )
	ROMX_FILL( 0xa07, 0x0a1, 0xef, ROM_SKIP(15) )
	ROM_FILL( 0xa08, 0x01, 0xf7 )
	ROMX_FILL( 0xa28, 0x083, 0xfd, ROM_SKIP(12) )
	ROMX_FILL( 0xa48, 0x083, 0xdf, ROM_SKIP(12) )
	ROM_FILL( 0xacb, 0x01, 0xef )
	ROM_FILL( 0xacf, 0x01, 0x9f )
	ROM_FILL( 0xad1, 0x34, 0x00 )
	ROM_FILL( 0xb0e, 0x06, 0x03 )

	ROM_REGION( 0x1c0000, "mod8", ROMREGION_ERASEFF ) // on MOD 8 board
	ROM_LOAD32_BYTE( "8_lg_807.ic37", 0x00000, 0x10000, CRC(1c113901) SHA1(3d4ce2ac6cdad0e1b0a21ffb062f9c92700adcf4) )
	ROM_LOAD32_BYTE( "8_lg_805.ic30", 0x00001, 0x10000, CRC(7096d390) SHA1(f4a16bf8aef7a1a65619ab022cbdb67d2f191888) )
	ROM_LOAD32_BYTE( "8_lg_803.ic22", 0x00002, 0x10000, CRC(73391e8a) SHA1(53ca89b8a10895f817ecdb9fa5eef462edb94ae6) )
	ROM_LOAD32_BYTE( "8_lg_801.ic15", 0x00003, 0x10000, CRC(359f17d4) SHA1(2875ba48395e7faa1a58404475be936dcca45ed1) )
	ROM_LOAD32_BYTE( "8_lg_808.ic36", 0x40000, 0x10000, CRC(f923183c) SHA1(a6b578191864aefa81e0cad3ba12a2ca491c91cf) )
	ROM_LOAD32_BYTE( "8_lg_806.ic29", 0x40001, 0x10000, CRC(34854262) SHA1(37436c12579fb41d22a1596b495f065959c14a26) )
	ROM_LOAD32_BYTE( "8_lg_804.ic21", 0x40002, 0x10000, CRC(4f75a26a) SHA1(79c09a1ad3a6f9cfbd07cb527bbd89d2478ce582) )
	ROM_LOAD32_BYTE( "8_lg_802.ic14", 0x40003, 0x10000, CRC(4d5e9b53) SHA1(3e3977bab7a66ed0171afcd555d181960e338749) )

	ROM_REGION( 0x200, "mod21", 0 ) // on MOD 21/1 board
	ROM_LOAD( "21_204_82s129an.ic4",      0x000, 0x100, CRC(74470450) SHA1(40b0e0991090733f8190ad7efcb500bd109c2a7e) )
	ROM_LOAD( "21_209_82s129an.ic12",     0x100, 0x100, CRC(7922a7ab) SHA1(e7ec2b1fc61bd7d2cf921bfc50d975f91b938e8a) )

	ROM_REGION( 0x104, "plds", ROMREGION_ERASEFF )
	ROM_LOAD( "51_p0503_pal16r6.ic46",       0x000, 0x104, CRC(07eb86d2) SHA1(482eb325df5bc60353bac85412cf45429cd03c6d) )
	// these were read protected
	ROM_LOAD( "5_5136_gal16v8-25lp.ic9",   0x0, 0x1, NO_DUMP )
	ROM_LOAD( "5_5236_gal16v8-25lp.ic8",   0x0, 0x1, NO_DUMP )
	ROM_LOAD( "6_686_gal16v8.ic13",        0x0, 0x1, NO_DUMP )
	ROM_LOAD( "6_8638_gal16v8.ic7",        0x0, 0x1, NO_DUMP )
	ROM_LOAD( "6_subcpu_8600_gal16v8.ic3", 0x0, 0x1, NO_DUMP )
ROM_END

} // anonymous namespace


GAME( 1989, lohtm, loht, lohtm, lohtm, loht_ms_state, empty_init, ROT0, "bootleg (Gaelco / Ervisa)", "Legend of Hero Tonma (Gaelco bootleg, Modular System)", MACHINE_SUPPORTS_SAVE )
