// license:BSD-3-Clause
// copyright-holders:

/***************************************************************************************************
    Xor World (Modular System).

    This is neither a clone nor a bootleg, but the original Xor World, that was originally developed
    using the Modular System.

    For this game the Modular System cage contains 6 boards.

    MOD 5/1: (sprites) 4 x EPROM, 2 x GAL16V9
    MOD 51/1: 1 x PROM, 1 x PAL16R6, logic.
    MOD 7/4: 2 x MS62256L-10PC RAM, 3 x GAL16V8, 2 x GAL20V8
    MOD 8/2: (gfx) 12 x EPROM.
    MOD 6/1: (CPU) MC68000P10, 20 MHz xtal, 2 x EPROM, 1 x GAL16V8, 1 x PAL16V8.
    SYSTEM 2: (sound) 1 x EPROM, Z8400BB1, 28 MHz xtal, 16 MHz xtal, 1 x OKI5205, 384 kHz osc,
              1 x GAL16V8, 1 x GAL20V8, 1 x YM3812.

    quite similar to splash_ms.cpp but without the extra bitmap layer and CPU driving it

    The service mode shows the DIP switches of the original game, but the program takes coin B from
    SW1:4-6, the credits to start from SW1:7 and the difficulty from SW2:6,7. Its text is in colour
    0x15, which holds game colours, and the program marks the settings by writing a colour into bits
    12-15 of their tile codes, where the original game's board takes it, so they show other tiles.
    With SW1:4 on, the sound code of the original game also plays in the demo.

    The note table of the music is tuned for a YM3812 at 3.75 MHz, so the 4 MHz of the MOD 9/2 board
    plays it 112 cents sharp. The program keeps the M5205 in reset.

    TODO:
     - the MOD 9/2 GAL isn't dumped: with Big Karnak's the picture is 320 pixels wide, 64 more than the
       original game, and the sprites of code 0 the program leaves at Y 0xf8 and X 0x100 show at the top

***************************************************************************************************/

#include "emu.h"

#include "gaelco_ms_mod51.h"
#include "gaelco_ms_mod61.h"
#include "gaelco_ms_mod7.h"
#include "gaelco_ms_mod8.h"
#include "gaelco_ms_mod9.h"

#include "cpu/m68000/m68000.h"

#include "screen.h"
#include "speaker.h"

namespace {

class xorworld_ms_state : public driver_device
{
public:
	xorworld_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag)
		, m_maincpu(*this, "maincpu")
		, m_screen(*this, "screen")
		, m_gfxdecode(*this, "gfxdecode")
		, m_mod51(*this, "mod51")
		, m_mod6(*this, "mod6")
		, m_mod7(*this, "mod7")
		, m_mod8(*this, "mod8")
		, m_mod9(*this, "mod9")
		, m_spriteram(*this, "spriteram", 0x800, ENDIANNESS_BIG)
	{ }

	void xorworld_ms(machine_config &config) ATTR_COLD;

private:
	required_device<cpu_device> m_maincpu;
	required_device<screen_device> m_screen;
	required_device<gfxdecode_device> m_gfxdecode;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;
	required_device<gaelco_ms_mod7_device> m_mod7;
	required_device<gaelco_ms_mod8_device> m_mod8;
	required_device<gaelco_ms_mod9_device> m_mod9;
	memory_share_creator<u16> m_spriteram;

	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	// the sprite board pulls IC9 pin 15 low for a sprite pixel and gives colour bit 3 as its priority line on pin 18,
	// assumed from World Rally (same MOD 5/1 GALs)
	u32 ic9_cage(bool sprite, u8 color, u32) { return sprite ? ((1U << 15) | (BIT(color, 3) ? 0 : (1U << 18))) : 0; }
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
};


void xorworld_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-13 in attribute bits 0-5, flip X in bit 6, flip Y in bit 7 and X bit 8 in colour byte bit 7
	code |= (attr & 0x3f) << 8;
	flipx = BIT(attr, 6);
	flipy = BIT(attr, 7);
	x8 = BIT(color, 7);
}

u32 xorworld_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	m_mod51->draw(m_mod7->sprite_bitmap(cliprect), cliprect, *m_gfxdecode->gfx(0));
	m_mod7->mix(bitmap, cliprect, m_gfxdecode->gfx(0)->colorbase());

	return 0;
}

