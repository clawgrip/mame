// license:BSD-3-Clause
// copyright-holders:David Haywood, Angelo Salese

/*
    Toki (Modular System)

    as with most of the 'Modular System' setups, the hardware is heavily modified from the original
    and consists of a multi-board stack in a cage, hence different driver.
    Update: it doesn't seem all that different than tokib, the differences are:
    * paletteram;
    * video registers;
    * sprite chip interface (basically shifting all the ports, why even?);
    * switching from YM3812 to a double YM2203 setup;

    TODO:
    - Subclass with tokib_state in toki.cpp driver;
    - Sound needs improvements:
        * meaning of port A/B of the two YMs;
        * MSM playback;
        * improve comms;
        * ROM bank;
        * One of the above for the scratchy sounds that happens from time to time;
        * Mixing;
    - Ranking screen has wrong colors, btanb?
    - "bajo licencia" -> "under license" ... from whoever developed Modular System or TAD itself?

    NOTES:
    PCB lacks raster effect on title screen (like toki bootlegs)

    BOARDS

 Board 5-1
 ___________________________________________________________
 |                      ________________  ________________  |
 |                      |               | |               | |
 |                      | TK-512        | | TK-516        | |
 |                      |_______________| |_______________| |
 |           ::::::::   ________________  ________________  |
 |                      |               | |               | |
 | __                   | TK-511        | | TK-515        | |
 | | |                  |_______________| |_______________| |
 | | |     __________   ________________  ________________  |
 | | |     |_GAL16V8|   |               | |               | |
 | | |        5140      | TK-510        | | TK-514        | |
 | | |                  |_______________| |_______________| |
 | | |     __________   ________________  ________________  |
 | | |     |_GAL16V8|   |               | |               | |
 | | |        5240      | TK-509        | | TK-513        | |
 | | |                  |_______________| |_______________| |
 | | |      _________   ________________  ________________  |
 | | |      |74LS138N   |               | |               | |
 | | |                  | EMPTY         | | EMPTY         | |
 | | |                  |_______________| |_______________| |
 | | |________________  ________________                    |
 | |_||               | |               |                   |
 |    | TK-504        | | TK-508        |                   |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |                   |
 |    | TK-503        | | TK-507        |                   |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |     MODULAR       |
 |    | TK-502        | | TK-506        |    SYSTEM 2       |
 |    |_______________| |_______________|                   |
 |    ________________  ________________                    |
 |    |               | |               |                   |
 |    | TK-501        | | TK-505        |                   |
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

 Board 8
 __________________________________________________________________________________
 |           :::::::: <- Jumpers                                                   |
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS175N | TK-825        | | TK-826        | | TK-827        | | TK-828        ||
 |          |_______________| |_______________| |_______________| |_______________||
 | _______  ________________  ________________  ________________  ________________ |
 | 74LS175N |               | |               | |               | |               ||
 |          | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 | _______  |_______________| |_______________| |_______________| |_______________||
 | 74LS175N ________________  ________________  ________________  ________________ |
 |          |               | |               | |               | |               ||
 | _______  | EMPTY         | | EMPTY         | | EMPTY         | | EMPTY         ||
 | 74LS175N |_______________| |_______________| |_______________| |_______________||
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS175N | TK-813        | | TK-814        | | TK-815        | | TK-816        ||
 |          |_______________| |_______________| |_______________| |_______________||
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS175N | TK-809        | | TK-810        | | TK-811        | | TK-812        ||
 |          |_______________| |_______________| |_______________| |_______________||
 |          ________________  ________________  ________________  ________________ |
 | _______  |               | |               | |               | |               ||
 | 74LS175N | TK-805        | | TK-806        | | TK-807        | | TK-808        ||
 |          |_______________| |_______________| |_______________| |_______________||
 | _______  ________________  ________________  ________________  ________________ |
 | 74LS175N |               | |               | |               | |               ||
 |          | TK-801        | | TK-803        | | TK-805        | | TK-807        ||
 |          |_______________| |_______________| |_______________| |_______________||
 |  _____________________________      _______  _________________________________  |
 |__|                            |____74LS138N_|                                |__|
    |____________________________|             |________________________________|

 CPU Board 6/1                                       Board 21/1
 _____________________________________________       ______________________________________________
 |             _______________              __|_     |                                             |
 |             |              |             |   |    |                                             |
 |             |CXK58256PM-12 |             |   |    |   ________   _______  ________              |
 |             |______________|   _______   |   |    |   |_EMPTY_| |_EMPTY_| |_EMPTY_|             |
 |  _______   ________________    74LS138N  |   |    |                                             |
 | 74LS367AN  |               |             |   |    |                                             |
 |            | TK-601        |             |   |    |                                             |
 |            |_______________|             |   |    |   ________   _______  ________              |
 |            ________________    _______   |   |    |   |74S74N_| 74LS393B1 74LS393B1             |
 |  _______   |               |   74LS245B1 |   |    |                                             |
 | 74LS367AN  | TK-602        |             |   |    |                                             |
 |            |_______________|             |   |    |                                             |
 |            ________________              |   |    |                                             |
 |  _______   |               |   _______   |   |    |   74LS7273N |82S129_| |82S129_|             |
 | 74LS138N   | TK-603        |   74LS374N  |   |    |                202       201                |
 |            |_______________|             |   |    |                                             |
 |             _______________              |   |    |                                             |
 |             |              |   _______   |___|    |   ________   _______  ________              |
 |  _______    |CXK58256PM-12 |   74LS245B1   |      |   74LS74AN    XTAL    74LS367AB1            |
 |  GAL16V8    |______________|               |      |             20.000 MHz                      |
 |    604     ________________                |      |                                             |
 |  _______   |               |   _______     |      |   ________   _______  ________              |
 | 74LS174N   | TK-604        |   74LS374N    |    __|_  74LS732B1 74LS368AB1 NMC2148HJ-3          |
 |            |_______________|               |    |   |                                           |
 |  _______   ________________                |    |   |                                           |
 |  PAL16V8   |               |               |    |   |  ________   _______  ________             |
 |    640     | TK-605        |   _______     |    |   |  74LS157N  74S112N  AM2148-45DC           |
 |            |_______________|   74LS138N    |    |   |                                           |
 |            ________________                |    |   |                                           |
 |            |               |               |    |   |  ________   _______  ________             |
 |            | TK-606        |               |    |   |  74LS148N  74LS368AB1 AM2148-45DC         |
 |            |_______________|   _______     |    |   |                                           |
 | ___________________________    74LS32N     |    |   |                                           |
 | |                          |               |    |   |  ________   _______  ________   ________  |
 | |       TS68000CP12        |   _______     |    |   |  74LS298N  74LS298N  74LS298N   74LS174N  |
 | |__________________________|   74LS20P     |    |   |                                           |
 |                                            |    |   |                                           |
 |  _______   ______   _______    _______     |    |   |  ________   _______  ________   ________  |
 |  |74F74N    XTAL   74LS368AB1  74LS132B1   |    |   |  74LS245B1 74LS245B1 |74LS08N   74LS174N  |
 |           20.000MHz                        |    |___|                                           |
 |____________________________________________|      |_____________________________________________|

 Board 51/3                                          Sound Board 1/3
 _____________________________________________       ______________________________________________
 |                                            |      |                                             |
 | __________  ________ ________ ________     |      |  ________  ________  ________               |
 | |TO SUB 51| 74LS299N 74LS169N |D2149D_|    |      |  74LS107AN GD74LS32| |_EMPTY_|              |
 | |_________| ________ ________ ________     |      |                                             |
 |             74LS169N 74LS169N |D2149D_|    |      |  ________  __________________               |
 |                                            |      | 74LS368AB1 |                 |              |
 | __________  ________ ________ ________     |      |            | EMPTY           |              |
 | |TO SUB 51| 74LS158N 74LS169N |82S129AN <- 502    |  ________  |_________________|              |
 | |_________| ________ ________ ________     |      |  74LS74AN  __________________               |
 |             74LS299N 74LS169N 74LS244N     |      |            |  Z8400BB1       |              |
 |                                            |      |  ________  |  Z80 B CPU      |  ________    |
 | __________  ________ ________ ________     |      | 74HCT157P  |_________________|  |LM324M_|   |
 | |TO SUB 51| 74LS299N 74LS169N 74LS244N     |      |            ________________                 |
 | |_________| ________ ________ ________     |      |  ________  |               |             __ |
 |             74LS20B1 |D2149D| 74LS298P     |  P0110->N82S123N  | TK-101        |             |D||
 |                                            |      |  ________  |_______________|             |I||
 | __________  ________ ________ ________     |      | 74HCT157P  ________________              |P||  SOUND SUB
 | |TO SUB 51| 74LS299N |D2149D| 74LS298P     |      | __________ |               | _____ _____ |S|| _________________
 | |_________|                                |      | |         || SRM2064C-15   |Y3014B Y3014B|-|| | ______          |
 |   ________  ________ ________ ________  __ |      | | SOUND   ||_______________|             |D|| | LM358N     ___  |
 |   74LS273P  |74LS00N 74LS86B1 74LS244N  | ||      | |  SUB    |                              |I|| | .......... |  | |
 |                                         | ||      | |         |                              |P|| |            |OKI |
_|_  ________  ________ ________ ________  |T||    __|_|_________|__________________            |S|| | .......... |M5205
|  | |74LS08N  74LS158N 74LS74AN 74LS20B1  |O||    |   |          | YAMAHA          |           |_|| | ________   |__| |
|  |                                       | ||    |   |          | YM2203C         |              | | 74LS377N        |
|  | ________  ________ ________ ________  |S||    |   |          |_________________|              | |_________________|
IC46->PAL16V8H 74LS393N 74LS368AP 74LS377B1|U||    |   |                                           |
|  |                                       |B||    |   | _______  ________                         |
|  | ________  ________ ________ ________  | ||    |   | |EMPTY_| 74LS74AN                         |
|  | 74LS138N  74LS283N |D2149D| |_EMPTY_| |5||    |   |                                           |
|  |                                       |1||    |   |                                           |
|  | ________  ________ ________ ________  | ||    |   |          __________________    _____      |
|  | 74LS175B1 74LS283N |D2149D| 74LS273B1 | ||    |   | _______  | YAMAHA          |  TDA2003     |
|  |                                       | ||    |   | |EMPTY|  | YM2203C         |              |
|  | ________  ________ ________ ________  |_||    |   |          |_________________|              |
|  | 74LS298N  74LS157N 74LS157N 74LS273B1    |    |   |                                           |
|  |                                          |    |   |                                           |
|  | ________  ________ ________ ________     |    |   |                                           |
|  | 74LS158P  74LS169N 74LS169N 74LS245N     |    |   |                                           |
|__|                                          |    |___|        __________________________         |
 |____________________________________________|      |__________| |_|_|_|_|_|_|_|_|_|_|_| |________|
                                                                          PRE-JAMMA
 Board 7/4
 __________________________________________________________
 | _________  _________ __________  _________  _________ __|_
 | 74LS163AN| 74LS163AN||_GAL20V8_| |74S174N_| |74S189BN||   |
 |                         7636                          |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS157N| |74LS288B1 |74LS273P| 74LS290B1| |74S189VN||   |
 |                                                       |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS393N| 74LS283B1 74HCTLS373N 74LS298B1| |74S189BN||   |
 |                                                       |   |
 | _________  __________  _____________  _________       |   |
 | |74LS157N| |_PAL16V8_| |D43256C-12L | |74S174N_|      |   |
 | _________  __7540____  |____________| _________       |   |
 | |74LS283B1 |74LS245B1| _____________  |74S174N_|      |   |
 | _________  __________  |D43256C-12L | __________      |   |
 | |74LS08N_| |74LS245B1| |____________| |74LS245B1|     |   |
 | _________  __________    __________   _________       |   |
 | |74LS20B1| |74LS374B1|   |74LS273B1|  |74LS74AN|      |   |
 |                                                       |   |
 | _________  __________    __________   _________       |___|
 | |74LS04N_| |PALCE16V8|   |74LS374B1|  |74LS157N|        |
 |               7340                                      |
 | _________  __________    __________   _________         |
 | |74LS00B1| |_GAL10V8_|   |74LS273B1|  74LS367AN       __|_
 |               7240                                    |   |
 | _________  __________    __________   _________       |   |
 | |74LS08N_| |74LS273B1|   |74LS374B1|  PALCE16V8|      |   |
 |                                          7440         |   |
 | _________  __________    __________   _________       |   |
 | |74LS74AN| |74LS273B1|   74LS367AN_|  74HCTLS373N     |   |
 |                                                       |   |
 | _________  __________    __________   _________       |   |
 | |74LS32N_| |74LS374B1|   74LS367AN_| GAL20V8-25LP     |   |
 |                                          7140         |   |
 | _________  _________  _________  _________  _________ |   |
 | 74LS139B1  |_74F74N_| |74LS157N| |74LS20B1| 74HCT373N |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS32N_| |74LS157N|  74HCT597E 74HCT597E 74HCT597E  |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS74AN| |74LS86N_|  74HCT597E 74HCT597E 74HCT597E  |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS74AN| |74LS86N_|  74HCT597E 74HCT597E 74HCT597E  |   |
 |            _________  _________  _________  _________ |   |
 |            74LS377B1   74HCT597E 74HCT597E 74HCT597E  |   |
 |            _________  _________  _________  _________ |___|
 |            74LS273B1  74LS169BN  74LS169BN  74LS169BN   |
 |_________________________________________________________|

*/

