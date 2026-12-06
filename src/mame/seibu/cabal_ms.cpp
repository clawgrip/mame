// license:BSD-3-Clause
// copyright-holders:

/*
    Cabal (Modular System)

    As with most of the 'Modular System' setups, the hardware is heavily modified from the original
    and consists of a multi-board stack in a cage, hence different driver.

    For this game the Modular System cage contains 6 main boards and 1 sub board.
    More information and PCB pictures: https://www.recreativas.org/modular-system-cabal-553-ervisa

    MOD-6/1  - MC68000P10, 6 ROMs, RAMs, 20 MHz XTAL.
    MOD 1/4  - Sound board (Z8400BB1, 2 x YM2203C, 2 x Y3014B), one EPROM, two 8 dip switches banks, a small sub board with OKI M5205.
    MOD 4/2a - Tilemap board, has logic + 4 ROMs, long thin sub-board (C0466-1) with no chips, just routing along one edge.
    MOD 4/3  - Tilemap board, has logic + 2 ROMs, long thin sub-board (C0465-1) with no chips, just routing along one edge.
    MOD 21/1 - Logic, 2 PROMs, 20.000 MHz XTAL.
    MOD 51/3 - Sprite board, has logic + 4 ROMs and 1 PROM.

    The program is the one of cabal with the hardware accesses moved. The text and background maps
    are written straight to the MOD 4 boards, in the order of the original game. The program keeps
    the sprites in a five byte list and converts it every frame, giving the sprite colours in use 8
    palettes on the sprite board, and reads the inputs and DIP switches from the MOD 1 board. It
    also moves the grenade counters a column inwards and changes a few sprite colours.

    The MOD 1/4 board takes EPROM A15 from its decoder PROM, and its program acknowledges the M5205
    interrupt by writing 0x6002, next to the latch. The program copies the DIP switches to bytes 1 and
    3 of the shared RAM, and the 68000 forces switches SW1:6-8 (button inversion, flip screen and
    trackball size) and SW2:7 off.

    TODO:
    - MOD 1/4 clocks
*/


#include "emu.h"

#include "../gaelco/gaelco_ms_mod1.h"
#include "../gaelco/gaelco_ms_mod21.h"
#include "../gaelco/gaelco_ms_mod4.h"
#include "../gaelco/gaelco_ms_mod51.h"
#include "../gaelco/gaelco_ms_mod61.h"

#include "cpu/m68000/m68000.h"

#include "screen.h"
#include "speaker.h"


namespace {

class cabal_ms_state : public driver_device
{
public:
	cabal_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_mod1(*this, "mod1"),
		m_mod4_bg(*this, "mod4_bg"),
		m_mod4_tx(*this, "mod4_tx"),
		m_mod21(*this, "mod21"),
		m_mod51(*this, "mod51"),
		m_mod6(*this, "mod6"),
		m_screen(*this, "screen"),
		m_gfxdecode(*this, "gfxdecode"),
		m_spriteram(*this, "spriteram", 0x800, ENDIANNESS_BIG)
	{ }

	void cabalm(machine_config &config) ATTR_COLD;

protected:
	virtual void machine_start() override ATTR_COLD;

private:
	required_device<cpu_device> m_maincpu;
	required_device<gaelco_ms_mod1_adpcm_device> m_mod1;
	required_device<gaelco_ms_mod4_device> m_mod4_bg;
	required_device<gaelco_ms_mod4_device> m_mod4_tx;
	required_device<gaelco_ms_mod21_device> m_mod21;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;
	required_device<screen_device> m_screen;
	required_device<gfxdecode_device> m_gfxdecode;

	memory_share_creator<u16> m_spriteram;

	u8 m_scroll[2][2]{}; // background and text boards