void xorworld_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	switch (select)
	{
	case 0x8: // MOD 9/2 palette
		space.install_readwrite_handler(start, start + 0xfff,
				read16sm_delegate(*m_mod9, FUNC(gaelco_ms_mod9_device_base::palette_r)), write16s_delegate(*m_mod9, FUNC(gaelco_ms_mod9_device_base::palette_w)));
		break;

	case 0x9: // MOD 51 sprite list
		space.install_ram(start, start + 0x7ff, m_spriteram.target());
		break;

	case 0xa: // MOD 7 registers
		space.install_readwrite_handler(start, start + 0x00f,
				read16sm_delegate(*m_mod7, FUNC(gaelco_ms_mod7_device::regs_r)), write16s_delegate(*m_mod7, FUNC(gaelco_ms_mod7_device::regs_w)));
		break;

	case 0xb: // MOD 7 RAM areas 0-2, pin 12 is A12; pages that no board uses get area 1 with pin 12 high
	case 0xc:
	case 0xd:
	{
		u8 const area = select - 0xb;
		offs_t const base = BIT(lines, 0) << 11;
		space.install_readwrite_handler(start, end,
				read16sm_delegate(*this, [this, area, base] (offs_t offset) -> u16 { return m_mod7->read_ram(area, base | offset); }, "mod7_ram_r"),
				write16s_delegate(*this, [this, area, base] (offs_t offset, u16 data, u16 mem_mask) { m_mod7->write_ram(area, base | offset, data, mem_mask); }, "mod7_ram_w"));
		break;
	}

	case 0xf: // MOD 9/2, A1-A3
		space.install_readwrite_handler(start, end, 0x00000f, 0, 0,
				read16sm_delegate(*m_mod9, FUNC(gaelco_ms_mod9_device_base::io16_r)), write16s_delegate(*m_mod9, FUNC(gaelco_ms_mod9_device_base::io16_w)));
		break;
	}
}

static INPUT_PORTS_START( xorworld_ms )
	PORT_INCLUDE( gaelco_ms_mod9 )

	PORT_MODIFY("IN0")
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_START1 ) PORT_NAME("P1 Button 3 / P1 Start")

	PORT_MODIFY("IN1")
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_START2 ) PORT_NAME("P2 Button 3 / P2 Start")

	// on the MOD 9/2 board
	PORT_START("DSW1")
	PORT_DIPNAME( 0x07, 0x07, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:1,2,3")
	PORT_DIPSETTING(    0x00, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x07, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x06, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x05, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 1C_6C ) )
	PORT_DIPNAME( 0x38, 0x38, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:4,5,6")
	PORT_DIPSETTING(    0x00, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x38, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x28, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x18, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 1C_6C ) )
	PORT_DIPNAME( 0x40, 0x40, "Credits to Start" ) PORT_DIPLOCATION("SW1:7")
	PORT_DIPSETTING(    0x40, "1" )
	PORT_DIPSETTING(    0x00, "2" )
	PORT_SERVICE_DIPLOC( 0x80, IP_ACTIVE_LOW, "SW1:8" )

	PORT_START("DSW2")
	PORT_DIPUNUSED_DIPLOC( 0x01, 0x01, "SW2:1" )
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x02, "SW2:2" )
	PORT_DIPUNKNOWN_DIPLOC( 0x04, 0x04, "SW2:3" ) // when on, the program doesn't send sound commands 0x82-0x88
	PORT_DIPNAME( 0x08, 0x08, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:4")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x08, DEF_STR( On ) )
	PORT_DIPUNUSED_DIPLOC( 0x10, 0x10, "SW2:5" )
	PORT_DIPNAME( 0x60, 0x60, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:6,7")
	PORT_DIPSETTING(    0x40, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x60, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hardest ) )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW2:8" )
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

static GFXDECODE_START( gfx_xorworld_ms )
	GFXDECODE_ENTRY( "sprites", 0, tiles16x16x4_layout, 0x200, 16 )
GFXDECODE_END

void xorworld_ms_state::xorworld_ms(machine_config &config)
{
	M68000(config, m_maincpu, 20_MHz_XTAL / 2);

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_eproms(5, 0x00000, 0x20000);
	m_mod6->set_install_callback(FUNC(xorworld_ms_state::mod6_install));

	SCREEN(config, m_screen);
	m_screen->set_raw(28_MHz_XTAL / 4, 448, 0, 320, 264, 0, 240);
	m_screen->set_screen_update(FUNC(xorworld_ms_state::screen_update));
	m_screen->set_palette(m_mod9);

	GFXDECODE(config, m_gfxdecode, m_mod9, gfx_xorworld_ms);

	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD9(config, m_mod9, 28_MHz_XTAL);
	m_mod9->set_screen(m_screen);
	m_mod9->irq_callback().set_inputline(m_maincpu, 4);
	m_mod9->in_callback<0>().set_ioport("IN0");
	m_mod9->in_callback<1>().set_ioport("IN1");
	m_mod9->in_callback<2>().set_ioport("DSW1");
	m_mod9->in_callback<3>().set_ioport("DSW2");
	m_mod9->add_route(ALL_OUTPUTS, "mono", 1.0);

	GAELCO_MS_MOD7(config, m_mod7);
	m_mod7->set_mod8(m_mod8);
	m_mod7->set_timing(m_mod9);
	m_mod7->set_ic9_cage(FUNC(xorworld_ms_state::ic9_cage));

	GAELCO_MS_MOD8(config, m_mod8).set_palette(m_mod9);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod9);
	m_mod51->set_list(256, 0x400, true);
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(xorworld_ms_state::sprite_cb));
}