#include "emu.h"

#include "../gaelco/gaelco_ms_mod1.h"
#include "../gaelco/gaelco_ms_mod21.h"
#include "../gaelco/gaelco_ms_mod51.h"
#include "../gaelco/gaelco_ms_mod61.h"

#include "cpu/m68000/m68000.h"

#include "screen.h"
#include "speaker.h"
#include "tilemap.h"


namespace {

class toki_ms_state : public driver_device
{
public:
	toki_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag)
		, m_maincpu(*this, "maincpu")
		, m_mod1(*this, "mod1")
		, m_mod21(*this, "mod21")
		, m_mod51(*this, "mod51")
		, m_mod6(*this, "mod6")
		, m_screen(*this, "screen")
		, m_gfxdecode(*this, "gfxdecode")
		, m_bk1vram(*this, "bk1vram", 0x800, ENDIANNESS_BIG)
		, m_bk2vram(*this, "bk2vram", 0x800, ENDIANNESS_BIG)
		, m_vram(*this, "vram", 0x800, ENDIANNESS_BIG)
		, m_spriteram(*this, "spriteram", 0x400, ENDIANNESS_BIG)
		, m_scrollram(*this, "scrollram", 0x10, ENDIANNESS_BIG)
	{ }

	void tokim(machine_config &config) ATTR_COLD;
	void init_tokim() ATTR_COLD;

private:
	required_device<cpu_device> m_maincpu;
	required_device<gaelco_ms_mod1_adpcm_device> m_mod1;
	required_device<gaelco_ms_mod21_device> m_mod21;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;
	required_device<screen_device> m_screen;

