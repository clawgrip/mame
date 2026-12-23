// license:BSD-3-Clause
// copyright-holders:

/*
    Black Tiger (Modular System)

    As with most of the 'Modular System' setups, the hardware is heavily modified from the original
    and consists of a multi-board stack in a cage, hence different driver.

    The Modular System cage contains 6 main boards for this game.

    MOD3-4 - Z80 board (CPU + 5 ROMs + RAM + 24MHz XTAL).
    MOD21/1 - Logic, 2 PROMs, palette RAM, 20 MHz XTAL.
    MOD1/5 - Sound board (Z80, 2xYM2203C). 2 8-dips banks.
    MOD51/1 - Sprite board, has logic + 4 sprite ROMs.
    MOD 4/3 - Tilemap board, has logic + 2 tilemap ROMs, long thin sub-board (CAR-0484/1 SOLD) with no chips, just routing along one edge.
    MOD 4/3 - Tilemap board, has logic + 4 tilemap ROMs, long thin sub-board (CAR-0484/1 SOLD) with no chips, just routing along one edge.

    The program keeps the whole background map of the original game in 16 KB of RAM and, as the screen
    scrolls, copies the tiles around it to the background MOD 4 board, whose tile map is 32 x 16 tiles.

    The decoder PROM on the CPU sub board (P0322) takes A11-A15 and bits 0-2 and 4 of the latch at 0xd800,
    which select the 16 KB of EPROM at 0x8000-0xbfff (the program writes the bank of the original game plus
    8) and what appears at 0xc000-0xcfff:
    0x00       background MOD 4 board: tile map at 0xc000-0xc3ff, scroll registers at 0xc400-0xc403
    0x04       sprite board: sprite list at 0xc000-0xc1ff
    0x06       interrupt acknowledge at 0xc000-0xc7ff
    0x07       MOD 1 board at 0xc000-0xc7ff
    0x10-0x13  background map RAM
    0x17       text MOD 4 board scroll registers at 0xc800-0xc803
    With bit 4 low the palette is at 0xc800-0xcfff.

    Every frame the program copies the sprite list of the original game to the sprite board, with the Y
    position counted from the bottom and attribute bit 4 inverted.

    The sound program passes the flip screen switch of the original game always off and its cabinet
    switch always upright, so the program never flips the screen.
*/


#include "emu.h"

#include "../gaelco/gaelco_ms_mod1.h"
#include "../gaelco/gaelco_ms_mod21.h"
#include "../gaelco/gaelco_ms_mod3.h"
#include "../gaelco/gaelco_ms_mod4.h"
#include "../gaelco/gaelco_ms_mod51.h"

#include "cpu/z80/z80.h"

#include "screen.h"
#include "speaker.h"


namespace {

class blktiger_ms_state : public driver_device
{
public:
	blktiger_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_mod1(*this, "mod1"),
		m_mod3(*this, "mod3"),
		m_mod4_bg(*this, "mod4_bg"),
		m_mod4_tx(*this, "mod4_tx"),
		m_mod21(*this, "mod21"),
		m_mod51(*this, "mod51")
	{ }

	void blktigerm(machine_config &config) ATTR_COLD;

private:
	required_device<cpu_device> m_maincpu;
	required_device<gaelco_ms_mod1_device> m_mod1;
	required_device<gaelco_ms_mod3_decoder_device> m_mod3;
	required_device<gaelco_ms_mod4_device> m_mod4_bg;
	required_device<gaelco_ms_mod4_device> m_mod4_tx;
	required_device<gaelco_ms_mod21_device> m_mod21;
	required_device<gaelco_ms_mod51_device> m_mod51;

	TILEMAP_MAPPER_MEMBER(bg_scan);
	void bg_tile_cb(u16 data, u32 &code, u32 &color, u8 &flags);
	void tx_tile_cb(u16 data, u32 &code, u32 &color, u8 &flags);
	void mod3_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	uint32_t screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void main_map(address_map &map) ATTR_COLD;
};


void blktiger_ms_state::main_map(address_map &map)
{
	map(0x0000, 0xffff).m(m_mod3, FUNC(gaelco_ms_mod3_decoder_device::map));
}

void blktiger_ms_state::mod3_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	switch (select)
	{
	case 0xb: // text MOD 4 board: the scroll registers with A12 low and the RAM with A12 high
		if (BIT(lines, 0))
		{
			space.install_readwrite_handler(start, end,
					read8sm_delegate(*m_mod4_tx, FUNC(gaelco_ms_mod4_device::vram8_r)), write8sm_delegate(*m_mod4_tx, FUNC(gaelco_ms_mod4_device::vram8_w)));
		}
		else
		{
			space.install_write_handler(start, start + 0x003, write8sm_delegate(*m_mod4_tx, FUNC(gaelco_ms_mod4_device::scroll8_w)));
		}
		break;

	case 0xc: // background MOD 4 board
		space.install_readwrite_handler(start, start + 0x3ff,
				read8sm_delegate(*m_mod4_bg, FUNC(gaelco_ms_mod4_device::vram8_r)), write8sm_delegate(*m_mod4_bg, FUNC(gaelco_ms_mod4_device::vram8_w)));
		space.install_write_handler(start + 0x400, start + 0x403, write8sm_delegate(*m_mod4_bg, FUNC(gaelco_ms_mod4_device::scroll8_w)));
		break;
	}
}

