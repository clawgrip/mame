// license:BSD-3-Clause
// copyright-holders:David Haywood
/*
    Euro League (Gaelco bootleg, Modular System)

    Modular System is a stack of boards in a cage, there are other games on this 'system'.
    For this game the cage contains 6 boards:

    MOD 9/2   - "SYSTEM 2" sound, I/O and video timing board: Z0840006PSC, 2 x YM2203C, 2 x Y3014B, OKI M5205
                with a 384 kHz resonator, 20 MHz and 16 MHz XTALs, 3 x 6116 RAM, three GALs (9138, 9238 and
                9338), two 8 DIP switches banks and optocouplers for the inputs.
    CPU board - With the COMP 3Z-1 sub board on top: 2 x Z0840008PSC, 4 ROMs, 2 x 6264 RAM, 16 MHz XTAL
                and two GALs (3138 and 3238). The board under it has another 6264.
    MOD 4/3   - Tilemap board for the text: logic + 4 ROMs, GAL 403, long thin sub-board C0473.
    MOD 4/3   - Tilemap board for the foreground: logic + 4 ROMs, PAL P0403, long thin sub-board C0474.
    MOD 4/3   - Tilemap board for the background: logic + 4 ROMs, PAL P0403, long thin sub-board C0475.
    MOD 51/1  - Sprite board: logic, PROM P0502, PAL P0503 and the 8 ROMs on a REF 1M sub-board.

    PCB pics, DIP switches and more info: https://www.recreativas.org/modular-system-euro-league-4219-gaelco-sa

    The programs are those of the Euro League hack of World Cup '90 in wc90b.cpp with the hardware
    accesses moved. The first CPU writes the tile maps of the original game straight to the MOD 4
    boards, and their scroll in bytes it keeps out of the tile maps: the last four code bytes of the
    foreground (0xaffc) and text (0xeffc) maps, and 0xdf00-0xdf03 on the background board. The second
    CPU builds the MOD 51 sprite list, with colours 0-7 that the sprites take from palettes 8-15, and
    writes the palette in the format of the original game.

    There is no MOD 21/1 board: the MOD 9/2 board generates the video timing and has the palette RAM.

    Both GALs of the COMP 3Z-1 board select the MOD 9/2 board at 0xfd00-0xfdff, so the second CPU's
    write to 0xfd0c acknowledges its interrupt as the first CPU's does: the interrupt goes to both
    CPUs.

    Gaelco requested the registry of the "Euro League" trademark on 1990, and it was a Gaelco
    protected trademark (in Spain) until 1999 (they paid a 5-year renew in 1994):
    https://www.patentes-y-marcas.com/marca/euro-league-m1546246

    TODO:
    - the scroll correction of the MOD 4 boards, fitted: the position model of the MOD 4 device puts the
      layers 2 pixels left (see the TODO of gaelco_ms_video.cpp for the horizontal sync)
*/

#include "emu.h"

#include "../gaelco/gaelco_ms_comp3z1.h"
#include "../gaelco/gaelco_ms_mod4.h"
#include "../gaelco/gaelco_ms_mod51.h"
#include "../gaelco/gaelco_ms_mod9.h"

#include "screen.h"
#include "speaker.h"


namespace {

class euroleag_ms_state : public driver_device
{
public:
	euroleag_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_comp3z1(*this, "comp3z1"),
		m_mod4(*this, { "mod4_tx", "mod4_fg", "mod4_bg" }),
		m_mod51(*this, "mod51"),
		m_mod9(*this, "mod9")
	{ }

	void euroleagm(machine_config &config) ATTR_COLD;

private:
	enum : u8 { MOD4_TX, MOD4_FG, MOD4_BG };

	required_device<gaelco_ms_comp3z1_device> m_comp3z1;
	required_device_array<gaelco_ms_mod4_device, 3> m_mod4;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod9_ym2203_device> m_mod9;

	void comp3z1_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;

	void tile_cb(u16 data, u32 &code, u32 &color, u8 &flags);
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	u32 sprite_priority(u8 attr, u8 color);
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
};


void euroleag_ms_state::tile_cb(u16 data, u32 &code, u32 &color, u8 &flags)
{
	// tile code bit 10 in attribute bit 3, as in the original game, and attribute bit 2 unused
	code = (data & 0x03ff) | (BIT(data, 11) << 10);
}

void euroleag_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-11 in attribute bits 0-3, X bit 8 in bit 5, flip X in bit 6 and flip Y in bit 7; the program writes
	// colours 0-7 and the sprites take palettes 8-15
	code |= (attr & 0x0f) << 8;
	palette = 8 | (color & 0x07);
	flipx = BIT(attr, 6);
	flipy = BIT(attr, 7);
	x8 = BIT(attr, 5);
}