// the PLDs of the MOD 7/4 board aren't dumped, contents that fit the program and the graphics
#define XORWORLDM_MOD7_PLDS \
	/* IC7: front, back and middle layer in EPROM rows 0, 2 and 4 */ \
	ROM_FILL( 0x000, 0x02, 0x00 ) \
	ROM_FILL( 0x002, 0x01, 0x0a ) \
	ROM_FILL( 0x003, 0x01, 0x92 ) \
	ROM_FILL( 0x004, 0x01, 0xdf ) \
	ROM_FILL( 0x02c, 0x01, 0xfd ) \
	ROM_FILL( 0x058, 0x01, 0xbf ) \
	ROM_FILL( 0x07c, 0x01, 0xfb ) \
	ROM_FILL( 0x121, 0x01, 0xf7 ) \
	ROMX_FILL( 0x122, 0x00c, 0xfd, ROM_SKIP(10) ) \
	ROM_FILL( 0x12b, 0x01, 0xfb ) \
	ROM_FILL( 0x144, 0x0a, 0x00 ) \
	ROM_FILL( 0x14e, 0x04, 0x01 ) \
	ROM_FILL( 0x155, 0x02, 0x0a ) \
	/* IC44: 64 x 32 tiles a layer, each one in its RAM area */ \
	ROM_FILL( 0x400, 0x02, 0x00 ) \
	ROM_FILL( 0x402, 0x01, 0x0a ) \
	ROM_FILL( 0x403, 0x01, 0x92 ) \
	ROMX_FILL( 0x404, 0x039, 0xfd, ROM_SKIP(13) ) \
	ROMX_FILL( 0x408, 0x02e, 0xfb, ROM_SKIP(14) ) \
	ROMX_FILL( 0x427, 0x00b, 0xdf, ROM_SKIP(9) ) \
	ROMX_FILL( 0x42b, 0x05b, 0xd7, ROM_SKIP(14) ) \
	ROMX_FILL( 0x43f, 0x021, 0xf7, ROM_SKIP(15) ) \
	ROM_FILL( 0x459, 0x01, 0x7f ) \
	ROM_FILL( 0x45d, 0x01, 0xea ) \
	ROMX_FILL( 0x462, 0x04c, 0xe7, ROM_SKIP(14) ) \
	ROMX_FILL( 0x469, 0x004, 0xfd, ROM_SKIP(2) ) \
	ROMX_FILL( 0x473, 0x01f, 0xdf, ROM_SKIP(9) ) \
	ROMX_FILL( 0x478, 0x00c, 0xfd, ROM_SKIP(10) ) \
	ROMX_FILL( 0x47b, 0x088, 0xdb, ROM_SKIP(14) ) \
	ROMX_FILL( 0x494, 0x031, 0xfd, ROM_SKIP(15) ) \
	ROMX_FILL( 0x49b, 0x015, 0x7f, ROM_SKIP(9) ) \
	ROMX_FILL( 0x4a0, 0x00c, 0xf7, ROM_SKIP(10) ) \
	ROMX_FILL( 0x4a3, 0x02e, 0xea, ROM_SKIP(14) ) \
	ROMX_FILL( 0x4ba, 0x003, 0xfd, ROM_SKIP(1) ) \
	ROMX_FILL( 0x4c9, 0x015, 0xdf, ROM_SKIP(9) ) \
	ROMX_FILL( 0x4cb, 0x04c, 0xd6, ROM_SKIP(14) ) \
	ROM_FILL( 0x4ce, 0x01, 0xf7 ) \
	ROMX_FILL( 0x4df, 0x00a, 0xfd, ROM_SKIP(8) ) \
	ROMX_FILL( 0x4ec, 0x015, 0x7f, ROM_SKIP(9) ) \
	ROM_FILL( 0x4ee, 0x01, 0xe7 ) \
	ROM_FILL( 0x511, 0x01, 0x6f ) \
	ROMX_FILL( 0x515, 0x02b, 0xf7, ROM_SKIP(6) ) \
	ROM_FILL( 0x520, 0x01, 0x7d ) \
	ROM_FILL( 0x543, 0x01, 0xee ) \
	ROM_FILL( 0x544, 0x0a, 0x00 ) \
	ROMX_FILL( 0x54e, 0x008, 0x81, ROM_SKIP(6) ) \
	ROMX_FILL( 0x54f, 0x008, 0x0a, ROM_SKIP(6) ) \
	ROM_FILL( 0x550, 0x03, 0xd6 ) \
	ROM_FILL( 0x553, 0x01, 0x6b ) \
	ROM_FILL( 0x554, 0x01, 0x64 ) \
	/* IC55: flips in attribute bits 6 and 7 */ \
	ROM_FILL( 0x800, 0x02, 0x00 ) \
	ROM_FILL( 0x802, 0x01, 0x08 ) \
	ROM_FILL( 0x803, 0x01, 0x92 ) \
	ROM_FILL( 0x848, 0x01, 0xf5 ) \
	ROMX_FILL( 0x85c, 0x021, 0xfb, ROM_SKIP(15) ) \
	ROM_FILL( 0x85d, 0x01, 0xfd ) \
	ROM_FILL( 0x868, 0x01, 0xd7 ) \
	ROM_FILL( 0x87d, 0x01, 0xdf ) \
	ROM_FILL( 0x88a, 0x01, 0xf7 ) \
	ROMX_FILL( 0x88b, 0x035, 0xbf, ROM_SKIP(12) ) \
	ROM_FILL( 0x89f, 0x01, 0x7d ) \
	ROM_FILL( 0x8ab, 0x01, 0x5f ) \
	ROM_FILL( 0x8be, 0x01, 0x7f ) \
	ROM_FILL( 0x904, 0x0a, 0x00 ) \
	ROM_FILL( 0x910, 0x07, 0x42 ) \
	/* IC59: RAM areas and word lines of the CPU board */ \
	ROM_FILL( 0xa00, 0x117, 0xff ) \
	ROM_FILL( 0xa00, 0x02, 0x00 ) \
	ROM_FILL( 0xa02, 0x01, 0x08 ) \
	ROM_FILL( 0xa03, 0x01, 0x92 ) \
	ROMX_FILL( 0xa07, 0x0a1, 0xef, ROM_SKIP(15) ) \
	ROM_FILL( 0xa08, 0x01, 0xf7 ) \
	ROMX_FILL( 0xa28, 0x083, 0xfd, ROM_SKIP(12) ) \
	ROMX_FILL( 0xa48, 0x083, 0xdf, ROM_SKIP(12) ) \
	ROM_FILL( 0xacb, 0x01, 0xef ) \
	ROM_FILL( 0xacf, 0x01, 0x9f ) \
	ROM_FILL( 0xad1, 0x34, 0x00 ) \
	ROM_FILL( 0xb0e, 0x06, 0x03 )

