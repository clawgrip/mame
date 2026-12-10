// license:BSD-3-Clause
// copyright-holders:David Haywood, Nicola Salmoria

/*
    New Quiz (Gals Panic bootleg on Modular System)

    PCB stack was marked as 'New Quiz'

    this is a clone of the expro02.cpp version of Gals Panic

    the hardware changes make it messy enough to have its own driver tho

    The Modular System cage contains 6! main boards for this game.

    MOD-6M - 68k board (CPU + 6 ROMs + RAM)
    COMP MOD-A - RAM board for Framebuffer gfx, 24Mhz XTAL
    MOD1/5 - Sound board (Z80, 2xYM2203C) (various wire mods and small sub-boards) Dipswitches also on here  (same/similar to the Euro League Modular board?)
    MOD51/3 - Sprite board (ROM sockets used for plug in board below)
    COMP AEREO MOD/5-1 (MODULAR SYSTEM 2) - Sprite ROM board, plugs into above, 24 sprite ROMs
    MOD 4/3 - Tilemap board, has logic + 4 tilemap ROMs, long thin sub-board (CAR-0484/1 SOLD) with no chips, just routing along one edge


    -- does the sound board have a MSM5205 or not?

    TODO:
    - the scroll corrections of the MOD 4 board, fitted, and why the Y scroll the program writes is
      subtracted: the original game adds it, but only subtracting it fits both the title logo and the
      webs in the game with one offset
*/


#include "emu.h"

#include "../gaelco/gaelco_ms_mod1.h"
#include "../gaelco/gaelco_ms_mod4.h"
#include "../gaelco/gaelco_ms_mod51.h"
#include "../gaelco/gaelco_ms_mod61.h"
#include "../gaelco/gaelco_ms_moda.h"

#include "cpu/m68000/m68000.h"

#include "emupal.h"
#include "screen.h"
#include "speaker.h"


namespace {

class galspanic_ms_state : public driver_device
{
public:
	galspanic_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_mod1(*this, "mod1"),
		m_mod4(*this, "mod4"),
		m_mod51(*this, "mod51"),
		m_mod6(*this, "mod6"),
		m_moda(*this, "moda"),
		m_palette(*this, "palette"),
		m_screen(*this, "screen"),
		m_paletteram(*this, "palette", 0x1000, ENDIANNESS_BIG),
		m_spriteram(*this, "spriteram", 0x800, ENDIANNESS_BIG),
		m_fg_ind8_pixram(*this, "fg_ind8ram", 0x20000, ENDIANNESS_BIG),
		m_bg_rgb555_pixram(*this, "bg_rgb555ram", 0x20000, ENDIANNESS_BIG),
		m_scrollram(*this, "scrollram", 0x800, ENDIANNESS_BIG),
		m_gfxdecode(*this, "gfxdecode")
	{ }

	void newquiz(machine_config &config);

private:
	required_device<cpu_device> m_maincpu;
	required_device<gaelco_ms_mod1_adpcm_device> m_mod1;
	required_device<gaelco_ms_mod4_device> m_mod4;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;
	required_device<gaelco_ms_moda_device> m_moda;
	required_device<palette_device> m_palette;
	required_device<screen_device> m_screen;

	memory_share_creator<u16> m_paletteram;
	memory_share_creator<u16> m_spriteram;
	memory_share_creator<u16> m_fg_ind8_pixram;
	memory_share_creator<u16> m_bg_rgb555_pixram;
	memory_share_creator<u16> m_scrollram;
	required_device<gfxdecode_device> m_gfxdecode;

	virtual void machine_start() override ATTR_COLD;
	void galspanic_ms_palette(palette_device &palette) const;

	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);