	required_device<gfxdecode_device> m_gfxdecode;
	memory_share_creator<u16> m_bk1vram;
	memory_share_creator<u16> m_bk2vram;
	memory_share_creator<u16> m_vram;
	memory_share_creator<u16> m_spriteram;
	memory_share_creator<u16> m_scrollram;

	virtual void video_start() override ATTR_COLD;

	TILE_GET_INFO_MEMBER(get_bk1_info);
	TILE_GET_INFO_MEMBER(get_bk2_info);
	TILE_GET_INFO_MEMBER(get_tile_info);
	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	void bk1vram_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	void bk2vram_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	void vram_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	tilemap_t *m_bk1_tilemap = nullptr;
	tilemap_t *m_bk2_tilemap = nullptr;
	tilemap_t *m_tx_tilemap = nullptr;

	uint32_t screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void tokim_map(address_map &map) ATTR_COLD;
	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;

	void descramble_16x16tiles(uint8_t* src, int len);
};

TILE_GET_INFO_MEMBER(toki_ms_state::get_tile_info)
{
	u16 code = (m_vram[tile_index] & 0xfff) | 0x1000;
	u8 color = (m_vram[tile_index] >> 12);

	tileinfo.set(0, code, color, 0);
}

TILE_GET_INFO_MEMBER(toki_ms_state::get_bk1_info)
{
	int tile = m_bk1vram[tile_index];
	int color = (tile >> 12) & 0xf;

	tile &= 0xfff;

	tileinfo.set(2,
			tile,
			color,
			0);
}