	void tx_tile_cb(u16 data, u32 &code, u32 &color, u8 &flags);
	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	uint32_t screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	void vblank_irq(int state);

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
};


void cabal_ms_state::machine_start()
{
	save_item(NAME(m_scroll));
}


void cabal_ms_state::tx_tile_cb(u16 data, u32 &code, u32 &color, u8 &flags)
{
	// the original game format, the characters are in the upper half of the EPROMs
	code = (data & 0x03ff) | 0x0800;
	color = data >> 10;
}

void cabal_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-11 in attribute bits 0-3, palette in bits 4-6 and flip X in bit 7; no colour bytes and no
	// X bit 8, a list of 256 entries
	code |= (attr & 0x0f) << 8;
	palette = BIT(attr, 4, 3);
	flipx = BIT(attr, 7);
}

uint32_t cabal_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	// the program writes 0xe6 and 0 to both boards
	for (int i = 0; i < 2; i++)
	{
		gaelco_ms_mod4_device &board = i ? *m_mod4_tx : *m_mod4_bg;
		board.set_scrollx(m_scroll[i][0]);
		board.set_scrolly(m_scroll[i][1]);
	}

	m_mod4_bg->draw(screen, bitmap, cliprect);
	m_mod51->draw(bitmap, cliprect, *m_gfxdecode->gfx(0));
	m_mod4_tx->draw(screen, bitmap, cliprect);

	return 0;
}

void cabal_ms_state::vblank_irq(int state)
{
	if (state)
		m_maincpu->set_input_line(4, ASSERT_LINE);
}


void cabal_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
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
		space.install_ram(start, start + 0x7ff, m_spriteram.target());
		break;

	case 0xb: // text and background MOD 4 boards, their scroll registers at 0x800
	case 0xc:
	{
		u8 const which = (select == 0xb) ? 1 : 0;
		gaelco_ms_mod4_device &board = which ? *m_mod4_tx : *m_mod4_bg;
		space.install_readwrite_handler(start, start + 0x7ff,
				read16sm_delegate(board, FUNC(gaelco_ms_mod4_device::vram_r)), write16s_delegate(board, FUNC(gaelco_ms_mod4_device::vram_w)));
		space.install_write_handler(start + 0x800, start + 0x803,
				write8sm_delegate(*this, [this, which] (offs_t offset, u8 data) { m_scroll[which][offset] = data; }, "scroll_w"), 0xff00);
		break;
	}

	// MOD 1, A1-A3; it also answers at 0x3fff0, where the program wants a word other than 0 (an erased EPROM
	// area in the original game) to run the attract demo
	case 0xf:
		space.install_readwrite_handler(start, end, 0x00000f, 0, 0,
				read16sm_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_r)), write16s_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_w)));
		break;
	}
}