	uint32_t screen_update_backgrounds(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	uint32_t screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void newquiz_map(address_map &map) ATTR_COLD;
	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
};


// accesses of the original program to its hardware, which nothing answers here
void galspanic_ms_state::newquiz_map(address_map &map)
{
	map(0x581000, 0x581fff).noprw();
	map(0x585000, 0x587fff).noprw();
	map(0x680000, 0x68001f).noprw(); // view2 tilemap registers on the original
	map(0x780000, 0x78001f).noprw();
	map(0x900000, 0x900001).nopw();
	map(0xa00000, 0xa00001).nopw();
	map(0xe00012, 0xe00013).nopw();
}

void galspanic_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	switch (select)
	{
	case 0x8: // palette
		space.install_rom(start, start + 0xfff, m_paletteram.target());
		space.install_write_handler(start, start + 0xfff, write16s_delegate(*m_palette, FUNC(palette_device::write16)));
		break;

	case 0x9: // MOD 51 sprite list
		space.install_ram(start, start + 0x7ff, m_spriteram.target());
		break;

	case 0xa: // COMP MOD-A frame buffers, the decoder gives them A12 and A13
	case 0xc:
		space.install_ram(start, end, &m_fg_ind8_pixram[((BIT(select, 2) << 16) | (start & 0xcfff) | (lines << 12)) >> 1]);
		break;

	case 0xd:
	case 0xe:
		space.install_ram(start, end, &m_bg_rgb555_pixram[((BIT(select, 1) << 16) | (start & 0xcfff) | (lines << 12)) >> 1]);
		break;

	case 0xb: // MOD 4 board
		space.install_readwrite_handler(start, start + 0x7ff,
				read16sm_delegate(*m_mod4, FUNC(gaelco_ms_mod4_device::vram_r)), write16s_delegate(*m_mod4, FUNC(gaelco_ms_mod4_device::vram_w)));
		space.install_ram(start + 0x800, start + 0xfff, m_scrollram.target());
		break;

	case 0xf: // MOD 1, A1-A3
		space.install_readwrite_handler(start, end, 0x00000f, 0, 0,
				read16sm_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_r)), write16s_delegate(*m_mod1, FUNC(gaelco_ms_mod1_device_base::host16_w)));
		break;
	}
}


void galspanic_ms_state::machine_start()
{
}


void galspanic_ms_state::galspanic_ms_palette(palette_device &palette) const
{
	// first 2048 colors are dynamic

	// initialize 555 RGB lookup
	for (int i = 0; i < 32768; i++)
		palette.set_pen_color(2048 + i, pal5bit(i >> 5), pal5bit(i >> 10), pal5bit(i >> 0));
}

void galspanic_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-13 in attribute bits 0-5, flip Y in colour byte bit 6 and X bit 8 in bit 7
	code |= (attr & 0x3f) << 8;
	flipy = BIT(color, 6);
	x8 = BIT(color, 7);
}

uint32_t galspanic_ms_state::screen_update_backgrounds(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	int count;

	count = 0;
	for (int y = 0; y < 256; y++)
	{
		uint16_t *const dest = &bitmap.pix(y);
		for (int x = 0; x < 256; x++)
		{
			uint16_t dat = (m_bg_rgb555_pixram[count] & 0xfffe)>>1;
			dat += 2048;
			dest[(x-1)&0xff] = dat;
			count++;
		}
	}

	count = 0;
	for (int y = 0; y < 256; y++)
	{
		uint16_t *const dest = &bitmap.pix(y);
		for (int x = 0; x < 256; x++)
		{
			uint16_t const dat = m_fg_ind8_pixram[count] & 0x7ff;
			if (!(m_paletteram[dat] & 0x0001))
				dest[x] = dat;

			count++;
		}
	}

	screen.priority().fill(0, cliprect);

	return 0;
}

uint32_t galspanic_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	screen_update_backgrounds(screen, bitmap, cliprect);

	m_mod4->set_scrollx(m_scrollram[0x400 / 2]);
	m_mod4->set_scrolly(-m_scrollram[0x402 / 2]);

	m_mod4->draw(screen, bitmap, cliprect);

	m_mod51->draw(bitmap, cliprect, *m_gfxdecode->gfx(0));

	return 0;
}