TILE_GET_INFO_MEMBER(toki_ms_state::get_bk2_info)
{
	int tile = m_bk2vram[tile_index];
	int color = (tile >> 12) & 0xf;

	tile &= 0xfff;

	tileinfo.set(3,
			tile,
			color,
			0);
}

void toki_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-11 in attribute bits 0-3 and bit 12 in bit 5, flip X in bit 6, X bit 8 inverted in colour bit 7
	code |= ((attr & 0x0f) << 8) | (BIT(attr, 5) << 12);
	flipx = BIT(attr, 6);
	x8 = BIT(~color, 7);
}

void toki_ms_state::video_start()
{
	m_tx_tilemap = &machine().tilemap().create(*m_gfxdecode, tilemap_get_info_delegate(*this, FUNC(toki_ms_state::get_tile_info)), TILEMAP_SCAN_ROWS, 8, 8, 32, 32);
	m_bk1_tilemap = &machine().tilemap().create(*m_gfxdecode, tilemap_get_info_delegate(*this, FUNC(toki_ms_state::get_bk1_info)), TILEMAP_SCAN_ROWS, 16, 16, 32, 32);
	m_bk2_tilemap = &machine().tilemap().create(*m_gfxdecode, tilemap_get_info_delegate(*this, FUNC(toki_ms_state::get_bk2_info)), TILEMAP_SCAN_ROWS, 16, 16, 32, 32);

	m_bk1_tilemap->set_transparent_pen(15);
	m_bk2_tilemap->set_transparent_pen(15);
	m_tx_tilemap->set_transparent_pen(15);
}

uint32_t toki_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	bitmap.fill(m_mod21->black_pen());
	m_bk1_tilemap->set_scrollx(0, (0x33-m_scrollram[0]) & 0x1ff );
	m_bk1_tilemap->set_scrolly(0, (511-m_scrollram[1]) & 0x1ff );
	m_bk2_tilemap->set_scrollx(0, (0x31-m_scrollram[2]) & 0x1ff );
	m_bk2_tilemap->set_scrolly(0, (511-m_scrollram[3]) & 0x1ff );

	if (m_scrollram[4] & 1)
	{
		m_bk2_tilemap->draw(screen, bitmap, cliprect, TILEMAP_DRAW_OPAQUE, 0);
		m_bk1_tilemap->draw(screen, bitmap, cliprect, 0, 0);
	}
	else
	{
		m_bk1_tilemap->draw(screen, bitmap, cliprect, TILEMAP_DRAW_OPAQUE, 0);
		m_bk2_tilemap->draw(screen, bitmap, cliprect, 0, 0);
	}
	m_mod51->draw(bitmap, cliprect, *m_gfxdecode->gfx(1));
	m_tx_tilemap->draw(screen, bitmap, cliprect, 0, 0);

	return 0;
}

void toki_ms_state::bk1vram_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_bk1vram[offset]);
	m_bk1_tilemap->mark_tile_dirty(offset);
}

void toki_ms_state::bk2vram_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_bk2vram[offset]);
	m_bk2_tilemap->mark_tile_dirty(offset);
}

void toki_ms_state::vram_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_vram[offset]);
	m_tx_tilemap->mark_tile_dirty(offset);
}

void toki_ms_state::tokim_map(address_map &map)
{
	map(0x0a0000, 0x0a005f).nopw(); // scrollram left-over?
}