ROM_START( xorworldm )
	ROM_REGION( 0x100000, "maincpu", 0 )
	ROM_LOAD16_BYTE( "mod_6-1_xo_608a_27c512.ic8",  0x000001, 0x010000, CRC(cebcd3e7) SHA1(ee6d107dd13e4faa8d5b6ba9815c57919a69568e) )
	ROM_LOAD16_BYTE( "mod_6-1_xo_617a_27c512.ic17", 0x000000, 0x010000, CRC(47bae292) SHA1(f36e2f80d4da31d7edc7dc8c07abb158ef21cb20) )

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD 6/1 board, address decoder
	ROM_LOAD( "mod_6-1_gal16v8.ic7", 0x000, 0x117, BAD_DUMP CRC(470a0194) SHA1(810c51fca7d2430b7c2292f3e1dd02c86d74d64b) ) // Bruteforced

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on MOD 7/4 board
	ROM_LOAD( "mod_7-4_gal20v8.ic7",  0x000, 0x157, NO_DUMP )
	ROM_LOAD( "mod_7-4_gal16v8.ic9",  0x200, 0x117, BAD_DUMP CRC(2634cce1) SHA1(e7ac65e24bae2973eb1ac914797e3b3140c267eb) ) // not dumped, assumed to be the same as Splash's 7450 and World Rally's 74FL
	ROM_LOAD( "mod_7-4_gal20v8.ic44", 0x400, 0x157, NO_DUMP )
	ROM_LOAD( "mod_7-4_gal20v8.ic54", 0x600, 0x157, BAD_DUMP CRC(e9ec1e9e) SHA1(90d74aa6e15a3bba93c8264baffc72545be1474f) ) // not dumped, assumed to be the same as Splash's 7250 and World Rally's 72FL
	ROM_LOAD( "mod_7-4_gal16v8.ic55", 0x800, 0x117, NO_DUMP )
	ROM_LOAD( "mod_7-4_gal16v8.ic59", 0xa00, 0x117, NO_DUMP )
	XORWORLDM_MOD7_PLDS

	ROM_REGION( 0x1c0000, "mod8", ROMREGION_ERASEFF ) // on MOD 8/2 board
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic37", 0x000000, 0x10000, CRC(157832ed) SHA1(5dec1c7046d2449d3d4330654554f1a9430c8057) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic30", 0x000001, 0x10000, CRC(fa75826e) SHA1(1db9cc8ec5811b9d497b060bfc3245c6e082e98c) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic22", 0x000002, 0x10000, CRC(3aadacaf) SHA1(f640a1d6a32774cb70e180c49965f70f5b79ba6a) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic15", 0x000003, 0x10000, CRC(01d16cac) SHA1(645b3380e66ab158392f8161485ae957ab2dfa44) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic35", 0x080000, 0x10000, CRC(5e7582f9) SHA1(fdb3ddb2a224fdea610f6bd55a3e3efe1a5515a2) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic28", 0x080001, 0x10000, CRC(ca950a11) SHA1(cef2a65d1f5562556fc28a95f6ba8f3ff1a3678d) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic20", 0x080002, 0x10000, CRC(950090e6) SHA1(cdec2eb93884c5a759af39d02f5cc0fa25011103) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic13", 0x080003, 0x10000, CRC(56a683fc) SHA1(986a6b26e38308dd3230dd13a1a2f5cfc7b1dda8) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic33", 0x100000, 0x10000, CRC(c29cd83b) SHA1(e8833b6ab8f7f6ce4c01937e94332a86908353db) ) // the first row inverted, some tiles changed
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic26", 0x100001, 0x10000, CRC(4be8db92) SHA1(8983893570587de9cdd63bc645d1ae2d8c3400a2) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic18", 0x100002, 0x10000, CRC(7015d8ff) SHA1(83d40ef2ca1cf8dfb2229b8f47c08a303b8490ea) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic11", 0x100003, 0x10000, CRC(93373f1f) SHA1(06718a09c76060914a1b2a4c57d0328a9f59eb99) )

	ROM_REGION( 0x40000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic3",  0x00003, 0x10000, CRC(26b2181e) SHA1(03cc280a4e9d9d8ac1c04da7d90c684d83fc2444) )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic12", 0x00002, 0x10000, CRC(b2bdb8d1) SHA1(eeace8dc4e6c192ad7b2f53cd01fcc2e92125f35) )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic18", 0x00001, 0x10000, CRC(d0c7a07b) SHA1(698883f2a91a34c802c1bc9a86bec0a77f4de7fe) )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic24", 0x00000, 0x10000, CRC(fd2cbaed) SHA1(037523a3eae058e848763bbfc067d8271c70074b) )

	ROM_REGION( 0x010000, "mod9", 0 ) // on MOD 9/2 board, sound program
	ROM_LOAD( "mod_9-2_27c512.ic6", 0x00000, 0x10000, CRC(c722165b) SHA1(b1cd3ac80521036059579e71b6cb9bd4b97da4c2) )

	ROM_REGION( 0x157, "mod9:timing", ROMREGION_ERASEFF ) // on MOD 9/2 board
	ROM_LOAD( "mod_9-2_gal20v8.ic18", 0x000, 0x157, NO_DUMP )
	// not dumped, the 9248 of Big Karnak's board
	ROM_FILL( 0x000, 0x02, 0x00 )
	ROM_FILL( 0x002, 0x01, 0x0a )
	ROM_FILL( 0x003, 0x01, 0x92 )
	ROM_FILL( 0x009, 0x01, 0xfd )
	ROM_FILL( 0x00e, 0x01, 0xdf )
	ROM_FILL( 0x013, 0x0a, 0x00 )
	ROM_FILL( 0x01e, 0x01, 0xfb )
	ROM_FILL( 0x022, 0x32, 0x00 )
	ROM_FILL( 0x056, 0x01, 0xdf )
	ROM_FILL( 0x05d, 0x01, 0x7f )
	ROM_FILL( 0x05e, 0x1e, 0x00 )
	ROM_FILL( 0x07e, 0x01, 0xdf )
	ROM_FILL( 0x07f, 0x01, 0xee )
	ROM_FILL( 0x080, 0x01, 0xae )
	ROM_FILL( 0x081, 0x02, 0xdd )
	ROM_FILL( 0x083, 0x01, 0xfd )
	ROM_FILL( 0x086, 0x1e, 0x00 )
	ROM_FILL( 0x0a4, 0x01, 0xdd )
	ROM_FILL( 0x0a5, 0x01, 0xfd )
	ROM_FILL( 0x0a9, 0x01, 0xee )
	ROM_FILL( 0x0b0, 0x01, 0xdf )
	ROM_FILL( 0x0b1, 0x01, 0xdd )
	ROM_FILL( 0x0b2, 0x01, 0x5d )
	ROM_FILL( 0x0b5, 0x01, 0xdf )
	ROM_FILL( 0x0b6, 0x01, 0xee )
	ROM_FILL( 0x0b7, 0x01, 0xae )
	ROM_FILL( 0x0ba, 0x01, 0xef )
	ROM_FILL( 0x0bd, 0x0f, 0x00 )
	ROM_FILL( 0x0ce, 0x01, 0xdf )
	ROM_FILL( 0x0cf, 0x01, 0xdd )
	ROM_FILL( 0x0d0, 0x01, 0x5d )
	ROM_FILL( 0x0d3, 0x01, 0xef )
	ROM_FILL( 0x0d6, 0x1e, 0x00 )
	ROM_FILL( 0x0f4, 0x01, 0xdd )
	ROM_FILL( 0x0f5, 0x01, 0xfd )
	ROM_FILL( 0x0f9, 0x01, 0xee )
	ROM_FILL( 0x0fe, 0x1e, 0x00 )
	ROM_FILL( 0x11e, 0x01, 0xdf )
	ROM_FILL( 0x11f, 0x01, 0xee )
	ROM_FILL( 0x120, 0x01, 0x6e )
	ROM_FILL( 0x121, 0x24, 0x00 )
	ROM_FILL( 0x14d, 0x01, 0x03 )
	ROM_FILL( 0x156, 0x01, 0x02 )

	ROM_REGION( 0x117, "plds", ROMREGION_ERASE00 )
	ROM_LOAD( "mod_5-1_52fx_gal16v8.ic8",  0x0000, 0x117, CRC(f3d686c9) SHA1(6bc1bd40f49663e776c0d40b2f146338a2057097) )
	ROM_LOAD( "mod_5-1_51fx_gal16v8.ic9",  0x0000, 0x117, CRC(0070e8b9) SHA1(8a3ef9445599dc88c001a919e01f47844eec81eb) )
	ROM_LOAD( "mod_6-1_palce16v8.ic13",    0x0000, 0x117, NO_DUMP )
	ROM_LOAD( "mod_9-2_gal16v8.ic42",      0x0000, 0x117, BAD_DUMP CRC(d62f0a0d) SHA1(76bd995c8b71b12b752ed517d87a78e55a8bab00) ) // Bruteforced
	ROM_LOAD( "mod_51-3_503_gal16v8.ic46", 0x0000, 0x117, NO_DUMP )