static INPUT_PORTS_START( newquiz ) // the program reads the DIP switches like galsnew
	PORT_INCLUDE( gaelco_ms_mod1 )

	PORT_START("SW1") // MOD 1 YM2203 #2 port B, the sound program sets bits 0-3
	PORT_DIPUNUSED_DIPLOC( 0x01, 0x01, "SW1:8" )
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x02, "SW1:7" ) // flip screen on galsnew
	PORT_DIPUNUSED_DIPLOC( 0x04, 0x04, "SW1:6" ) // service mode on galsnew
	PORT_DIPUNUSED_DIPLOC( 0x08, 0x08, "SW1:5" ) // coin A on galsnew, with SW1:4,3
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:4,3")
	PORT_DIPSETTING(    0x20, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 1C_6C ) )
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:2,1")
	PORT_DIPSETTING(    0x80, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0xc0, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x40, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 1C_6C ) )

	PORT_START("SW2") // MOD 1 YM2203 #2 port A
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:8,7")
	PORT_DIPSETTING(    0x02, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x03, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x01, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hardest ) )
	PORT_DIPUNKNOWN_DIPLOC( 0x04, 0x04, "SW2:6" )
	PORT_DIPUNKNOWN_DIPLOC( 0x08, 0x08, "SW2:5" )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW2:4,3")
	PORT_DIPSETTING(    0x10, "2" )
	PORT_DIPSETTING(    0x30, "3" )
	PORT_DIPSETTING(    0x20, "4" )
	PORT_DIPSETTING(    0x00, "5" )
	PORT_DIPNAME( 0x40, 0x40, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:2")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x40, DEF_STR( On ) )
	PORT_DIPNAME( 0x80, 0x80, "Show Ending Picture" ) PORT_DIPLOCATION("SW2:1")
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

static GFXDECODE_START( gfx_galspanic_ms )
	GFXDECODE_ENTRY( "kan_spr", 0, tiles16x16x4_layout, 0x100, 16 )
GFXDECODE_END




void galspanic_ms_state::newquiz(machine_config &config)
{
	/* basic machine hardware */
	M68000(config, m_maincpu, 12_MHz_XTAL);
	m_maincpu->set_addrmap(AS_PROGRAM, &galspanic_ms_state::newquiz_map);
	m_maincpu->set_vblank_int("screen", FUNC(galspanic_ms_state::irq6_line_assert)); // changed from original

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_eproms(5, 0x000000, 0x100000);
	m_mod6->set_eproms(6, 0x100000, 0x080000);
	m_mod6->set_eproms(4, 0x180000, 0x080000);
	m_mod6->set_install_callback(FUNC(galspanic_ms_state::mod6_install));
	m_mod6->irq_ack().set_inputline(m_maincpu, 6, CLEAR_LINE);

	// video hardware
	SCREEN(config, m_screen);
	m_screen->set_raw(24_MHz_XTAL / 4, 385, 0, 256, 264, 0, 240);
	m_screen->set_screen_update(FUNC(galspanic_ms_state::screen_update));
	m_screen->set_palette(m_palette);

	PALETTE(config, m_palette, FUNC(galspanic_ms_state::galspanic_ms_palette)).set_format(palette_device::GRBx_555, 2048 + 32768);

	GFXDECODE(config, m_gfxdecode, "palette", gfx_galspanic_ms);

	GAELCO_MS_MODA(config, m_moda, 24_MHz_XTAL);
	m_moda->set_screen(m_screen);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_moda);
	m_mod51->set_list(256, 0x400, true);
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(galspanic_ms_state::sprite_cb));

	GAELCO_MS_MOD4(config, m_mod4);
	m_mod4->set_timing(m_moda);
	m_mod4->set_scroll_correction(-4, 47); // see the TODO
	m_mod4->set_palette(m_palette);
	m_mod4->set_color_base(0x400);
	m_mod4->set_layout(TILEMAP_SCAN_ROWS, 32, 16, 2);
	m_mod4->set_transparent_pen(15);

	// sound hardware
	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD1_ADPCM(config, m_mod1, 4'000'000); // unknown, no crystal on the board
	m_mod1->set_ym_clock(1'250'000); // unknown
	m_mod1->set_adpcm_prescaler(msm5205_device::S96_4B); // the samples are the original game's resampled to 4 kHz
	m_mod1->in_callback<0>().set_ioport("IN0");
	m_mod1->in_callback<1>().set_ioport("IN1");
	m_mod1->in_callback<2>().set_ioport("SW2");
	m_mod1->in_callback<3>().set_ioport("SW1");
	m_mod1->add_route(ALL_OUTPUTS, "mono", 1.0);
}