void toki_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	switch (select)
	{
	case 0x8: // MOD 21/1 palette
		space.install_readwrite_handler(start, start + 0x3ff,
				read8sm_delegate(*m_mod21, FUNC(gaelco_ms_mod21_device::green_red_r)), write8sm_delegate(*m_mod21, FUNC(gaelco_ms_mod21_device::green_red_w)));
		space.install_readwrite_handler(start + 0x400, start + 0x7ff,
				read8sm_delegate(*m_mod21, FUNC(gaelco_ms_mod21_device::blue_r)), write8sm_delegate(*m_mod21, FUNC(gaelco_ms_mod21_device::blue_w)));
		break;

	case 0x9: // MOD 51 sprite list
		space.install_ram(start, start + 0x3ff, m_spriteram.target());
		break;

	case 0xa: // scroll registers
		space.install_ram(start, start + 0x00f, m_scrollram.target());
		break;

	case 0xb: // second background and text layers
		space.install_rom(start, start + 0x7ff, m_bk2vram.target());
		space.install_write_handler(start, start + 0x7ff, write16s_delegate(*this, FUNC(toki_ms_state::bk2vram_w)));
		space.install_rom(start + 0x800, start + 0xfff, m_vram.target());
		space.install_write_handler(start + 0x800, start + 0xfff, write16s_delegate(*this, FUNC(toki_ms_state::vram_w)));
		break;

	case 0xc: // first background layer
		space.install_rom(start + 0x800, start + 0xfff, m_bk1vram.target());
		space.install_write_handler(start + 0x800, start + 0xfff, write16s_delegate(*this, FUNC(toki_ms_state::bk1vram_w)));
		break;

	case 0xf: // MOD 1, A1-A3
		space.install_readwrite_handler(start, end, 0x00000f, 0, 0,
				read16sm_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_r)), write16s_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_w)));
		break;
	}
}