u32 euroleag_ms_state::sprite_priority(u8 attr, u8 color)
{
	// attribute bit 4 puts the sprite behind the foreground and the text
	return BIT(attr, 4) ? GFX_PMASK_1 : 0;
}

u32 euroleag_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	screen.priority().fill(0, cliprect);
	m_mod4[MOD4_BG]->draw(screen, bitmap, cliprect, TILEMAP_DRAW_OPAQUE);
	m_mod4[MOD4_FG]->draw(screen, bitmap, cliprect, 0, 1);
	m_mod4[MOD4_TX]->draw(screen, bitmap, cliprect, 0, 1);
	m_mod51->draw(bitmap, cliprect, screen.priority());

	return 0;
}


void euroleag_ms_state::comp3z1_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	switch (select)
	{
	case 0xb: // MOD 4 boards for the text and the foreground, with the scroll registers at the end of the RAM
	case 0xc:
	{
		gaelco_ms_mod4_device &board = *m_mod4[(select == 0xb) ? MOD4_TX : MOD4_FG];
		space.install_readwrite_handler(start, end,
				read8sm_delegate(board, FUNC(gaelco_ms_mod4_device::vram8_r)), write8sm_delegate(board, FUNC(gaelco_ms_mod4_device::vram8_w)));
		space.install_write_handler(end - 3, end, write8sm_delegate(board, FUNC(gaelco_ms_mod4_device::scroll8_w)));
		break;
	}

	case 0xd: // MOD 4 board for the background, with a code for each half of the RAM
		space.install_readwrite_handler(start, end,
				read8sm_delegate(*m_mod4[MOD4_BG], FUNC(gaelco_ms_mod4_device::vram8_r)), write8sm_delegate(*m_mod4[MOD4_BG], FUNC(gaelco_ms_mod4_device::vram8_w)));
		break;

	case 0xe:
		space.install_readwrite_handler(start, end,
				read8sm_delegate(*this, [this] (offs_t offset) -> u8 { return m_mod4[MOD4_BG]->vram8_r(0x1000 + offset); }, "bg_upper_r"),
				write8sm_delegate(*this, [this] (offs_t offset, u8 data) { m_mod4[MOD4_BG]->vram8_w(0x1000 + offset, data); }, "bg_upper_w"));
		space.install_write_handler(start + 0xf00, start + 0xf03, write8sm_delegate(*m_mod4[MOD4_BG], FUNC(gaelco_ms_mod4_device::scroll8_w)));
		break;
	}
}


static INPUT_PORTS_START( euroleagm )
	PORT_INCLUDE( gaelco_ms_mod9 )

	// on the MOD 9/2 board, locations from the DIP switch sheet of the cage
	PORT_START("DSW1")
	PORT_DIPNAME( 0x0f, 0x0f, DEF_STR( Coinage ) )      PORT_DIPLOCATION("SW1:1,2,3,4")
	PORT_DIPSETTING(    0x00, DEF_STR( 10C_1C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 9C_1C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 8C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 7C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 6C_1C ) )
	PORT_DIPSETTING(    0x0a, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x06, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x0e, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x09, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x0f, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(    0x07, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x0b, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x0d, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x05, DEF_STR( 1C_6C ) )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Difficulty ) )   PORT_DIPLOCATION("SW1:5,6")
	PORT_DIPSETTING(    0x30, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x10, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hardest ) )
	PORT_DIPNAME( 0x40, 0x40, "Countdown Speed" )       PORT_DIPLOCATION("SW1:7")
	PORT_DIPSETTING(    0x40, DEF_STR( Normal ) )       // 60/60
	PORT_DIPSETTING(    0x00, "Fast" )                  // 56/60
	PORT_DIPNAME( 0x80, 0x80, DEF_STR( Demo_Sounds ) )  PORT_DIPLOCATION("SW1:8")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x80, DEF_STR( On ) )

	PORT_START("DSW2")
	PORT_DIPNAME( 0x03, 0x03, "1 Player Game Time" )    PORT_DIPLOCATION("SW2:1,2")
	PORT_DIPSETTING(    0x01, "1:00" )
	PORT_DIPSETTING(    0x02, "1:30" )
	PORT_DIPSETTING(    0x03, "2:00" )
	PORT_DIPSETTING(    0x00, "2:30" )
	PORT_DIPNAME( 0x1c, 0x1c, "2 Player Game Time" )    PORT_DIPLOCATION("SW2:3,4,5")
	PORT_DIPSETTING(    0x0c, "1:00" )
	PORT_DIPSETTING(    0x14, "1:30" )
	PORT_DIPSETTING(    0x04, "2:00" )
	PORT_DIPSETTING(    0x18, "2:30" )
	PORT_DIPSETTING(    0x1c, "3:00" )
	PORT_DIPSETTING(    0x08, "3:30" )
	PORT_DIPSETTING(    0x10, "4:00" )
	PORT_DIPSETTING(    0x00, "5:00" )
	// "don't change" on the sheet
	PORT_DIPUNKNOWN_DIPLOC( 0x20, 0x20, "SW2:6" )
	PORT_DIPUNKNOWN_DIPLOC( 0x40, 0x40, "SW2:7" )
	PORT_DIPUNKNOWN_DIPLOC( 0x80, 0x00, "SW2:8" )