void blktiger_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// palette in attribute bits 0-2, flip X in bit 3, X bit 8 in bit 4 and code bits 8-10 in bits 5-7
	code |= BIT(attr, 5, 3) << 8;
	palette = attr & 0x07;
	flipx = BIT(attr, 3);
	x8 = BIT(attr, 4);
}

uint32_t blktiger_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	// the program writes the scroll of the original game minus 26 and 1, which the boards add back
	bitmap.fill(m_mod21->black_pen(), cliprect);

	m_mod4_bg->draw(screen, bitmap, cliprect, TILEMAP_DRAW_LAYER1);
	m_mod51->draw(bitmap, cliprect);
	m_mod4_bg->draw(screen, bitmap, cliprect, TILEMAP_DRAW_LAYER0);
	m_mod4_tx->draw(screen, bitmap, cliprect);

	return 0;
}

TILEMAP_MAPPER_MEMBER(blktiger_ms_state::bg_scan)
{
	// two pages of 16 x 16 tiles
	return (col & 0x0f) | ((row & 0x0f) << 4) | ((col & 0x10) << 4);
}

void blktiger_ms_state::bg_tile_cb(u16 data, u32 &code, u32 &color, u8 &flags)
{
	// the original game format, the program copies the entries unchanged
	code = data & 0x07ff;
	color = BIT(data, 11, 4);
	flags = BIT(data, 15) ? TILE_FLIPX : 0;
}

void blktiger_ms_state::tx_tile_cb(u16 data, u32 &code, u32 &color, u8 &flags)
{
	code = (data & 0xff) | ((data & 0xe000) >> 5);
	color = BIT(data, 8, 5);
}