static INPUT_PORTS_START( cabalm )
	PORT_INCLUDE( gaelco_ms_mod1 )

	PORT_START("SW1") // MOD 1 YM2203 #2 port B, the low byte of the original game's DSW
	PORT_DIPNAME( 0x0f, 0x0f, DEF_STR( Coinage ) ) PORT_DIPLOCATION("SW1:8,7,6,5") PORT_CONDITION("SW1", 0x10, NOTEQUALS, 0x00)
	PORT_DIPSETTING(    0x0a, DEF_STR( 6C_1C ) )
	PORT_DIPSETTING(    0x0b, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x0d, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 8C_3C ) )
	PORT_DIPSETTING(    0x0e, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 5C_3C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 3C_2C ) )
	PORT_DIPSETTING(    0x0f, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(    0x09, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x07, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x06, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x05, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Free_Play ) )
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:8,7") PORT_CONDITION("SW1", 0x10, EQUALS, 0x00)
	PORT_DIPSETTING(    0x00, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_1C ) )
	PORT_DIPNAME( 0x0c, 0x0c, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:6,5") PORT_CONDITION("SW1", 0x10, EQUALS, 0x00)
	PORT_DIPSETTING(    0x0c, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 1C_6C ) )
	PORT_DIPNAME( 0x10, 0x10, "Coin Mode" ) PORT_DIPLOCATION("SW1:4")
	PORT_DIPSETTING(    0x10, "Mode 1" )
	PORT_DIPSETTING(    0x00, "Mode 2" )
	PORT_DIPUNUSED_DIPLOC( 0x20, IP_ACTIVE_LOW, "SW1:3" )
	PORT_DIPUNUSED_DIPLOC( 0x40, IP_ACTIVE_LOW, "SW1:2" )
	PORT_DIPUNUSED_DIPLOC( 0x80, IP_ACTIVE_LOW, "SW1:1" )

	PORT_START("SW2") // MOD 1 YM2203 #2 port A, the high byte of the original game's DSW
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW2:8,7")
	PORT_DIPSETTING(    0x02, "2" )
	PORT_DIPSETTING(    0x03, "3" )
	PORT_DIPSETTING(    0x01, "5" )
	PORT_DIPSETTING(    0x00, "121 (Cheat)")
	PORT_DIPNAME( 0x0c, 0x0c, DEF_STR( Bonus_Life ) ) PORT_DIPLOCATION("SW2:6,5")
	PORT_DIPSETTING(    0x0c, "150k 650k 500k+" )
	PORT_DIPSETTING(    0x08, "200k 800k 600k+" )
	PORT_DIPSETTING(    0x04, "300k 1000k 700k+" )
	PORT_DIPSETTING(    0x00, "300k Only" )
	PORT_DIPNAME( 0x30, 0x20, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:4,3")
	PORT_DIPSETTING(    0x30, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x10, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Very_Hard ) )
	PORT_DIPUNUSED_DIPLOC( 0x40, IP_ACTIVE_LOW, "SW2:2" )
	PORT_DIPNAME( 0x80, 0x80, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:1")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x80, DEF_STR( On ) )
INPUT_PORTS_END


static const gfx_layout sprite_layout =
{
	16, 16,
	RGN_FRAC(1, 1),
	4,
	{ 0, 8, 16, 24 },
	{ STEP8(0, 1), STEP8(16 * 32, 1) },
	{ STEP16(15 * 32, -32) },
	16 * 16 * 4
};

static GFXDECODE_START( gfx_cabal_ms )
	GFXDECODE_ENTRY( "sprites", 0, sprite_layout, 0x100, 8 )
GFXDECODE_END


void cabal_ms_state::cabalm(machine_config &config)
{
	// basic machine hardware
	M68000(config, m_maincpu, 20_MHz_XTAL / 2); // divisor unknown

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_eproms(5, 0x00000, 0x10000);
	m_mod6->set_eproms(6, 0x10000, 0x10000);
	m_mod6->set_eproms(4, 0x20000, 0x10000);
	m_mod6->set_install_callback(FUNC(cabal_ms_state::mod6_install));
	m_mod6->irq_ack().set_inputline(m_maincpu, 4, CLEAR_LINE);

	// video hardware
	SCREEN(config, m_screen);
	m_screen->set_raw(20_MHz_XTAL / 4, 320, 0, 256, 266, 24, 248); // MOD 21/1 PROMs 201 and 202
	m_screen->set_screen_update(FUNC(cabal_ms_state::screen_update));
	m_screen->screen_vblank().set(FUNC(cabal_ms_state::vblank_irq));
	m_screen->set_palette(m_mod21);

	GFXDECODE(config, m_gfxdecode, m_mod21, gfx_cabal_ms);

	GAELCO_MS_MOD21(config, m_mod21, 20_MHz_XTAL);
	m_mod21->set_screen(m_screen);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod21);
	m_mod51->set_list(256, 0, false);
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(cabal_ms_state::sprite_cb));

	GAELCO_MS_MOD4(config, m_mod4_bg);
	m_mod4_bg->set_timing(m_mod21);
	m_mod4_bg->set_palette(m_mod21);
	m_mod4_bg->set_color_base(0x300);
	m_mod4_bg->set_half_lines(9);
	m_mod4_bg->set_layout(TILEMAP_SCAN_ROWS, 16, 16);

	GAELCO_MS_MOD4(config, m_mod4_tx);
	m_mod4_tx->set_timing(m_mod21);
	m_mod4_tx->set_palette(m_mod21);
	m_mod4_tx->set_tile_size(8);
	m_mod4_tx->set_planes(2);
	m_mod4_tx->set_layout(TILEMAP_SCAN_ROWS, 32, 32);
	m_mod4_tx->set_transparent_pen(3);
	m_mod4_tx->set_tile_callback(FUNC(cabal_ms_state::tx_tile_cb));

	// sound hardware
	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD1_ADPCM(config, m_mod1, 4'000'000); // unknown, no crystal on the board
	m_mod1->set_ym_clock(1'119'838); // unknown, gives the pitch of the original game
	m_mod1->set_rom_a15_output(true);
	m_mod1->set_latch_int_ack(true);
	m_mod1->in_callback<0>().set_ioport("IN0");
	m_mod1->in_callback<1>().set_ioport("IN1");
	m_mod1->in_callback<2>().set_ioport("SW2");
	m_mod1->in_callback<3>().set_ioport("SW1");
	m_mod1->add_route(ALL_OUTPUTS, "mono", 1.0);
}

