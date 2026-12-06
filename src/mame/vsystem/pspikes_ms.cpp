// license:BSD-3-Clause
// copyright-holders:

/*
    Power Spikes (Modular System)

    As with most of the 'Modular System' setups, the hardware is heavily modified from the original
    and consists of a multi-board stack in a cage, hence different driver.

    For this game the Modular System cage contains 6 main boards and 1 sub board.
    More information and PCB pictures: https://www.recreativas.org/modular-system-super-volleyball-11089-gaelco-sa

    MOD-6/1  - MC68000CP12, 2 ROMs, RAMs, 20 MHz XTAL.
    MOD 1/4  - Sound board (Z8400BB1, 2 x YM2203C), one EPROM, two 8 dip switches banks, a small sub board with OKI M5205.
    MOD 21/1 - Logic, 2 PROMs, 28.000 MHz XTAL.
    MOD 4/3  - Tilemap board, has logic + 4 tilemap ROMs, long thin sub-board (C0485 SOLD) with no chips, just routing along one edge.
    MODULAR SYSTEM 2 MOD 5/1 - Red sprite ROM board, 16 sprite ROMs populated (maximum 24 ROMs)
    MOD 51/1 - Sprite board, has logic, a PROM, and 4 empty ROM sockets. Sprite ROMs are actually on the below board.

    TODO:
    - sound
    - positions: the fitted ones of the MOD 4 and MOD 51 boards (see those devices) put the layer 2
      pixels right and the sprites 4 pixels right and 6 lines up, the players above the court; the
      corrections keep the alignment of the original game. Of the other games with horizontal PROM 204,
      Last Duel needs other corrections and Legend of Hero Tonma none, the reason is unknown. The sprite
      list decoding is unsure too: some sprite texts come out garbled, also on pspikesb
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

class pspikes_ms_state : public driver_device
{
public:
	pspikes_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_mod1(*this, "mod1"),
		m_mod4(*this, "mod4"),
		m_mod21(*this, "mod21"),
		m_mod51(*this, "mod51"),
		m_mod6(*this, "mod6"),
		m_gfxdecode(*this, "gfxdecode"),
		m_scrollram(*this, "scrollram", 0x1000, ENDIANNESS_BIG),
		m_spriteram(*this, "spriteram", 0x800, ENDIANNESS_BIG)
	{ }

	void pspikesm(machine_config &config) ATTR_COLD;

protected:
	virtual void machine_start() override ATTR_COLD;

private:
	required_device<cpu_device> m_maincpu;
	required_device<gaelco_ms_mod1_adpcm_device> m_mod1;
	required_device<gaelco_ms_mod4_device> m_mod4;
	required_device<gaelco_ms_mod21_device> m_mod21;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;
	required_device<gfxdecode_device> m_gfxdecode;

	memory_share_creator<u16> m_scrollram;
	memory_share_creator<u16> m_spriteram;

	uint8_t m_gfxbank = 0;
	u8 m_scrolly = 0;

	void tile_cb(u16 data, u32 &code, u32 &color, u8 &flags);
	void gfxbank_scrolly_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	uint32_t screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
};


void pspikes_ms_state::tile_cb(u16 data, u32 &code, u32 &color, u8 &flags)
{
	// as in the original, bit 12 picks a tile bank: bits 6-7 of the bank register when clear, bits 2-3 when set
	code = (data & 0x0fff) | (BIT(m_gfxbank, BIT(data, 12) ? 2 : 6, 2) << 12);
	color = data >> 13;
}

void pspikes_ms_state::gfxbank_scrolly_w(offs_t offset, u16 data, u16 mem_mask)
{
	// the tile bank in the upper byte, the Y scroll in the lower one
	if (ACCESSING_BITS_8_15 && ((data >> 8) != m_gfxbank))
	{
		m_gfxbank = data >> 8;
		m_mod4->mark_all_dirty();
	}
	if (ACCESSING_BITS_0_7)
		m_scrolly = data & 0xff;
}

void pspikes_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-13 in attribute bits 0-5, flip X in bit 6, flip Y in colour byte bit 6 and X bit 8 inverted
	// in bit 7
	code |= (attr & 0x3f) << 8;
	flipx = BIT(attr, 6);
	flipy = BIT(color, 6);
	x8 = BIT(~color, 7);
}

uint32_t pspikes_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	// an X scroll value for each line, and a Y scroll, to which the program writes -9
	m_mod4->set_scroll_rows(256);
	for (int i = 0; i < 256; i++)
		m_mod4->set_scrollx(i, m_scrollram[i]);
	m_mod4->set_scrolly(m_scrolly);

	m_mod4->draw(screen, bitmap, cliprect);

	m_mod51->draw(bitmap, cliprect, *m_gfxdecode->gfx(0));

	return 0;
}


void pspikes_ms_state::machine_start()
{
	save_item(NAME(m_gfxbank));
	save_item(NAME(m_scrolly));
}


void pspikes_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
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

	case 0xb: // MOD 4 board
		space.install_readwrite_handler(start, end,
				read16sm_delegate(*m_mod4, FUNC(gaelco_ms_mod4_device::vram_r)), write16s_delegate(*m_mod4, FUNC(gaelco_ms_mod4_device::vram_w)));
		break;

	case 0xc: // line scroll RAM, tile bank and Y scroll
		space.install_ram(start, start + 0xfff, m_scrollram.target());
		space.install_write_handler(start + 0x200, start + 0x201, write16s_delegate(*this, FUNC(pspikes_ms_state::gfxbank_scrolly_w)));
		break;

	case 0xf: // MOD 1, A1-A3
		space.install_readwrite_handler(start, end, 0x00000f, 0, 0,
				read16sm_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_r)), write16s_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_w)));
		break;
	}
}


static INPUT_PORTS_START( pspikesm )
	PORT_INCLUDE( gaelco_ms_mod1 )

	PORT_START("SW1") // MOD 1 YM2203 #2 port B
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:8,7")
	PORT_DIPSETTING(    0x01, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 1C_2C ) )
	PORT_DIPNAME( 0x0c, 0x0c, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:6,5")
	PORT_DIPSETTING(    0x04, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 1C_2C ) )
	PORT_DIPUNUSED_DIPLOC( 0x10, 0x10, "SW1:4" )
	PORT_DIPUNUSED_DIPLOC( 0x20, 0x20, "SW1:3" )
	PORT_DIPNAME( 0x40, 0x00, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW1:2")
	PORT_DIPSETTING(    0x40, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW1:1" )

	PORT_START("SW2") // MOD 1 YM2203 #2 port A
	PORT_DIPUNUSED_DIPLOC( 0x01, 0x01, "SW2:8" )
	PORT_DIPNAME( 0x06, 0x06, "1 Player Starting Score" ) PORT_DIPLOCATION("SW2:7,6")
	PORT_DIPSETTING(    0x06, "12-12" )
	PORT_DIPSETTING(    0x04, "11-11" )
	PORT_DIPSETTING(    0x02, "11-12" )
	PORT_DIPSETTING(    0x00, "10-12" )
	PORT_DIPNAME( 0x18, 0x18, "2 Players Starting Score" ) PORT_DIPLOCATION("SW2:5,4")
	PORT_DIPSETTING(    0x18, "9-9" )
	PORT_DIPSETTING(    0x10, "7-7" )
	PORT_DIPSETTING(    0x08, "5-5" )
	PORT_DIPSETTING(    0x00, "0-0" )
	PORT_DIPNAME( 0x20, 0x20, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:3")
	PORT_DIPSETTING(    0x20, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hard ) )
	PORT_DIPNAME( 0x40, 0x40, "2 Players Time Per Credit" ) PORT_DIPLOCATION("SW2:2")
	PORT_DIPSETTING(    0x40, "3 min" )
	PORT_DIPSETTING(    0x00, "2 min" )
	PORT_DIPNAME( 0x80, 0x80, "Debug" ) PORT_DIPLOCATION("SW2:1")
	PORT_DIPSETTING(    0x80, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
INPUT_PORTS_END


static const gfx_layout sprites_16x16x4_layout =
{
	16,16,
	RGN_FRAC(1,1),
	4,
	{ 0,8,16,24 },
	{ 0,1,2,3,4,5,6,7, 512,513,514,515,516,517,518,519 },
	{ STEP16(0,32) },
	16 * 16 * 4
};


static GFXDECODE_START( gfx_pspikes_ms )
	GFXDECODE_ENTRY( "sprites", 0, sprites_16x16x4_layout, 0, 16 ) // ok
GFXDECODE_END


void pspikes_ms_state::pspikesm(machine_config &config)
{
	// basic machine hardware
	M68000(config, m_maincpu, 20_MHz_XTAL / 2); // divisor unknown
	m_maincpu->set_vblank_int("screen", FUNC(pspikes_ms_state::irq1_line_assert));

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_eproms(5, 0x00000, 0x40000);
	m_mod6->set_install_callback(FUNC(pspikes_ms_state::mod6_install));
	m_mod6->irq_ack().set_inputline(m_maincpu, 1, CLEAR_LINE);

	// video hardware
	screen_device &screen(SCREEN(config, "screen"));
	screen.set_raw(28_MHz_XTAL / 4, 450, 4, 360, 266, 0, 240); // MOD 21/1 PROMs 204 and 209
	screen.set_screen_update(FUNC(pspikes_ms_state::screen_update));
	screen.set_palette(m_mod21);

	GFXDECODE(config, m_gfxdecode, m_mod21, gfx_pspikes_ms);

	GAELCO_MS_MOD21(config, m_mod21, 28_MHz_XTAL);
	m_mod21->set_screen(screen);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod21);
	m_mod51->set_position_correction(-4, 6); // see the TODO
	m_mod51->set_list(256, 0x400, true);
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(pspikes_ms_state::sprite_cb));

	GAELCO_MS_MOD4(config, m_mod4);
	m_mod4->set_timing(m_mod21);
	m_mod4->set_scroll_correction(2, 0); // see the TODO
	m_mod4->set_palette(m_mod21);
	m_mod4->set_color_base(0x200);
	m_mod4->set_tile_size(8);
	m_mod4->set_layout(TILEMAP_SCAN_ROWS, 64, 32);
	m_mod4->set_tile_callback(FUNC(pspikes_ms_state::tile_cb));

	// sound hardware
	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD1_ADPCM(config, m_mod1, 4'000'000); // unknown, no crystal on the board
	m_mod1->in_callback<0>().set_ioport("IN0");
	m_mod1->in_callback<1>().set_ioport("IN1");
	m_mod1->in_callback<2>().set_ioport("SW2");
	m_mod1->in_callback<3>().set_ioport("SW1");
	m_mod1->add_route(ALL_OUTPUTS, "mono", 1.0);
}


ROM_START( pspikesm )
	ROM_REGION( 0x100000, "maincpu", 0 ) // on MOD 6/1 board
	ROM_LOAD16_BYTE( "mod_6-1_ps_617.ic17", 0x00000, 0x20000, CRC(e963c91d) SHA1(f3e5e2243d1ae5c0cbc0fa55bec099a4048c2776) )
	ROM_LOAD16_BYTE( "mod_6-1_ps_608.ic8",  0x00001, 0x20000, CRC(a6ef3123) SHA1(b2e31a1f4182b324065d06feef96f63ebcfa9daf) )

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD 6/1 board, address decoder
	ROM_LOAD( "mod_6-1_649_gal16v8.ic7", 0x000, 0x117, CRC(694077a9) SHA1(e138070aa2c63ae2e103bf1451b7a1885b5fe3da) )

	ROM_REGION( 0x10000, "mod1", 0 ) // on MOD 1/4 board
	ROM_LOAD( "mod_1-4_ps_101.ic12",        0x00000, 0x10000, CRC(2f6f7f94) SHA1(49ba5b97807b9488ab485f67ca37795935b8bed0) )

	ROM_REGION( 0x20, "mod1:prom", 0 )
	ROM_LOAD( "mod_1-4_105_82s123n.ic20", 0x00, 0x20, CRC(14d72781) SHA1(372dc021d8aaf4aa6fd46e69a3d8f1c68113426f) )

	ROM_REGION( 0x80000, "mod4", ROMREGION_INVERT ) // on MOD 4/3 board
	ROM_LOAD32_BYTE( "mod_4-3_ps_401.ic17", 0x00003, 0x20000, CRC(a7e00b36) SHA1(2b5e85ec02e8893d7d730aad4d690883b1d236cc) )
	ROM_LOAD32_BYTE( "mod_4-3_ps_402.ic16", 0x00002, 0x20000, CRC(96a5c235) SHA1(dad4ef9069d3130f719a402737909bb48225b73c) )
	ROM_LOAD32_BYTE( "mod_4-3_ps_403.ic15", 0x00001, 0x20000, CRC(bfdc60f4) SHA1(2b1893fac2651ac82f5a05b8f891b20c928ced7e) )
	ROM_LOAD32_BYTE( "mod_4-3_ps_404.ic14", 0x00000, 0x20000, CRC(ea1c05a7) SHA1(adfdfeac80df287ffa6f469dc38ea94698817cf4) )

	ROM_REGION( 0x100000, "sprites", ROMREGION_INVERT ) // on MODULAR SYSTEM 2 MOD 5/1 board
	ROM_LOAD32_BYTE( "mod_5-1_ps_503.ic3",  0x00003, 0x10000, CRC(2200c459) SHA1(4d0c4eafc6f1d66675358b100805fe1a5d05562a) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_512.ic12", 0x00002, 0x10000, CRC(e4006f38) SHA1(dda067531b112e38bc6af351123f30eddb5f13d3) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_518.ic18", 0x00001, 0x10000, CRC(b02134af) SHA1(0fffdab8f93079babe36cc84c93aeb94c8b09dfb) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_524.ic24", 0x00000, 0x10000, CRC(7579d958) SHA1(904cc765f7e548029cecb400b7d223ad4feccabd) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_504.ic4",  0x40003, 0x10000, CRC(b79abc10) SHA1(dba32ba27b7e255ac2f6ca640295659eba095892) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_513.ic13", 0x40002, 0x10000, CRC(0679a0fc) SHA1(ce316d757569e5b29f8dcd7a1b5eaa05b0175344) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_519.ic19", 0x40001, 0x10000, CRC(8ce19996) SHA1(2a2952b0805d65a30ed08386787aacf7c1ac636a) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_525.ic25", 0x40000, 0x10000, CRC(db5cc36d) SHA1(a466df0d5a7de2cd09e10734d58d44e5f8f59c04) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_505.ic5",  0x80003, 0x10000, CRC(08d7e196) SHA1(95ea557aafddeee971364e9c6678bd2fba147b94) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_514.ic14", 0x80002, 0x10000, CRC(eef21bd7) SHA1(52421c47cd3687cc36dd74bd453ec093f044d3ea) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_520.ic20", 0x80001, 0x10000, CRC(12db2f4a) SHA1(9bd8c6eed080e131fc9b4cc6b6b179f27fc237ee) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_526.ic26", 0x80000, 0x10000, CRC(dd0ae8d8) SHA1(4107ca4c1f580a6d27a71a9f3af94e991f519b16) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_506.ic6",  0xc0003, 0x10000, CRC(df296e38) SHA1(cf190c2504c032359e327e18e1f23b3aa4905749) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_515.ic15", 0xc0002, 0x10000, CRC(363a582a) SHA1(3800af6cce8f7105a47d07a1d2ab60b148dad77c) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_521.ic21", 0xc0001, 0x10000, CRC(b652bb25) SHA1(87976d9ac16e2471e7b87b3509ad1ab34e0d9eaa) )
	ROM_LOAD32_BYTE( "mod_5-1_ps_527.ic27", 0xc0000, 0x10000, CRC(39d9b0a5) SHA1(1396a96fe662bf53a2e86d39518f00a3f9693918) )

	ROM_REGION( 0x200, "mod21", 0 ) // on MOD 21/1 board
	ROM_LOAD( "mod_21-1_p0204_82s129.ic4",  0x00000, 0x00100, CRC(74470450) SHA1(40b0e0991090733f8190ad7efcb500bd109c2a7e) )
	ROM_LOAD( "mod_21-1_209_82s129.ic12",   0x00100, 0x00100, CRC(204a7aee) SHA1(322164134aa65c37a9389024f921364a81d13e88) ) // same contents as 205, Legend of Hero Tonma's 209 differs

	ROM_REGION( 0x1000, "plds", ROMREGION_ERASEFF )
	ROM_LOAD( "mod_6-1_606_gal16v8.ic13",   0x00000, 0x00117, CRC(6fc7e412) SHA1(b9512d597bb9cec765b8caf26a51e7e4ed5d07b3) )
	ROM_LOAD( "mod_4-3_p0403_pal16r8.ic29", 0x00000, 0x00104, CRC(506156cc) SHA1(5560671fc2c9872ed28620491af5dc486909fc6e) )
	ROM_LOAD( "mod_51-1_503_gal16v8.ic46",  0x00000, 0x00117, CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) )
	ROM_LOAD( "mod_5-1_5149_gal16v8.ic9",   0x00000, 0x00117, CRC(86f8b803) SHA1(8dc5117344c95a81ec6f856e5063f521dc428f19) )
	ROM_LOAD( "mod_5-1_5249_gal16v8.ic8",   0x00000, 0x00117, CRC(fff0d91b) SHA1(e8e60087af4f4c1c53a63956c5ff8af917b1a293) )
ROM_END

} // anonymous namespace


GAME( 199?, pspikesm, pspikes, pspikesm, pspikesm, pspikes_ms_state, empty_init, ROT0, "bootleg (Gaelco / Ervisa)", "Power Spikes (Modular System)", MACHINE_IMPERFECT_GRAPHICS | MACHINE_IMPERFECT_SOUND | MACHINE_SUPPORTS_SAVE )