ROM_START( galpanicm )
	ROM_REGION( 0x200000, "maincpu", 0 ) // on MOD-6M board
	// one ROM is 4x the size of the other, the decoder gives them 1 MB but the program only uses the first 256 KB
	ROM_LOAD16_BYTE( "cpu_ic17.bin",  0x000000, 0x80000, CRC(c65104e1) SHA1(189dde2a34b949bd1763d8ee0d74c86fead549b9) ) // AM27C040
	ROM_LOAD16_BYTE( "cpu_ic8.bin",   0x000001, 0x20000, CRC(e2e201e5) SHA1(2a8257f66139178af951d701fd263144aacf2808) ) // AM27C010
	// data at 0xb00000 (there is less girl data here than on the original Gals Panic sets, but no more spaces on this PCB and the ROM sizes are correct)
	ROM_LOAD16_BYTE( "cpu_ic20.bin", 0x100000, 0x40000, CRC(8dc5595e) SHA1(408022c6f81fc5ab0c53647a8a16d909227c43a6) ) // AM27C020
	ROM_LOAD16_BYTE( "cpu_ic11.bin", 0x100001, 0x40000, CRC(10967497) SHA1(65d1e5554f47a3f7a88fa1354035dff640faac2f) ) // AM27C020
	ROM_LOAD16_BYTE( "cpu_ic26.bin", 0x180000, 0x40000, CRC(c7e2135b) SHA1(8cf0c21c9b64e48da458bc29cfb15e1a5189c551) ) //  D27C020
	ROM_LOAD16_BYTE( "cpu_ic25.bin", 0x180001, 0x40000, CRC(406c2e3e) SHA1(ae229f01bdf0dea72a89c63b60f513a338fd8061) ) // AM27C020

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD-6M board, address decoder
	ROM_LOAD( "cpu_647_gal16v8.ic7", 0x000, 0x117, CRC(f71d744b) SHA1(c44db82e424d0e36144dfc408e8a7e3d43fc8245) )

	ROM_REGION( 0x10000, "mod1", 0 ) // Z80 code
	ROM_LOAD( "snd_1.ic12", 0x000000, 0x10000, CRC(409e9233) SHA1(f13de7ddc00857c889250621ebccdae1b494cfd0) ) // TMS27C512

	ROM_REGION( 0x20, "mod1:prom", 0 )
	ROM_LOAD( "snd_p0115_74s288.ic20", 0x00, 0x20, CRC(50bba48d) SHA1(0d677a67d3c3faca49ea3fe372d2df6802daefb0) )

	ROM_REGION( 0x200000, "kan_spr", ROMREGION_ERASEFF | ROMREGION_INVERT ) // sprites (seems to be the same as Gals Panic but alt ROM arrangement / decoding)
	ROM_LOAD32_BYTE( "5_gp_501.ic1",         0x000003, 0x010000, CRC(55ce19e8) SHA1(6aee3a43c731f017427b9316a6d2a536d7d44d35) ) // all TMS27C512
	ROM_LOAD32_BYTE( "5_gp_510.ic10",        0x000002, 0x010000, CRC(95cfabc0) SHA1(36708945b4a7c153e67c5f8d8a8a71e7b6cb0ca3) )
	ROM_LOAD32_BYTE( "5_gp_516.ic16",        0x000001, 0x010000, CRC(93c82aa3) SHA1(70d9beda4e2a93f89d2f0589c9fdbdb2ba4c7d7a) )
	ROM_LOAD32_BYTE( "5_gp_522.ic22",        0x000000, 0x010000, CRC(4d6b6890) SHA1(c4971eca6c738898d0f2be91bcd5a6b540075cfe) )

	ROM_LOAD32_BYTE( "5_gp_502.ic2",         0x040003, 0x010000, CRC(6948efa4) SHA1(f99681505f25bc2dd0a300af7f3deacd4bc430e2) )
	ROM_LOAD32_BYTE( "5_gp_511.ic11",        0x040002, 0x010000, CRC(67d42a09) SHA1(b15974cd515bf0b2da0f1f5cd2c2d8224b153357) )
	ROM_LOAD32_BYTE( "5_gp_517.ic17",        0x040001, 0x010000, CRC(c55177cd) SHA1(70eb291c206b2ef65967d6d12bfc88458f3c4215) )
	ROM_LOAD32_BYTE( "5_gp_523.ic23",        0x040000, 0x010000, CRC(8d2ae394) SHA1(054ebaef5af7cb4c1cf8f5658ef877544e25bdef) )

	ROM_LOAD32_BYTE( "5_gp_503.ic3",         0x080003, 0x010000, CRC(3eeacad6) SHA1(fb200a6b5e0f317a2ff57298c51949cd68953d88) )
	ROM_LOAD32_BYTE( "5_gp_512.ic12",        0x080002, 0x010000, CRC(02a56ff3) SHA1(c6717e0db51d521e7ff56d5ab0df45bb4a83301f) )
	ROM_LOAD32_BYTE( "5_gp_518.ic18",        0x080001, 0x010000, CRC(150fc3f3) SHA1(08a753d40cb4c7131b0218e97c999d2f7b8da38a) )
	ROM_LOAD32_BYTE( "5_gp_524.ic24",        0x080000, 0x010000, CRC(743b4584) SHA1(56a81934cf2fff4ca299ffa5355b926b6cded7c4) )

	ROM_LOAD32_BYTE( "5_gp_504.ic4",         0x0c0003, 0x010000, CRC(25244463) SHA1(d40605e6a6e37d60877cc93874bd9bdf77b954d0) )
	ROM_LOAD32_BYTE( "5_gp_513.ic13",        0x0c0002, 0x010000, CRC(efe47ee5) SHA1(a4b93ae5299583439f7ca6160acd595153f1f9ea) )
	ROM_LOAD32_BYTE( "5_gp_519.ic19",        0x0c0001, 0x010000, CRC(5b7b8ffb) SHA1(04c23b46bbc4e3cbfca7bb826c97f9c19e2b52fa) )
	ROM_LOAD32_BYTE( "5_gp_525.ic25",        0x0c0000, 0x010000, CRC(8b88f4b6) SHA1(67ce8cbc13a305c6e19572a031cc293cd3771650) )

	ROM_LOAD32_BYTE( "5_gp_505.ic5",         0x100003, 0x010000, CRC(bc4ed242) SHA1(e23401e96ca22fc2afd7375e1d8ea645232b8bc9) ) // 5_gp_505.ic5 == 5_gp_526.ic26
	ROM_LOAD32_BYTE( "5_gp_514.ic14",        0x100002, 0x010000, CRC(4cad79b4) SHA1(e7e7866aa3829d45814f1d8e0698807ed38f130d) )
	ROM_LOAD32_BYTE( "5_gp_520.ic20",        0x100001, 0x010000, CRC(61bc8e6a) SHA1(7e0e519c763b3bb547d7d6a58dd58ef7d542b70e) ) // xxxxx1xxxxxxxxxx = 0x00
	ROM_LOAD32_BYTE( "5_gp_526.ic26",        0x100000, 0x010000, CRC(bc4ed242) SHA1(e23401e96ca22fc2afd7375e1d8ea645232b8bc9) ) // 5_gp_505.ic5 == 5_gp_526.ic26

	ROM_LOAD32_BYTE( "5_gp_506.ic6",         0x140003, 0x010000, CRC(82d65489) SHA1(518ffd73bea3d473aa2424a554831ad5b879645a) )
	ROM_LOAD32_BYTE( "5_gp_515.ic15",        0x140002, 0x010000, CRC(f6d37373) SHA1(f399b92eb8490ca696b47c5b30ae5cd22de11b8a) )
	ROM_LOAD32_BYTE( "5_gp_521.ic21",        0x140001, 0x010000, CRC(00ed84f5) SHA1(d3704a0a0e0b3f0f6509f3ab80a7203794b61cca) )
	ROM_LOAD32_BYTE( "5_gp_527.ic27",        0x140000, 0x010000, CRC(689a8fae) SHA1(b16c33f02966aff3796b9dc528d3c2ca08ae49b1) )

	ROM_REGION( 0x40000, "mod4", ROMREGION_INVERT ) // tilemap (less data than the encrypted layer on Gals Panic, probably no animation?)
	ROM_LOAD32_BYTE( "4_gp_401.ic17",        0x000003, 0x010000, CRC(cd7060f6) SHA1(c548b0ccdff0ae33a2b6eef3bf49d18bd0935321) ) // MC27C512AQ
	ROM_LOAD32_BYTE( "4_gp_402.ic16",        0x000002, 0x010000, CRC(c4627916) SHA1(9d30251a3a7ac0198f89c797ae59285870d21033) ) // MC27C512AQ
	ROM_LOAD32_BYTE( "4_gp_403.ic15",        0x000001, 0x010000, CRC(35d2bce4) SHA1(050e7adad47ea10a59761e59d8d4aee11960b0db) ) // MC27C512AQ
	ROM_LOAD32_BYTE( "4_gp_404.ic14",        0x000000, 0x010000, CRC(ea8eda3a) SHA1(dc2535d77788935322d1fb20097c1918b659d2b9) ) // MC27C512AQ

	ROM_REGION( 0x157, "moda", 0 ) // on COMP MOD-A board, video timing
	ROM_LOAD( "a_a-247_gal20v8-20hb1.ic8",  0x000, 0x157, CRC(ace1b4e0) SHA1(511fa1fa8f44ad463fba4ece2beb9c35a336b7db) )

	ROM_REGION( 0x117, "gal", 0 )
	ROM_LOAD( "a_a-147_gal16v8-20hb1.ic47", 0x000, 0x117, CRC(39102e72) SHA1(227e25df1555c226e5ae8fc7bcb0f2e2996e24cb) )
	ROM_LOAD( "a_a-347_gal16v8-25lp.ic50",  0x000, 0x117, CRC(f377f5c7) SHA1(0ae69fe49735fb45245892d40a0bc97b5d387021) )
	ROM_LOAD( "4_403_gal16v8-20hb1.ic29",   0x000, 0x117, CRC(c136de93) SHA1(116f6d3b456d20621ab07a005c1421f57569915c) )
	ROM_LOAD( "5_5147_gal16v8-25hb1.ic9",   0x000, 0x117, CRC(702d486a) SHA1(d1b262404f24312c7baa4ba3f030a3cc95fb31b0) )
	ROM_LOAD( "5_5247_gal16v8-25hb1.ic8",   0x000, 0x117, CRC(493272fb) SHA1(e02efe240e0820842088b5e23f785672e896aa6b) )
	ROM_LOAD( "51_503_gal16v8-20hb1.ic46",  0x000, 0x117, CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) )
	ROM_LOAD( "a_a-447_gal16v8-25lnc.ic51", 0x000, 0x117, NO_DUMP )
	ROM_LOAD( "cpu_606_gal16v8.ic13",       0x000, 0x117, CRC(6fc7e412) SHA1(b9512d597bb9cec765b8caf26a51e7e4ed5d07b3) )
ROM_END

} // anonymous namespace


GAME( 1991, galpanicm, galsnew, newquiz, newquiz, galspanic_ms_state, empty_init,     ROT90, "bootleg (Kaneko / Gaelco / Ervisa)", "New Quiz (Modular System bootleg of Gals Panic)", MACHINE_IMPERFECT_SOUND | MACHINE_SUPPORTS_SAVE )