ROM_END

ROM_START( xorworldma )
	ROM_REGION( 0x100000, "maincpu", 0 )
	ROM_LOAD16_BYTE( "xo_608_27c512.bin", 0x000001, 0x010000, CRC(12ed0ab0) SHA1(dcdd6dccc367fe1084af71001afaa26c4879817e) )
	ROM_LOAD16_BYTE( "xo_617_27c512.bin", 0x000000, 0x010000, CRC(fea2750f) SHA1(b6ed781514a9c1901372e489ba46a36120bde528) )

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD 6/1 board, address decoder
	ROM_LOAD( "mod_6-1_gal16v8.ic7", 0x000, 0x117, BAD_DUMP CRC(470a0194) SHA1(810c51fca7d2430b7c2292f3e1dd02c86d74d64b) ) // Bruteforced

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on MOD 7/4 board
	ROM_LOAD( "mod_7-4_gal20v8.ic7",  0x000, 0x157, NO_DUMP )
	ROM_LOAD( "mod_7-4_gal16v8.ic9",  0x200, 0x117, BAD_DUMP CRC(2634cce1) SHA1(e7ac65e24bae2973eb1ac914797e3b3140c267eb) ) // not dumped, assumed to be the same as Splash's 7450 and World Rally's 74FL
	ROM_LOAD( "mod_7-4_gal20v8.ic44", 0x400, 0x157, NO_DUMP )
	ROM_LOAD( "mod_7-4_gal20v8.ic54", 0x600, 0x157, BAD_DUMP CRC(e9ec1e9e) SHA1(90d74aa6e15a3bba93c8264baffc72545be1474f) ) // not dumped, assumed to be the same as Splash's 7250 and World Rally's 72FL
	ROM_LOAD( "mod_7-4_gal16v8.ic55", 0x800, 0x117, NO_DUMP )
	ROM_LOAD( "mod_7-4_gal16v8.ic59", 0xa00, 0x117, NO_DUMP )
	XORWORLDM_MOD7_PLDS

	ROM_REGION( 0x1c0000, "mod8", ROMREGION_ERASEFF ) // on MOD 8/2 board
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic37", 0x000000, 0x10000, CRC(157832ed) SHA1(5dec1c7046d2449d3d4330654554f1a9430c8057) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic30", 0x000001, 0x10000, CRC(fa75826e) SHA1(1db9cc8ec5811b9d497b060bfc3245c6e082e98c) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic22", 0x000002, 0x10000, CRC(3aadacaf) SHA1(f640a1d6a32774cb70e180c49965f70f5b79ba6a) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic15", 0x000003, 0x10000, CRC(01d16cac) SHA1(645b3380e66ab158392f8161485ae957ab2dfa44) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic35", 0x080000, 0x10000, CRC(5e7582f9) SHA1(fdb3ddb2a224fdea610f6bd55a3e3efe1a5515a2) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic28", 0x080001, 0x10000, CRC(ca950a11) SHA1(cef2a65d1f5562556fc28a95f6ba8f3ff1a3678d) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic20", 0x080002, 0x10000, CRC(950090e6) SHA1(cdec2eb93884c5a759af39d02f5cc0fa25011103) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic13", 0x080003, 0x10000, CRC(56a683fc) SHA1(986a6b26e38308dd3230dd13a1a2f5cfc7b1dda8) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic33", 0x100000, 0x10000, CRC(c29cd83b) SHA1(e8833b6ab8f7f6ce4c01937e94332a86908353db) ) // the first row inverted, some tiles changed
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic26", 0x100001, 0x10000, CRC(4be8db92) SHA1(8983893570587de9cdd63bc645d1ae2d8c3400a2) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic18", 0x100002, 0x10000, CRC(7015d8ff) SHA1(83d40ef2ca1cf8dfb2229b8f47c08a303b8490ea) )
	ROM_LOAD32_BYTE( "mod_8-2_27c512.ic11", 0x100003, 0x10000, CRC(93373f1f) SHA1(06718a09c76060914a1b2a4c57d0328a9f59eb99) )

	ROM_REGION( 0x40000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic3",  0x00003, 0x10000, CRC(26b2181e) SHA1(03cc280a4e9d9d8ac1c04da7d90c684d83fc2444) )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic12", 0x00002, 0x10000, CRC(b2bdb8d1) SHA1(eeace8dc4e6c192ad7b2f53cd01fcc2e92125f35) )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic18", 0x00001, 0x10000, CRC(d0c7a07b) SHA1(698883f2a91a34c802c1bc9a86bec0a77f4de7fe) )
	ROM_LOAD32_BYTE( "mod_5-1_27c512.ic24", 0x00000, 0x10000, CRC(fd2cbaed) SHA1(037523a3eae058e848763bbfc067d8271c70074b) )

	ROM_REGION( 0x010000, "mod9", 0 ) // on MOD 9/2 board, sound program
	ROM_LOAD( "mod_9-2_27c512.ic6", 0x00000, 0x10000, CRC(c722165b) SHA1(b1cd3ac80521036059579e71b6cb9bd4b97da4c2) )

	ROM_REGION( 0x157, "mod9:timing", ROMREGION_ERASEFF ) // on MOD 9/2 board
	ROM_LOAD( "mod_9-2_gal20v8.ic18", 0x000, 0x157, NO_DUMP )
	// not dumped, the 9248 of Big Karnak's board
	ROM_FILL( 0x000, 0x02, 0x00 )
	ROM_FILL( 0x002, 0x01, 0x0a )
	ROM_FILL( 0x003, 0x01, 0x92 )
	ROM_FILL( 0x009, 0x01, 0xfd )
	ROM_FILL( 0x00e, 0x01, 0xdf )
	ROM_FILL( 0x013, 0x0a, 0x00 )
	ROM_FILL( 0x01e, 0x01, 0xfb )
	ROM_FILL( 0x022, 0x32, 0x00 )
	ROM_FILL( 0x056, 0x01, 0xdf )
	ROM_FILL( 0x05d, 0x01, 0x7f )
	ROM_FILL( 0x05e, 0x1e, 0x00 )
	ROM_FILL( 0x07e, 0x01, 0xdf )
	ROM_FILL( 0x07f, 0x01, 0xee )
	ROM_FILL( 0x080, 0x01, 0xae )
	ROM_FILL( 0x081, 0x02, 0xdd )
	ROM_FILL( 0x083, 0x01, 0xfd )
	ROM_FILL( 0x086, 0x1e, 0x00 )
	ROM_FILL( 0x0a4, 0x01, 0xdd )
	ROM_FILL( 0x0a5, 0x01, 0xfd )
	ROM_FILL( 0x0a9, 0x01, 0xee )
	ROM_FILL( 0x0b0, 0x01, 0xdf )
	ROM_FILL( 0x0b1, 0x01, 0xdd )
	ROM_FILL( 0x0b2, 0x01, 0x5d )
	ROM_FILL( 0x0b5, 0x01, 0xdf )
	ROM_FILL( 0x0b6, 0x01, 0xee )
	ROM_FILL( 0x0b7, 0x01, 0xae )
	ROM_FILL( 0x0ba, 0x01, 0xef )
	ROM_FILL( 0x0bd, 0x0f, 0x00 )
	ROM_FILL( 0x0ce, 0x01, 0xdf )
	ROM_FILL( 0x0cf, 0x01, 0xdd )
	ROM_FILL( 0x0d0, 0x01, 0x5d )
	ROM_FILL( 0x0d3, 0x01, 0xef )
	ROM_FILL( 0x0d6, 0x1e, 0x00 )
	ROM_FILL( 0x0f4, 0x01, 0xdd )
	ROM_FILL( 0x0f5, 0x01, 0xfd )
	ROM_FILL( 0x0f9, 0x01, 0xee )
	ROM_FILL( 0x0fe, 0x1e, 0x00 )
	ROM_FILL( 0x11e, 0x01, 0xdf )
	ROM_FILL( 0x11f, 0x01, 0xee )
	ROM_FILL( 0x120, 0x01, 0x6e )
	ROM_FILL( 0x121, 0x24, 0x00 )
	ROM_FILL( 0x14d, 0x01, 0x03 )
	ROM_FILL( 0x156, 0x01, 0x02 )

	ROM_REGION( 0x117, "plds", ROMREGION_ERASE00 )
	ROM_LOAD( "mod_5-1_52fx_gal16v8.ic8",  0x0000, 0x117, CRC(f3d686c9) SHA1(6bc1bd40f49663e776c0d40b2f146338a2057097) )
	ROM_LOAD( "mod_5-1_51fx_gal16v8.ic9",  0x0000, 0x117, CRC(0070e8b9) SHA1(8a3ef9445599dc88c001a919e01f47844eec81eb) )
	ROM_LOAD( "mod_6-1_palce16v8.ic13",    0x0000, 0x117, NO_DUMP )
	ROM_LOAD( "mod_9-2_gal16v8.ic42",      0x0000, 0x117, BAD_DUMP CRC(d62f0a0d) SHA1(76bd995c8b71b12b752ed517d87a78e55a8bab00) ) // Bruteforced
	ROM_LOAD( "mod_51-3_503_gal16v8.ic46", 0x0000, 0x117, NO_DUMP )
ROM_END

} // anonymous namespace

// Xor World was originally developed using the Modular System, so this isn't a bootleg
// however the ROMs here contain the title logos from the 'xorworld' sets but don't
// make use of them, instead opting for their own, so which really came first?

// due to this being almost an entirely different piece of code on entirely different hardware it isn't set as a clone of xorworld
GAME( 1990, xorworldm,  0,         xorworld_ms, xorworld_ms, xorworld_ms_state, empty_init, ROT0, "Gaelco", "Xor World (Modular System, prototype, set 1)", MACHINE_IMPERFECT_GRAPHICS | MACHINE_SUPPORTS_SAVE )
GAME( 1990, xorworldma, xorworldm, xorworld_ms, xorworld_ms, xorworld_ms_state, empty_init, ROT0, "Gaelco", "Xor World (Modular System, prototype, set 2)", MACHINE_IMPERFECT_GRAPHICS | MACHINE_SUPPORTS_SAVE )