static INPUT_PORTS_START( tokim )
	PORT_INCLUDE( gaelco_ms_mod1 )

	PORT_START("SW1") // MOD 1 YM2203 #2 port B, the sound program sets bits 5-7
	PORT_DIPNAME( 0x1f, 0x1f, DEF_STR( Coinage ) ) PORT_DIPLOCATION("SW1:8,7,6,5,4")
	PORT_DIPSETTING(    0x15, DEF_STR( 6C_1C ) )
	PORT_DIPSETTING(    0x17, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x19, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x1b, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 8C_3C ) )
	PORT_DIPSETTING(    0x1d, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x05, DEF_STR( 5C_3C ) )
	PORT_DIPSETTING(    0x07, DEF_STR( 3C_2C ) )
	PORT_DIPSETTING(    0x1f, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x09, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(    0x13, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x11, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x0f, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x0d, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x0b, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(    0x1e, "A 1/1 B 1/2" )
	PORT_DIPSETTING(    0x14, "A 2/1 B 1/3" )
	PORT_DIPSETTING(    0x0a, "A 3/1 B 1/5" )
	PORT_DIPSETTING(    0x00, "A 5/1 B 1/6" )
	PORT_DIPSETTING(    0x01, DEF_STR( Free_Play ) )
	PORT_DIPUNUSED_DIPLOC( 0x20, 0x20, "SW1:3" )
	PORT_DIPUNUSED_DIPLOC( 0x40, 0x40, "SW1:2" )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW1:1" )

	PORT_START("SW2") // MOD 1 YM2203 #2 port A
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW2:8,7")
	PORT_DIPSETTING(    0x02, "2" )
	PORT_DIPSETTING(    0x03, "3" )
	PORT_DIPSETTING(    0x01, "5" )
	PORT_DIPSETTING(    0x00, "Infinite (Cheat)")
	PORT_DIPNAME( 0x0c, 0x0c, DEF_STR( Bonus_Life ) ) PORT_DIPLOCATION("SW2:6,5")
	PORT_DIPSETTING(    0x08, "50000 150000" )
	PORT_DIPSETTING(    0x00, "70000 140000 210000" )
	PORT_DIPSETTING(    0x0c, "70000" )
	PORT_DIPSETTING(    0x04, "100000 200000" )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:4,3")
	PORT_DIPSETTING(    0x20, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x30, DEF_STR( Medium ) )
	PORT_DIPSETTING(    0x10, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hardest ) )
	PORT_DIPNAME( 0x40, 0x40, DEF_STR( Allow_Continue ) ) PORT_DIPLOCATION("SW2:2")
	PORT_DIPSETTING(    0x00, DEF_STR( No ) )
	PORT_DIPSETTING(    0x40, DEF_STR( Yes ) )
	PORT_DIPNAME( 0x80, 0x80, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:1")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x80, DEF_STR( On ) )
INPUT_PORTS_END


static const gfx_layout tiles16x16x4_layout =
{
	16,16,
	RGN_FRAC(1,1),
	4,
	{ 0,8,16,24 },
	{ 0,1,2,3,4,5,6,7, 512,513,514,515,516,517,518,519 },
	{ STEP16(0,32) },
	16 * 16 * 4
};


static const gfx_layout tiles8x8x4_layout =
{
	8,8,
	RGN_FRAC(1,1),
	4,
	{ 0,8,16,24 },
	{ 0,1,2,3,4,5,6,7 },
	{ STEP8(0,32) },
	16 * 16
};


static GFXDECODE_START( gfx_toki_ms )
	GFXDECODE_ENTRY( "gfx1", 0, tiles8x8x4_layout, 0x100, 16 )

	GFXDECODE_ENTRY( "sprites", 0, tiles16x16x4_layout, 0x000, 16 )
	GFXDECODE_ENTRY( "gfx3", 0, tiles16x16x4_layout, 0x200, 16 )
	GFXDECODE_ENTRY( "gfx4", 0, tiles16x16x4_layout, 0x300, 16 )
GFXDECODE_END


void toki_ms_state::tokim(machine_config &config)
{
	// basic machine hardware
	M68000(config, m_maincpu, 20_MHz_XTAL / 2);
	m_maincpu->set_addrmap(AS_PROGRAM, &toki_ms_state::tokim_map);
	m_maincpu->set_vblank_int("screen", FUNC(toki_ms_state::irq1_line_assert));

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_eproms(5, 0x00000, 0x20000);
	m_mod6->set_eproms(6, 0x20000, 0x20000);
	m_mod6->set_eproms(4, 0x40000, 0x20000);
	m_mod6->set_install_callback(FUNC(toki_ms_state::mod6_install));
	m_mod6->irq_ack().set_inputline(m_maincpu, 1, CLEAR_LINE);

	// video hardware
	SCREEN(config, m_screen);
	m_screen->set_raw(20_MHz_XTAL / 4, 320, 0, 256, 266, 16, 240); // MOD 21/1 PROMs 201 and 202
	m_screen->set_screen_update(FUNC(toki_ms_state::screen_update));
	m_screen->set_palette(m_mod21);

	GFXDECODE(config, m_gfxdecode, m_mod21, gfx_toki_ms);

	GAELCO_MS_MOD21(config, m_mod21, 20_MHz_XTAL);
	m_mod21->set_screen(m_screen);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod21);
	m_mod51->list_r().set([this] (offs_t offset) { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(toki_ms_state::sprite_cb));

	// sound hardware
	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD1_ADPCM(config, m_mod1, 4'000'000); // unknown, no crystal on the board
	m_mod1->set_ym_clock(1'193'182); // unknown, gives the pitch (an octave lower) and tempo of the original game
	m_mod1->in_callback<0>().set_ioport("IN0");
	m_mod1->in_callback<1>().set_ioport("IN1");
	m_mod1->in_callback<2>().set_ioport("SW2");
	m_mod1->in_callback<3>().set_ioport("SW1");
	m_mod1->add_route(ALL_OUTPUTS, "mono", 1.0);
}


ROM_START( tokim )
	ROM_REGION( 0x080000, "maincpu", 0 )    // 68000 code
	ROM_LOAD16_BYTE( "6_tk_606.ic8",   0x000001, 0x010000, CRC(13ecfa14) SHA1(77b8600e41b6dc51e4ab927c626599e24f9a7853) )
	ROM_LOAD16_BYTE( "6_tk_603.ic17",  0x000000, 0x010000, CRC(714f76ff) SHA1(f2d13dcba84d5b7dd2f156d63421c511c518fc82) )
	ROM_LOAD16_BYTE( "6_tk_605.ic11",  0x020001, 0x010000, CRC(03644aa7) SHA1(4c874c0fe47213b9597690f4a4805e281fed20ad) )
	ROM_LOAD16_BYTE( "6_tk_602.ic20",  0x020000, 0x010000, CRC(71234409) SHA1(9d476ddde30b9f9ca80578a2d3ca5b94da6ee2f0) )
	ROM_LOAD16_BYTE( "6_tk_604.ic25",  0x040001, 0x010000, CRC(9879fde6) SHA1(79f8020bbc8e1545466bd12c81117f736c985afe) )
	ROM_LOAD16_BYTE( "6_tk_601.ic26",  0x040000, 0x010000, CRC(9810f8f0) SHA1(5a3fa4599058a3ff3a97d20764005e6d530187f8) )

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD 6/1 board, address decoder
	ROM_LOAD( "6_640_palce16v8h-25pc.ic7", 0x000, 0x117, CRC(892d6c83) SHA1(c9a2eefcc082d45f3352741e716d4fcbbae8be5b) )

	ROM_REGION( 0x010000, "mod1", 0 )    // Z80 code
	ROM_LOAD( "1_tk_101.c19", 0x000000, 0x10000, CRC(a447a394) SHA1(ccaa6aca5c2afc7c05035cb551b8368b18188dd6) )

	ROM_REGION( 0x20, "mod1:prom", 0 )
	ROM_LOAD( "1_10110_82s123.ic20", 0x00, 0x20, CRC(e26e680a) SHA1(9bbe30e98e952a6113c64e1171330153ddf22ce7) )

	ROM_REGION( 0x040000, "gfx1", 0 )
	ROM_LOAD32_BYTE( "8_tk_825.ic9",   0x000003, 0x10000, CRC(6d04def0) SHA1(36f23b0893dfae6cf4c6f4414ff54bb13cfdad41) )
	ROM_LOAD32_BYTE( "8_tk_826.ic16",  0x000002, 0x10000, CRC(d3a2a038) SHA1(a2a020397a427f5fd401aad09048c7d4a21cd728) )
	ROM_LOAD32_BYTE( "8_tk_827.ic24",  0x000001, 0x10000, CRC(d254ae6c) SHA1(cdbdd7d7c6cd4de8b8a0f54e1543caba5f3d11cb) )
	ROM_LOAD32_BYTE( "8_tk_828.ic31",  0x000000, 0x10000, CRC(a6fae34b) SHA1(d9a276d30bdcc25d9cd299c2502cf910273890f6) )

	ROM_REGION( 0x100000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT ) // sprites (same rom subboard type as galpanic_ms.cpp)
	ROM_LOAD32_BYTE( "5_tk_501.ic3",   0x000003, 0x010000, CRC(c3cd26b6) SHA1(20d5a68eada4150642365dd61c699b7771de5372) )
	ROM_LOAD32_BYTE( "5_tk_505.ic12",  0x000002, 0x010000, CRC(ec096351) SHA1(10417266c2280b2d9c301423d8c41ed73d9654c9) )
	ROM_LOAD32_BYTE( "5_tk_509.ic18",  0x000001, 0x010000, CRC(a1a4ef7b) SHA1(92aad84f14f8257477920012bd1fe033ec96301b) )
	ROM_LOAD32_BYTE( "5_tk_513.ic24",  0x000000, 0x010000, CRC(8dfda6fa) SHA1(ee2600d6cdcb27500e61dd1beebed904fd2c3ac5) )
	ROM_LOAD32_BYTE( "5_tk_502.ic4",   0x040003, 0x010000, CRC(122d59eb) SHA1(5dc9c55667021630f49cfb70c0c70bdf3ac1e3a7) )
	ROM_LOAD32_BYTE( "5_tk_506.ic13",  0x040002, 0x010000, CRC(ed92289f) SHA1(fe612e704bf6aefdbd85f1d49a9bbc4d0fef0f95) )
	ROM_LOAD32_BYTE( "5_tk_510.ic19",  0x040001, 0x010000, CRC(56eb4876) SHA1(113d2b300d7670068e3587f63b4f0b0bd38d84a3) )
	ROM_LOAD32_BYTE( "5_tk_514.ic25",  0x040000, 0x010000, CRC(b0c7801c) SHA1(99e898bcb4a8c4dc00726908f9095df512539776) )
	ROM_LOAD32_BYTE( "5_tk_503.ic5",   0x080003, 0x010000, CRC(9201545b) SHA1(dee1736946ec781ee035714281298f2e2a48fec1) )
	ROM_LOAD32_BYTE( "5_tk_507.ic14",  0x080002, 0x010000, CRC(e61eebbd) SHA1(1f854ba98a1cde4473107b8282b88e6412094d19) )
	ROM_LOAD32_BYTE( "5_tk_511.ic20",  0x080001, 0x010000, CRC(06d9fd86) SHA1(22472905672c956941d41b3e5febb4cb57c91283) )
	ROM_LOAD32_BYTE( "5_tk_515.ic26",  0x080000, 0x010000, CRC(04b575a7) SHA1(c6c65745511e27b594818e3f7ba7313c0a6f599e) )
	ROM_LOAD32_BYTE( "5_tk_504.ic6",   0x0c0003, 0x010000, CRC(cec71122) SHA1(283d38f998b1ca4fa080bf9fac797f5ac91dd072) )
	ROM_LOAD32_BYTE( "5_tk_508.ic15",  0x0c0002, 0x010000, CRC(1873ae38) SHA1(a1633ab5c417e9851e285a6b322c06e7d2d0bccd) )
	ROM_LOAD32_BYTE( "5_tk_512.ic21",  0x0c0001, 0x010000, CRC(0228110f) SHA1(33a29f9f458ca9d0af3c8da8a5b67bab79cecdec) )
	ROM_LOAD32_BYTE( "5_tk_516.ic27",  0x0c0000, 0x010000, CRC(f4e29429) SHA1(706050b51e0afbddf6ec5c8f14d3649bb05c8550) )

	ROM_REGION( 0x080000, "gfx3", 0 ) // same ROMs as some of the other Toki bootlegs
	ROM_LOAD32_BYTE( "8_tk_809.ic13",  0x000003, 0x10000, CRC(feb13d35) SHA1(1b78ce1e48d16e58ad0721b30ab87765ded7d24e) )
	ROM_LOAD32_BYTE( "8_tk_810.ic20",  0x000002, 0x10000, CRC(617c32e6) SHA1(a80f93c83a06acf836e638e4ad2453692622015d) )
	ROM_LOAD32_BYTE( "8_tk_811.ic28",  0x000001, 0x10000, CRC(fbc3d456) SHA1(dd10455f2e6c415fb5e39fb239904c499b38ca3e) )
	ROM_LOAD32_BYTE( "8_tk_812.ic35",  0x000000, 0x10000, CRC(46a1b821) SHA1(74d9762aef3891463dc100d1bc2d4fdc3c1d163f) )
	ROM_LOAD32_BYTE( "8_tk_813.ic12",  0x040003, 0x10000, CRC(5b365637) SHA1(434775b0614d904beaf40d7e00c1eaf59b704cb1) )
	ROM_LOAD32_BYTE( "8_tk_814.ic19",  0x040002, 0x10000, CRC(2a11c0f0) SHA1(f9b1910c4932f5b95e5a9a8e8d5376c7210bcde7) )
	ROM_LOAD32_BYTE( "8_tk_815.ic27",  0x040001, 0x10000, CRC(4c2a72e1) SHA1(52a31f88e02e1689c2fffbbd86cbccd0bdab7dcc) )
	ROM_LOAD32_BYTE( "8_tk_816.ic34",  0x040000, 0x10000, CRC(82ce27f6) SHA1(db29396a336098664f48e3c04930b973a6ffe969) )

	ROM_REGION( 0x080000, "gfx4", 0 ) // same ROMs as some of the other Toki bootlegs
	ROM_LOAD32_BYTE( "8_tk_801.ic15",  0x000003, 0x10000, CRC(63026cad) SHA1(c8f3898985d99f2a61d4e17eba66b5989a23d0d7) )
	ROM_LOAD32_BYTE( "8_tk_802.ic22",  0x000002, 0x10000, CRC(48989aa0) SHA1(109c68c9f0966862194226cecc8b269d9307dd25) )
	ROM_LOAD32_BYTE( "8_tk_803.ic30",  0x000001, 0x10000, CRC(6cd22b18) SHA1(8281cfd46738448b6890c50c64fb72941e169bee) )
	ROM_LOAD32_BYTE( "8_tk_804.ic37",  0x000000, 0x10000, CRC(e15c1d0f) SHA1(d0d571dd1055d7307379850313216da86b0704e6) )
	ROM_LOAD32_BYTE( "8_tk_805.ic14",  0x040003, 0x10000, CRC(a7f2ce26) SHA1(6b12b3bd872112b42d91ce3c0d5bc95c0fc0f5b5) )
	ROM_LOAD32_BYTE( "8_tk_806.ic21",  0x040002, 0x10000, CRC(c2ad9342) SHA1(7c9b5c14c8061e1a57797b79677741b1b98e64fa) )
	ROM_LOAD32_BYTE( "8_tk_807.ic29",  0x040001, 0x10000, CRC(859e313a) SHA1(18ac471a72b3ed42ba74456789adbe323f723660) )
	ROM_LOAD32_BYTE( "8_tk_808.ic36",  0x040000, 0x10000, CRC(6f4b878a) SHA1(4560b1e705a0eb9fad7fdc11fadf952ff67eb264) )

	ROM_REGION( 0x157, "plds", 0 )
	ROM_LOAD( "5_5140_palce16v8h-25pc.ic9",  0x000, 0x117, CRC(5268473b) SHA1(44a454f6f77ff877b0a75ba3ad93240f1072e7a2) )
	ROM_LOAD( "5_5240_palce16v8h-25pc.ic8",  0x000, 0x117, CRC(8bda1d44) SHA1(9ca1c44286d0f467fdc8bba97189dd64998fe5cb) )
	ROM_LOAD( "6_604_gal16v8-20hb1.ic13",    0x000, 0x117, NO_DUMP )
	ROM_LOAD( "7_7140_gal20v8-20hb1.ic7",    0x000, 0x157, CRC(c61d776f) SHA1(852d62126d0548d1a5b90c2f945d07877c54ebcd) )
	ROM_LOAD( "7_7240_gal20v8-20hb1.ic54",   0x000, 0x157, CRC(ca393ed5) SHA1(8ba8b85b1bf415f2f7ad3c75de271c8013254c7f) )
	ROM_LOAD( "7_7340_palce16v8h-25pc.ic55", 0x000, 0x117, CRC(14ac5a3d) SHA1(92763d15f15f1f2ccc47342c17dc9c105c9212f4) )
	ROM_LOAD( "7_7440_palce16v8h-25pc.ic9",  0x000, 0x117, CRC(ef91df6b) SHA1(bb8cab1610658676453a25b9724f53b7301b0a3f) )
	ROM_LOAD( "7_7540_palce16v8h-25pc.ic59", 0x000, 0x117, CRC(b90da793) SHA1(b6e32d5bcc41819a830c7ad8c418404b3db247ef) )
	ROM_LOAD( "7_7640_gal20v8-20hb1.ic44",   0x000, 0x157, CRC(ce03bb39) SHA1(355cc48238f82796befb454adec84bfb50bf3184) )
	ROM_LOAD( "51_503_palce16v8h-25pc.ic46", 0x000, 0x117, CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) )

	ROM_REGION( 0x200, "mod21", 0 ) // on MOD 21/1 board
	ROM_LOAD( "21_201_82s129.ic4",    0x0000, 0x100, CRC(2697da58) SHA1(e62516b886ff6e204b718e5f0c6ce2712e4b7fc5) )
	ROM_LOAD( "21_202_82s129.ic12",   0x0100, 0x100, CRC(e434128a) SHA1(ef0f6d8daef8b25211095577a182cdf120a272c1) )
ROM_END

// reorganize graphics into something we can decode with a single pass
void toki_ms_state::descramble_16x16tiles(uint8_t* src, int len)
{
	std::vector<uint8_t> buffer(len);
	{
		for (int i = 0; i < len; i++)
		{
			int j = bitswap<20>(i, 19,18,17,16,15,12,11,10,9,8,7,6,5,14,13,4,3,2,1,0);
			buffer[j] = src[i];
		}

		std::copy(buffer.begin(), buffer.end(), &src[0]);
	}
}

void toki_ms_state::init_tokim()
{
	descramble_16x16tiles(memregion("gfx3")->base(), memregion("gfx3")->bytes());
	descramble_16x16tiles(memregion("gfx4")->base(), memregion("gfx4")->bytes());
	// gfx3 is 8x8 tiles
}

} // anonymous namespace


GAME( 1991, tokim, toki, tokim, tokim, toki_ms_state, init_tokim, ROT0, "bootleg", "Toki (Modular System)", MACHINE_IMPERFECT_SOUND )