INPUT_PORTS_END


void euroleag_ms_state::euroleagm(machine_config &config)
{
	GAELCO_MS_COMP3Z1(config, m_comp3z1, 16_MHz_XTAL);
	m_comp3z1->set_palette_board(m_mod9);
	m_comp3z1->set_sprite_board(m_mod51);
	m_comp3z1->set_sound_board(m_mod9);
	m_comp3z1->set_install_callback(FUNC(euroleag_ms_state::comp3z1_install));

	screen_device &screen(SCREEN(config, "screen"));
	screen.set_raw(20_MHz_XTAL / 4, 320, 0, 256, 264, 16, 240);
	screen.set_screen_update(FUNC(euroleag_ms_state::screen_update));
	screen.set_palette(m_mod9);

	GAELCO_MS_MOD4(config, m_mod4[MOD4_TX]);
	m_mod4[MOD4_TX]->set_video_board(m_mod9);
	m_mod4[MOD4_TX]->set_palette_line(0);
	m_mod4[MOD4_TX]->set_scroll_correction(-2, 0); // see the TODO
	m_mod4[MOD4_TX]->set_tile_size(8);
	m_mod4[MOD4_TX]->set_byte_line(11, 0);
	m_mod4[MOD4_TX]->set_layout(TILEMAP_SCAN_ROWS, 64, 32);

	GAELCO_MS_MOD4(config, m_mod4[MOD4_FG]);
	m_mod4[MOD4_FG]->set_video_board(m_mod9);
	m_mod4[MOD4_FG]->set_palette_line(1);
	m_mod4[MOD4_FG]->set_scroll_correction(-2, 0);
	m_mod4[MOD4_FG]->set_byte_line(11, 0);
	m_mod4[MOD4_FG]->set_layout(TILEMAP_SCAN_ROWS, 64, 32);
	m_mod4[MOD4_FG]->set_tile_callback(FUNC(euroleag_ms_state::tile_cb));

	GAELCO_MS_MOD4(config, m_mod4[MOD4_BG]);
	m_mod4[MOD4_BG]->set_video_board(m_mod9);
	m_mod4[MOD4_BG]->set_scroll_correction(-2, 0);
	m_mod4[MOD4_BG]->set_byte_line(11, 0);
	m_mod4[MOD4_BG]->set_layout(TILEMAP_SCAN_ROWS, 64, 32);
	m_mod4[MOD4_BG]->set_tile_callback(FUNC(euroleag_ms_state::tile_cb));

	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD9_YM2203(config, m_mod9, 20_MHz_XTAL);
	m_mod9->set_screen(screen);
	m_mod9->irq_callback().set(m_comp3z1, FUNC(gaelco_ms_comp3z1_device::irq_w));
	m_mod9->in_callback<0>().set_ioport("IN0");
	m_mod9->in_callback<1>().set_ioport("IN1");
	m_mod9->in_callback<2>().set_ioport("DSW1");
	m_mod9->in_callback<3>().set_ioport("DSW2");
	m_mod9->add_route(ALL_OUTPUTS, "mono", 1.0);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_video_board(m_mod9);
	m_mod51->set_palette_line(2);
	m_mod51->set_sprite_callback(FUNC(euroleag_ms_state::sprite_cb));
	m_mod51->set_priority_callback(FUNC(euroleag_ms_state::sprite_priority));
}