static INPUT_PORTS_START( blktigerm )
	PORT_INCLUDE( gaelco_ms_mod1 )

	PORT_START("SW1") // MOD 1 YM2203 #2 port B, the sound program sets bits 6-7 (flip screen and test mode off)
	PORT_DIPNAME( 0x07, 0x07, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:8,7,6")
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x07, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x06, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x05, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_5C ) )
	PORT_DIPNAME( 0x38, 0x38, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:5,4,3")
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x38, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x28, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x18, DEF_STR( 1C_5C ) )
	PORT_DIPUNUSED_DIPLOC( 0x40, 0x40, "SW1:2" )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW1:1" )

	PORT_START("SW2") // MOD 1 YM2203 #2 port A, the sound program clears bit 7 (upright cabinet)
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW2:8,7")
	PORT_DIPSETTING(    0x02, "2" )
	PORT_DIPSETTING(    0x03, "3" )
	PORT_DIPSETTING(    0x01, "5" )
	PORT_DIPSETTING(    0x00, "7")
	PORT_DIPNAME( 0x1c, 0x0c, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:6,5,4")
	PORT_DIPSETTING(    0x1c, "1 (Easiest)")
	PORT_DIPSETTING(    0x18, "2" )
	PORT_DIPSETTING(    0x14, "3" )
	PORT_DIPSETTING(    0x10, "4" )
	PORT_DIPSETTING(    0x0c, "5 (Normal)" )
	PORT_DIPSETTING(    0x08, "6" )
	PORT_DIPSETTING(    0x04, "7" )
	PORT_DIPSETTING(    0x00, "8 (Hardest)" )
	PORT_DIPNAME( 0x20, 0x20, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:3")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x20, DEF_STR( On ) )
	PORT_DIPNAME( 0x40, 0x40, DEF_STR( Allow_Continue ) ) PORT_DIPLOCATION("SW2:2")
	PORT_DIPSETTING(    0x00, DEF_STR( No ) )
	PORT_DIPSETTING(    0x40, DEF_STR( Yes ) )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW2:1" )
INPUT_PORTS_END

void blktiger_ms_state::blktigerm(machine_config &config)
{
	// basic machine hardware
	Z80(config, m_maincpu, 24_MHz_XTAL / 4); // divisor unknown
	m_maincpu->set_addrmap(AS_PROGRAM, &blktiger_ms_state::main_map);

	using decoder = gaelco_ms_mod3_decoder_device;
	GAELCO_MS_MOD3_DECODER(config, m_mod3);
	m_mod3->set_board(decoder::board::MOD3_4);
	m_mod3->set_lines({ decoder::latch_bit(4), decoder::addr(11), decoder::addr(12), decoder::addr(13), decoder::addr(14), decoder::addr(15), decoder::latch_bit(0), decoder::latch_bit(1), decoder::latch_bit(2) });
	m_mod3->set_palette_board(m_mod21);
	m_mod3->set_sprite_board(m_mod51);
	m_mod3->set_sound_board(m_mod1);
	m_mod3->set_install_callback(FUNC(blktiger_ms_state::mod3_install));
	m_mod3->irq_ack().set_inputline(m_maincpu, INPUT_LINE_IRQ0, CLEAR_LINE);

	// video hardware
	screen_device &screen(SCREEN(config, "screen"));
	screen.set_raw(20_MHz_XTAL / 4, 320, 0, 256, 266, 16, 240); // MOD 21/1 PROMs 201 and 202
	screen.set_screen_update(FUNC(blktiger_ms_state::screen_update));
	screen.screen_vblank().set_inputline(m_maincpu, INPUT_LINE_IRQ0, ASSERT_LINE);
	screen.set_palette(m_mod21);

	GAELCO_MS_MOD21(config, m_mod21, 20_MHz_XTAL);
	m_mod21->set_screen(screen);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_video_board(m_mod21);
	m_mod51->set_palette_line(2);
	m_mod51->set_list(128, 0, true); // no colour bytes
	m_mod51->set_sprite_callback(FUNC(blktiger_ms_state::sprite_cb));

	GAELCO_MS_MOD4(config, m_mod4_bg);
	m_mod4_bg->set_video_board(m_mod21);
	m_mod4_bg->set_palette_line(1);
	m_mod4_bg->set_half_lines(9);
	m_mod4_bg->set_layout(FUNC(blktiger_ms_state::bg_scan), 32, 16);
	m_mod4_bg->set_tile_callback(FUNC(blktiger_ms_state::bg_tile_cb));

	GAELCO_MS_MOD4(config, m_mod4_tx);
	m_mod4_tx->set_video_board(m_mod21);
	m_mod4_tx->set_palette_line(0);
	m_mod4_tx->set_tile_size(8);
	m_mod4_tx->set_planes(2);
	m_mod4_tx->set_byte_line(10);
	m_mod4_tx->set_tile_callback(FUNC(blktiger_ms_state::tx_tile_cb));

	// sound hardware
	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD1(config, m_mod1, 4'000'000); // unknown, no crystal on the board
	m_mod1->set_ym_clock(1'789'773); // unknown, gives the pitch of the original game
	m_mod1->set_int_period(attotime::from_hz(950)); // unknown source, about 950 Hz gives the tempo of the original game
	m_mod1->set_host_nmi(true);
	m_mod1->in_callback<0>().set_ioport("IN0");
	m_mod1->in_callback<1>().set_ioport("IN1");
	m_mod1->in_callback<2>().set_ioport("SW2");
	m_mod1->in_callback<3>().set_ioport("SW1");
	m_mod1->add_route(ALL_OUTPUTS, "mono", 1.0);
}

ROM_START( blktigerm )
	ROM_REGION( 0x50000, "mod3", 0 ) // on MOD 3/4 board
	ROM_LOAD( "3_bl_303_b.ic12", 0x00000, 0x10000, CRC(72114f6b) SHA1(049e747431cd95db2e7414467754424f68a8d757) )
	ROM_LOAD( "3_bl_302_c.ic13", 0x10000, 0x10000, CRC(c943415f) SHA1(08e82d2557de01c979a0a58b5433e9bdcdb118cb) )
	ROM_LOAD( "3_bl_301.ic14",   0x20000, 0x08000, CRC(b4525312) SHA1(958ce9a7f41422f3011412e4a16dd3ad65019733) )
	ROM_RELOAD(                  0x28000, 0x08000 )
	ROM_LOAD( "3_bl_304.ic18",   0x30000, 0x10000, CRC(36f669c6) SHA1(e91fd222919904d4d4b3ef70a22ab599a7cfa263) )
	ROM_LOAD( "3_bl_305.ic19",   0x40000, 0x10000, CRC(b30a99af) SHA1(19d6dbe11ffeb9a21dbfe75eb39ce9ceaef5eb31) )

	ROM_REGION( 0x200, "mod3:prom", 0 ) // on the CPU sub board, address decoder
	ROM_LOAD( "3_subcpu_p0322_82s147.bin", 0x000, 0x200, CRC(6d427336) SHA1(6ce1ef41df2b450fafe11c3021991618bdb771ed) )

	ROM_REGION( 0x8000, "mod1", 0 )
	ROM_LOAD( "1_bl_101.ic12",  0x0000, 0x8000, CRC(14028686) SHA1(64dc219d906f1bdd0c2bc05aff5aa73e001a6901) )

	ROM_REGION( 0x20, "mod1:prom", 0 )
	ROM_LOAD( "1_p0101_82s123.ic20", 0x00, 0x20, CRC(3fd60d3a) SHA1(8100fa7453638ac40193b5d92404f41b101ed2cc) )

	ROM_REGION( 0x8000, "mod4_tx", ROMREGION_INVERT ) // on one of the MOD 4/3 boards, both ROMs 0xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD16_BYTE( "4_bl_401.ic17",  0x0001, 0x4000, CRC(ab1afb3d) SHA1(555332ccfb69e65b776f94ffac9a4a051fb6f09e) )
	ROM_CONTINUE(                      0x0001, 0x4000 )
	ROM_LOAD16_BYTE( "4_bl_402.ic16",  0x0000, 0x4000, CRC(89445b11) SHA1(7d9ab6e88d7de3a0e31b3b8a5e57dd39afd7940d) )
	ROM_CONTINUE(                      0x0000, 0x4000 )

	ROM_REGION( 0x40000, "mod4_bg", ROMREGION_INVERT ) // on the other MOD 4/3 board
	ROM_LOAD32_BYTE( "4_a_bl_4a01.ic17",  0x00003, 0x10000, CRC(fc00fd6c) SHA1(066714421fa782c6cfad9f695f05e6e3551ffdc7) )
	ROM_LOAD32_BYTE( "4_a_bl_4a02.ic16",  0x00002, 0x10000, CRC(49cd8afa) SHA1(147b65dad4f05b940d1f7a4028f5748ba1b7daa5) )
	ROM_LOAD32_BYTE( "4_a_bl_4a03.ic15",  0x00001, 0x10000, CRC(50207dd4) SHA1(bee343fbefc817fa14b8b303f013bf5b89e911f8) )
	ROM_LOAD32_BYTE( "4_a_bl_4a04.ic14",  0x00000, 0x10000, CRC(4bb0c1ba) SHA1(9433c78f0de7cb1f92b22612b9f3c51d813b025a) )

	ROM_REGION( 0x20, "mod4_bg:prom", 0 ) // priority
	ROM_LOAD( "4_a_bl_82s123.ic13", 0x00, 0x20, CRC(671f1183) SHA1(dbc21c3922c5e69340daa9008e1200f1304b3e8f) )

	ROM_REGION( 0x40000, "mod51", ROMREGION_INVERT ) // on MOD 51/1 board
	ROM_LOAD32_BYTE( "51_bl_501.ic43",   0x00003, 0x10000, CRC(ace32b94) SHA1(4a09e8dc73bd16f7d378aefbe5d433dd1396f97d) )
	ROM_LOAD32_BYTE( "51_bl_502.ic42",   0x00002, 0x10000, CRC(f6c4cc0b) SHA1(678fd71e90237f8e19eae78fe150a4c5d3494c6c) )
	ROM_LOAD32_BYTE( "51_bl_503.ic41",   0x00001, 0x10000, CRC(61e3ae0b) SHA1(cbb83827f027acd6b905f4210476810bcd4b03a9) )
	ROM_LOAD32_BYTE( "51_bl_504.ic40",   0x00000, 0x10000, CRC(2cb45034) SHA1(b2fd3b7b7b9d68b6ff1985166b106e65b17dbb23) )

	ROM_REGION( 0x200, "mod21", 0 ) // on MOD 21/1 board
	ROM_LOAD( "21_p0201_82s129.ic4",       0x000, 0x0100, CRC(2697da58) SHA1(e62516b886ff6e204b718e5f0c6ce2712e4b7fc5) )
	ROM_LOAD( "21_p0202_82s129.ic12",      0x100, 0x0100, CRC(e434128a) SHA1(ef0f6d8daef8b25211095577a182cdf120a272c1) )

	ROM_REGION( 0x104, "plds", ROMREGION_ERASEFF )
	ROM_LOAD( "4_p0403_pal16r8a-2cn.ic29",   0x000, 0x104, BAD_DUMP CRC(16379b0d) SHA1(5379560b0ec7c67cbe131a581a347b86395f34ac) ) // not dumped, assumed to be the same as Double Dragon's
	ROM_LOAD( "4_a_p0403_pal16r8a-2cn.ic29", 0x000, 0x104, BAD_DUMP CRC(16379b0d) SHA1(5379560b0ec7c67cbe131a581a347b86395f34ac) ) // not dumped, assumed to be the same as Double Dragon's
ROM_END

} // anonymous namespace


GAME( 1991, blktigerm,  blktiger,  blktigerm,  blktigerm,  blktiger_ms_state, empty_init, ROT0, "bootleg (Gaelco / Ervisa)", "Black Tiger (Modular System)", MACHINE_SUPPORTS_SAVE )