ROM_START( cabalm )
	ROM_REGION( 0x100000, "maincpu", 0 ) // on MOD 6/1 board
	ROM_LOAD16_BYTE( "mod_6-1_ca_303.ic17",   0x00000, 0x08000, CRC(8ee66b0b) SHA1(78124848c8ec76c108a219a4e9a087f39489230a) )
	ROM_LOAD16_BYTE( "mod_6-1_ca_306.ic8",    0x00001, 0x08000, CRC(9de579d9) SHA1(dcab2f615235069788044fafb36deed4422b72a1) )
	ROM_LOAD16_BYTE( "mod_6-1_ca_302.ic20",   0x10000, 0x08000, CRC(04431f63) SHA1(a8e2980ccdb174c8c84b983d73d7c595b0babdb8) )
	ROM_LOAD16_BYTE( "mod_6-1_ca_305.ic11",   0x10001, 0x08000, CRC(8eb01277) SHA1(567e66d7a2781737fc81ae74cd8fa6e6571a0e25) )
	ROM_LOAD16_BYTE( "mod_6-1_ca_301.ic26",   0x20000, 0x08000, CRC(6c5bd9dd) SHA1(fa69a567990d9dfb6a79e2b16fde1ce1626250ea) )
	ROM_LOAD16_BYTE( "mod_6-1_ca_304.ic25",   0x20001, 0x08000, CRC(f9d7a8a2) SHA1(c425fa5e69fef4eefeaf597f95acc3a249705863) )

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD 6/1 board, address decoder
	ROM_LOAD( "mod_6-1_632_gal16v8.ic7", 0x000, 0x117, CRC(6d65afb6) SHA1(b806396c2a71f5549705c24c778157857d0be4f6) )

	ROM_REGION( 0x10000, "mod1", 0 ) // on MOD 1/4 board
	ROM_LOAD( "mod_1-4_ca_101.ic12",          0x00000, 0x10000, CRC(1189d0ce) SHA1(a992006377c3b0c952337a2331d437458027bba4) )

	ROM_REGION( 0x80000, "mod4_bg", ROMREGION_INVERT ) // on MOD 4/2a board
	ROM_LOAD32_BYTE( "mod_4-2a_ca_4a01.ic17", 0x00003, 0x20000, CRC(f84786bb) SHA1(16f035eea5ff1978877951661a8e8fe8991e340c) )
	ROM_LOAD32_BYTE( "mod_4-2a_ca_4a02.ic16", 0x00002, 0x20000, CRC(8de8c6b2) SHA1(da06ceaa01158821205ba74419be012e94597db8) )
	ROM_LOAD32_BYTE( "mod_4-2a_ca_4a03.ic15", 0x00001, 0x20000, CRC(3b5d606b) SHA1(b09bf470fcda3e8bc8f5f3a893266abad4b56f26) )
	ROM_LOAD32_BYTE( "mod_4-2a_ca_4a04.ic14", 0x00000, 0x20000, CRC(9df7e3d9) SHA1(8ce55381d9087ca14cec3924222f0c277580e6c9) )

	ROM_REGION( 0x20000, "mod4_tx", ROMREGION_INVERT ) // on MOD 4/3 board
	ROM_LOAD16_BYTE( "mod_4-3_ca_401.ic17",   0x00001, 0x10000, CRC(fad717b2) SHA1(0654abf09c473f3b6c868f1198edd37e358fdd13) ) // 0x0000-0x3fff empty, the rest 4 copies of the same 8 KB
	ROM_LOAD16_BYTE( "mod_4-3_ca_402.ic16",   0x00000, 0x10000, CRC(c203912c) SHA1(702a0f2841aa18cb4573128ca19cc4a8d8fa3f3e) ) // 0x0000-0x3fff empty, the rest 4 copies of the same 8 KB

	ROM_REGION( 0x80000, "sprites", ROMREGION_INVERT ) // on MOD 51/3
	ROM_LOAD32_BYTE( "mod_51-3_ca_501.ic43",  0x00003, 0x20000, CRC(9786bffd) SHA1(31341475f2c0dea6e4bc3e2f14888e52de03a6c7) )
	ROM_LOAD32_BYTE( "mod_51-3_ca_502.ic42",  0x00002, 0x20000, CRC(8dc0ff51) SHA1(b4d4755ed31574cd0206d4d5f4f6ea23bc8bf27e) )
	ROM_LOAD32_BYTE( "mod_51-3_ca_503.ic41",  0x00001, 0x20000, CRC(14d8720b) SHA1(f8438345482d244593d61d848e991cd28ff9997b) )
	ROM_LOAD32_BYTE( "mod_51-3_ca_504.ic40",  0x00000, 0x20000, CRC(3048eb6d) SHA1(7af78233aeef1fcd4edab10bba562502b57a747d) )

	ROM_REGION( 0x200, "mod21", 0 ) // on MOD 21/1 board
	ROM_LOAD( "mod_21-1_201_82s129.ic4",      0x00000, 0x00100, CRC(2697da58) SHA1(e62516b886ff6e204b718e5f0c6ce2712e4b7fc5) )
	ROM_LOAD( "mod_21-1_p0202_82s129.ic12",   0x00100, 0x00100, CRC(e434128a) SHA1(ef0f6d8daef8b25211095577a182cdf120a272c1) )

	ROM_REGION( 0x20, "mod1:prom", 0 ) // on MOD 1/4 board
	ROM_LOAD( "mod_1-4_112_82s123.ic20",      0x00000, 0x00020, CRC(267d835b) SHA1(056a86dafa13d476118ce019622d7af9461e2850) )

	ROM_REGION( 0x200, "plds", ROMREGION_ERASEFF )
	ROM_LOAD( "mod_6-1_605_gal16v8.ic13",     0x00000, 0x00117, CRC(45b8e164) SHA1(2e227ac5171ebf14e1d1f7214626ef4df0d5ae99) )
	ROM_LOAD( "mod_4-2a_p0403_pal16r8a.ic19", 0x00000, 0x00104, CRC(16379b0d) SHA1(5379560b0ec7c67cbe131a581a347b86395f34ac) )
	ROM_LOAD( "mod_4-3_403_gal16v8.ic29",     0x00000, 0x00117, CRC(c136de93) SHA1(116f6d3b456d20621ab07a005c1421f57569915c) )
	ROM_LOAD( "mod_51-3_502_gal16v8.ic46",    0x00000, 0x00104, NO_DUMP )
ROM_END

} // anonymous namespace


GAME( 1988, cabalm, cabal, cabalm, cabalm, cabal_ms_state, empty_init, ROT0, "bootleg (Gaelco / Ervisa)", "Cabal (Modular System)", MACHINE_SUPPORTS_SAVE )