ROM_START( euroleagm )
	ROM_REGION( 0x40000, "comp3z1", 0 ) // on the COMP 3Z-1 sub board
	ROM_LOAD( "3z-1_fu301.ic17", 0x00000, 0x10000, CRC(74acc161) SHA1(d8660dd6d05164df4a66125c68627e955b35bef3) ) // 7000-ffff empty
	ROM_LOAD( "3z-1_fu302.ic15", 0x10000, 0x10000, CRC(f54ff17a) SHA1(a19850fc28a5a0da20795a5cc6b56d9c16554bce) )
	ROM_LOAD( "3z-1_fu303.ic19", 0x20000, 0x10000, CRC(348195fa) SHA1(41c59e38ec4ba4f3c2185dd32dbf4ea0318ab375) ) // c000-dfff and f000-ffff empty
	ROM_LOAD( "3z-1_fu304.ic16", 0x30000, 0x10000, CRC(9e421c4b) SHA1(e23a1f1d5d1e960696f45df653869712eb889839) )

	ROM_REGION( 0x117, "comp3z1:gal0", 0 )
	ROM_LOAD( "3z-1_3138_gal16v8.ic22", 0x000, 0x117, CRC(909dab7b) SHA1(e9f4bb239fa7843743e85e236ae0c744784a3b3f) )

	ROM_REGION( 0x117, "comp3z1:gal1", 0 )
	ROM_LOAD( "3z-1_3238_gal16v8.ic24", 0x000, 0x117, CRC(e9e538d9) SHA1(9ea73a903a06111843fe64ae55cb29ee88803334) )

	ROM_REGION( 0x10000, "mod9", 0 ) // on the MOD 9/2 board, sound program and samples
	ROM_LOAD( "system2_fu101.ic6", 0x00000, 0x10000, CRC(712566ca) SHA1(9e46f9d449ff549b7a6d82283d8f903189b058e7) )

	ROM_REGION( 0x20000, "mod4_tx", ROMREGION_INVERT ) // on the MOD 4/3 board with sub-board C0473
	ROM_LOAD32_BYTE( "r1_fu401.ic17",  0x00003, 0x08000, CRC(b93201e0) SHA1(edc8dbab15d901aab678244811d8e08d4cb974f2) ) // 1ST AND 2ND HALF IDENTICAL
	ROM_LOAD32_BYTE( "r1_fu402.ic16",  0x00002, 0x08000, CRC(da7f3ce3) SHA1(80ae95208a807e3866560ad5f192951d33f1da34) ) // 1ST AND 2ND HALF IDENTICAL
	ROM_LOAD32_BYTE( "r1_fu403.ic15",  0x00001, 0x08000, CRC(f1effd53) SHA1(0299678e1716a92cd6ecc67d28dd95422f84d15d) ) // 1ST AND 2ND HALF IDENTICAL
	ROM_LOAD32_BYTE( "r1_fu404.ic14",  0x00000, 0x08000, CRC(1659529a) SHA1(ad7a2bab43922871ce7081d46efdeefa9db5e45f) ) // 1ST AND 2ND HALF IDENTICAL

	ROM_REGION( 0x40000, "mod4_fg", ROMREGION_INVERT ) // on the MOD 4/3 board with sub-board C0474
	ROM_LOAD32_BYTE( "r2_fu4a01.ic17", 0x00003, 0x10000, CRC(1bcdd99d) SHA1(e37a8308eff79b04ce3da75fec2fffe4021c70d3) )
	ROM_LOAD32_BYTE( "r2_fu4a02.ic16", 0x00002, 0x10000, CRC(e625de0c) SHA1(ca5a00ea27a5107d2957a1637b260d5aa1ff5563) )
	ROM_LOAD32_BYTE( "r2_fu4a03.ic15", 0x00001, 0x10000, CRC(995df90d) SHA1(121874c807001bf65a9cec90dd30212f1889a398) )
	ROM_LOAD32_BYTE( "r2_fu4a04.ic14", 0x00000, 0x10000, CRC(44031f34) SHA1(0b417c6cc1ed029394bcdce80e81262d776105b7) )

	ROM_REGION( 0x40000, "mod4_bg", ROMREGION_INVERT ) // on the MOD 4/3 board with sub-board C0475
	ROM_LOAD32_BYTE( "r3_fu4b01.ic17", 0x00003, 0x10000, CRC(adc7feda) SHA1(ff82e973599f13c76ecaf3c027a2967468cd9e72) )
	ROM_LOAD32_BYTE( "r3_fu4b02.ic16", 0x00002, 0x10000, CRC(1e5c0fda) SHA1(74163098810ff079467bad77796898426acbfac5) )
	ROM_LOAD32_BYTE( "r3_fu4b03.ic15", 0x00001, 0x10000, CRC(cc9dab0b) SHA1(7e5735e57b45de1b344455fa5a047ae17933de27) )
	ROM_LOAD32_BYTE( "r3_fu4b04.ic14", 0x00000, 0x10000, CRC(d54704d2) SHA1(7d4ec0120c3516a88abbe687e8916b44bffb7bcd) )

	ROM_REGION( 0x80000, "mod51", ROMREGION_INVERT ) // on the REF 1M sub-board of the MOD 51/1 board
	ROM_LOAD32_BYTE( "r4_fu501.bin",   0x00003, 0x10000, CRC(d5a60096) SHA1(a8e351a4b020b4fc2b2cb7d3f0fdfb43fc44d7d9) )
	ROM_LOAD32_BYTE( "r4_fu502.bin",   0x00002, 0x10000, CRC(26371c18) SHA1(0887041d86dc9f19dad264ae27dc56fb89ac3265) )
	ROM_LOAD32_BYTE( "r4_fu503.bin",   0x00001, 0x10000, CRC(0da825f9) SHA1(cfba0c85fc767726c1d63f87468335d1c2f1eed8) )
	ROM_LOAD32_BYTE( "r4_fu504.bin",   0x00000, 0x10000, CRC(516b6c09) SHA1(9d02514dece864b087f67886009ce54bd51b5575) )
	ROM_LOAD32_BYTE( "r4_fu5a01.bin",  0x40003, 0x10000, CRC(36bbf467) SHA1(627b5847ffb098c92edfd58c25391799f3b209e0) )
	ROM_LOAD32_BYTE( "r4_fu5a02.bin",  0x40002, 0x10000, CRC(75aa9b86) SHA1(0c221bd2e8a5472bb0e515f27fb72b0c8e8c0ca4) )
	ROM_LOAD32_BYTE( "r4_fu5a03.bin",  0x40001, 0x10000, CRC(228429d8) SHA1(3b2dbea53807929c24d593c469a83172f7747f66) )
	ROM_LOAD32_BYTE( "r4_fu5a04.bin",  0x40000, 0x10000, CRC(f36390a9) SHA1(e5ea36e91b3ced068281524ee79d0432f489715c) )

	ROM_REGION( 0x157, "mod9:timing", 0 ) // on the MOD 9/2 board
	ROM_LOAD( "system2_9238_gal20v8.ic18", 0x000, 0x157, CRC(dd571a59) SHA1(ef2c7b33922dd79513a4fbe6f04a2f2c2c795ada) )

	ROM_REGION( 0x117, "mod9:encoder", 0 )
	ROM_LOAD( "system2_9138_gal16v8.ic42", 0x000, 0x117, CRC(bd9ad8c3) SHA1(50e00b0cf7d075f9daed0338bc336a74caa3b66b) )

	ROM_REGION( 0x117, "plds", ROMREGION_ERASEFF )
	ROM_LOAD( "r2_p0403_pal16r8a.ic29",    0x000, 0x104, BAD_DUMP CRC(16379b0d) SHA1(5379560b0ec7c67cbe131a581a347b86395f34ac) ) // not dumped, assumed to be the same as Double Dragon's
	ROM_LOAD( "r3_p0403_pal16r8a.ic29",    0x000, 0x104, BAD_DUMP CRC(16379b0d) SHA1(5379560b0ec7c67cbe131a581a347b86395f34ac) ) // not dumped, assumed to be the same as Double Dragon's
	ROM_LOAD( "r1_403_gal16v8.ic29",       0x000, 0x117, CRC(c136de93) SHA1(116f6d3b456d20621ab07a005c1421f57569915c) )
ROM_END

} // anonymous namespace


GAME( 1989, euroleagm, twcup90, euroleagm, euroleagm, euroleag_ms_state, empty_init, ROT0, "bootleg (Gaelco / Ervisa)", "Euro League (Gaelco bootleg, Modular System)", MACHINE_IMPERFECT_SOUND | MACHINE_SUPPORTS_SAVE )
