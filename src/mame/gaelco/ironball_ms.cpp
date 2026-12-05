// license:BSD-3-Clause
// copyright-holders:Tomás García-Merás Capote
/*
    Iron Balls (prototype on Modular System)

    A Gaelco game in development, on a Modular System cage with a development CPU board like World
    Rally's. Its title screen says "VERSION: 1.1 BETA". The cage has 5 boards:

    MOD 6-ESP - Development CPU board: MC68000P10, 24 MHz XTAL, EPROMs IRON EVEN and IRON ODD, two
                CXK58256PM-10 RAMs, two empty sockets, GALs 06FL and 16FL, NMI and reset buttons, a RD/WR
                switch and a connector for the development system.
    MOD 7/4   - Tilemap board: two 8x8 layers and a 16x16 one. GALs 71FA, 7250-FL, 73FA, 74FL, 75FL and
                76FA.
    MOD 8/2   - ROM board of the MOD 7/4 board: four EPROMs for each layer, F (front), M (middle) and FON
                (background).
    MOD 51/3  - Sprite board: EPROMs BOLA 540-543, PROM 502, GAL 503.
    MOD 9/2   - "SYSTEM 2" sound, I/O and video timing board: Z84C0008PSC, YM3812 (relabelled 5A12), Y3014B,
                OKI M5205 with a 384 kHz resonator, 28 MHz and 16 MHz XTALs, EPROMs BO 906 and BO 911, GALs
                9150, 9250 and 9350, two banks of 8 DIP switches and optocouplers for the inputs.

    The program copies itself to RAM at 0x40400 and runs from there, as a program loaded by the
    development system would. Its ROM checksum screen sums only 0x5516 bytes of that copy: its loop
    count is 0x15516, but dbra takes 16 bits.

    The memory map is the one of the other games with a MOD 7/4 board: the front layer at 0x80000, the
    middle one at 0x90000, the background at 0xa0000 and their scroll registers at 0xc0000. The sprite
    list has 256 entries in two halves, at 0x000 and 0x400, with each colour byte 0x200 after its entry:
    the list of the other cages with A9 and A10 swapped.

    TODO:
    - which sprites the tilemap board's IC9 puts behind the middle layer (attribute bit 4, set with colour
      bit 3 and on a few other sprites?); no tile has the priority line in play
    - what tilemap board registers 4 and 5 and bit 15 of register 2 do
    - the program RAM size: the copy needs 0x40400-0x5f827
    - DIP switches 1, 2 and 8 of SW1 (debugging options of the beta?)
*/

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

class ironball_ms_state : public driver_device
{
public:
	ironball_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_gfxdecode(*this, "gfxdecode"),
		m_mod51(*this, "mod51"),
		m_mod6(*this, "mod6"),
		m_mod7(*this, "mod7"),
		m_mod8(*this, "mod8"),
		m_mod9(*this, "mod9"),
		m_program_ram(*this, "program_ram", 0x20000, ENDIANNESS_BIG),
		m_spriteram(*this, "spriteram", 0x800, ENDIANNESS_BIG)
	{ }

	void ironballm(machine_config &config) ATTR_COLD;

private:
	required_device<cpu_device> m_maincpu;
	required_device<gfxdecode_device> m_gfxdecode;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;
	required_device<gaelco_ms_mod7_device> m_mod7;
	required_device<gaelco_ms_mod8_device> m_mod8;
	required_device<gaelco_ms_mod9_device> m_mod9;
	memory_share_creator<u16> m_program_ram;
	memory_share_creator<u16> m_spriteram;

	u8 sprite_byte(offs_t offset) const;
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	// the sprite board pulls IC9 pin 15 low for a sprite pixel; its priority line on pin 18 is kept low
	u32 ic9_cage(bool sprite, u8, u32) { return sprite ? ((1U << 15) | (1U << 18)) : 0; }
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
};


u8 ironball_ms_state::sprite_byte(offs_t offset) const
{
	offs_t const address = bitswap<11>(offset, 9, 10, 8, 7, 6, 5, 4, 3, 2, 1, 0);
	return m_spriteram[address >> 1] >> (BIT(address, 0) ? 0 : 8);
}

void ironball_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-11 in attribute bits 0-3, X bit 8 in bit 5, flip X in bit 6 and flip Y in bit 7
	code |= (attr & 0x0f) << 8;
	x8 = BIT(attr, 5);
	flipx = BIT(attr, 6);
	flipy = BIT(attr, 7);
}

u32 ironball_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	m_mod51->draw(m_mod7->sprite_bitmap(cliprect), cliprect, *m_gfxdecode->gfx(0));
	m_mod7->mix(bitmap, cliprect, m_gfxdecode->gfx(0)->colorbase());

	return 0;
}


void ironball_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	switch (select)
	{
	case 0x6: // program RAM sockets, A16 and A17 from the decoder; their size is unknown, 128 KB holds the copy
		space.install_ram(start, end, &m_program_ram[((BIT(lines, 0) << 16) | (start & 0xffff)) >> 1]);
		break;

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


static INPUT_PORTS_START( ironballm )
	PORT_INCLUDE( gaelco_ms_mod9 )

	// on the MOD 9/2 board
	PORT_START("DSW1")
	PORT_DIPNAME( 0x01, 0x01, DEF_STR( Unknown ) ) PORT_DIPLOCATION("SW1:1") // checks player 2 button 2 somewhere
	PORT_DIPSETTING(    0x01, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x02, 0x02, DEF_STR( Unknown ) ) PORT_DIPLOCATION("SW1:2") // 2 or 4 somewhere
	PORT_DIPSETTING(    0x02, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x04, 0x04, "Credits" ) PORT_DIPLOCATION("SW1:3")
	PORT_DIPSETTING(    0x04, "Common" )
	PORT_DIPSETTING(    0x00, "Per player" )
	PORT_DIPNAME( 0x18, 0x18, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW1:4,5") // added to the level for its parameters
	PORT_DIPSETTING(    0x10, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x18, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x08, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hardest ) )
	PORT_DIPNAME( 0x60, 0x60, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW1:6,7")
	PORT_DIPSETTING(    0x40, "2" )
	PORT_DIPSETTING(    0x60, "3" )
	PORT_DIPSETTING(    0x20, "4" )
	PORT_DIPSETTING(    0x00, "5" )
	PORT_DIPNAME( 0x80, 0x80, DEF_STR( Unknown ) ) PORT_DIPLOCATION("SW1:8") // steps a value 0-7 somewhere
	PORT_DIPSETTING(    0x80, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )

	PORT_START("DSW2")
	PORT_DIPNAME( 0x07, 0x07, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW2:1,2,3")
	PORT_DIPSETTING(    0x00, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x07, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x06, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x05, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 1C_4C ) )
	PORT_DIPNAME( 0x38, 0x38, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW2:4,5,6")
	PORT_DIPSETTING(    0x00, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x18, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x38, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x28, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 1C_4C ) )
	PORT_DIPUNUSED_DIPLOC( 0x40, 0x40, "SW2:7" )
	PORT_DIPUNUSED_DIPLOC( 0x80, 0x80, "SW2:8" )
INPUT_PORTS_END


static const gfx_layout tiles16x16x4_layout =
{
	16, 16,
	RGN_FRAC(1, 1),
	4,
	{ 0, 8, 16, 24 },
	{ STEP8(0, 1), STEP8(512, 1) },
	{ STEP16(0, 32) },
	16 * 16 * 4
};

static GFXDECODE_START( gfx_ironballm )
	GFXDECODE_ENTRY( "sprites", 0, tiles16x16x4_layout, 0x200, 16 )
GFXDECODE_END


void ironball_ms_state::ironballm(machine_config &config)
{
	M68000(config, m_maincpu, 24_MHz_XTAL / 2); // divider not verified

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_eproms(5, 0x00000, 0x20000);
	m_mod6->set_install_callback(FUNC(ironball_ms_state::mod6_install));

	screen_device &screen(SCREEN(config, "screen"));
	screen.set_raw(28_MHz_XTAL / 4, 464, 0, 384, 264, 0, 240);
	screen.set_screen_update(FUNC(ironball_ms_state::screen_update));
	screen.set_palette(m_mod9);

	GFXDECODE(config, m_gfxdecode, m_mod9, gfx_ironballm);

	SPEAKER(config, "mono").front_center();

	GAELCO_MS_MOD9(config, m_mod9, 28_MHz_XTAL);
	m_mod9->set_screen(screen);
	m_mod9->irq_callback().set_inputline(m_maincpu, 4);
	m_mod9->in_callback<0>().set_ioport("IN0");
	m_mod9->in_callback<1>().set_ioport("IN1");
	m_mod9->in_callback<2>().set_ioport("DSW1");
	m_mod9->in_callback<3>().set_ioport("DSW2");
	m_mod9->add_route(ALL_OUTPUTS, "mono", 1.0);

	GAELCO_MS_MOD7(config, m_mod7);
	m_mod7->set_mod8(m_mod8);
	m_mod7->set_timing(m_mod9);
	m_mod7->set_ic9_cage(FUNC(ironball_ms_state::ic9_cage));

	GAELCO_MS_MOD8(config, m_mod8).set_palette(m_mod9);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod9);
	m_mod51->set_list(256, 0x400, true);
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(ironball_ms_state::sprite_cb));
}


ROM_START( ironballm )
	ROM_REGION( 0x20000, "maincpu", 0 ) // on the MOD 6-ESP board
	ROM_LOAD16_BYTE( "mod_6_esp_iron_even_27c512.bin", 0x00000, 0x10000, CRC(99342bf4) SHA1(76f10fb76cb0e22a9a99a3a050f27c4f098e79d9) )
	ROM_LOAD16_BYTE( "mod_6_esp_iron_odd_27c512.bin",  0x00001, 0x10000, CRC(40869935) SHA1(6006af6cddd40d7d1348894332cadd884caa15de) )

	ROM_REGION( 0x117, "mod6", 0 ) // on the MOD 6-ESP board, address decoder
	ROM_LOAD( "mod_6_esp_06fl_gal16v8.bin", 0x000, 0x117, BAD_DUMP CRC(dd63a537) SHA1(1a494659860495122aee4169e96764c189c1778c) ) // Bruteforced, but tested and OK

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on the MOD 7/4 board
	ROM_LOAD( "mod_7-4_71fa_gal20v8.ic7",     0x000, 0x157, NO_DUMP )
	ROM_LOAD( "mod_7-4_74fl_gal16v8.ic9",     0x200, 0x117, BAD_DUMP CRC(2634cce1) SHA1(e7ac65e24bae2973eb1ac914797e3b3140c267eb) ) // not dumped, assumed to be the same as World Rally's 74FL
	ROM_LOAD( "mod_7-4_76fa_gal20v8.ic44",    0x400, 0x157, NO_DUMP )
	ROM_LOAD( "mod_7-4_7250-fl_gal20v8.ic54", 0x600, 0x157, BAD_DUMP CRC(e9ec1e9e) SHA1(90d74aa6e15a3bba93c8264baffc72545be1474f) ) // not dumped, assumed to be the same as Splash's 7250 and World Rally's 72FL
	ROM_LOAD( "mod_7-4_73fa_gal16v8.ic55",    0x800, 0x117, NO_DUMP )
	ROM_LOAD( "mod_7-4_75fl_gal16v8.ic59",    0xa00, 0x117, BAD_DUMP CRC(b3e2f5c5) SHA1(d03fbcb28818c8a29ed42369ce4a6734f2a87b4f) ) // not dumped, assumed to be the same as World Rally's 75FL
	// not dumped, contents that fit the program and the graphics
	// IC7: front, back and middle layer in EPROM rows 0, 2 and 4
	ROM_FILL( 0x000, 0x02, 0x00 )
	ROM_FILL( 0x002, 0x01, 0x0a )
	ROM_FILL( 0x003, 0x01, 0x92 )
	ROM_FILL( 0x004, 0x01, 0xdf )
	ROM_FILL( 0x02c, 0x01, 0xfd )
	ROM_FILL( 0x058, 0x01, 0xbf )
	ROM_FILL( 0x07c, 0x01, 0xfb )
	ROM_FILL( 0x121, 0x01, 0xf7 )
	ROMX_FILL( 0x122, 0x00c, 0xfd, ROM_SKIP(10) )
	ROM_FILL( 0x12b, 0x01, 0xfb )
	ROM_FILL( 0x144, 0x0a, 0x00 )
	ROM_FILL( 0x14e, 0x04, 0x01 )
	ROM_FILL( 0x155, 0x02, 0x0a )
	// IC44: 64 x 32 tiles a layer, each one in its RAM area
	ROM_FILL( 0x400, 0x02, 0x00 )
	ROM_FILL( 0x402, 0x01, 0x0a )
	ROM_FILL( 0x403, 0x01, 0x92 )
	ROMX_FILL( 0x404, 0x039, 0xfd, ROM_SKIP(13) )
	ROMX_FILL( 0x408, 0x02e, 0xfb, ROM_SKIP(14) )
	ROMX_FILL( 0x427, 0x00b, 0xdf, ROM_SKIP(9) )
	ROMX_FILL( 0x42b, 0x05b, 0xd7, ROM_SKIP(14) )
	ROMX_FILL( 0x43f, 0x021, 0xf7, ROM_SKIP(15) )
	ROM_FILL( 0x459, 0x01, 0x7f )
	ROM_FILL( 0x45d, 0x01, 0xea )
	ROMX_FILL( 0x462, 0x04c, 0xe7, ROM_SKIP(14) )
	ROMX_FILL( 0x469, 0x004, 0xfd, ROM_SKIP(2) )
	ROMX_FILL( 0x473, 0x01f, 0xdf, ROM_SKIP(9) )
	ROMX_FILL( 0x478, 0x00c, 0xfd, ROM_SKIP(10) )
	ROMX_FILL( 0x47b, 0x088, 0xdb, ROM_SKIP(14) )
	ROMX_FILL( 0x494, 0x031, 0xfd, ROM_SKIP(15) )
	ROMX_FILL( 0x49b, 0x015, 0x7f, ROM_SKIP(9) )
	ROMX_FILL( 0x4a0, 0x00c, 0xf7, ROM_SKIP(10) )
	ROMX_FILL( 0x4a3, 0x02e, 0xea, ROM_SKIP(14) )
	ROMX_FILL( 0x4ba, 0x003, 0xfd, ROM_SKIP(1) )
	ROMX_FILL( 0x4c9, 0x015, 0xdf, ROM_SKIP(9) )
	ROMX_FILL( 0x4cb, 0x04c, 0xd6, ROM_SKIP(14) )
	ROM_FILL( 0x4ce, 0x01, 0xf7 )
	ROMX_FILL( 0x4df, 0x00a, 0xfd, ROM_SKIP(8) )
	ROMX_FILL( 0x4ec, 0x015, 0x7f, ROM_SKIP(9) )
	ROM_FILL( 0x4ee, 0x01, 0xe7 )
	ROM_FILL( 0x511, 0x01, 0x6f )
	ROMX_FILL( 0x515, 0x02b, 0xf7, ROM_SKIP(6) )
	ROM_FILL( 0x520, 0x01, 0x7d )
	ROM_FILL( 0x543, 0x01, 0xee )
	ROM_FILL( 0x544, 0x0a, 0x00 )
	ROMX_FILL( 0x54e, 0x008, 0x81, ROM_SKIP(6) )
	ROMX_FILL( 0x54f, 0x008, 0x0a, ROM_SKIP(6) )
	ROM_FILL( 0x550, 0x03, 0xd6 )
	ROM_FILL( 0x553, 0x01, 0x6b )
	ROM_FILL( 0x554, 0x01, 0x64 )
	// IC55: flips in attribute bits 6 and 7
	ROM_FILL( 0x800, 0x02, 0x00 )
	ROM_FILL( 0x802, 0x01, 0x08 )
	ROM_FILL( 0x803, 0x01, 0x92 )
	ROM_FILL( 0x848, 0x01, 0xf5 )
	ROMX_FILL( 0x85c, 0x021, 0xfb, ROM_SKIP(15) )
	ROM_FILL( 0x85d, 0x01, 0xfd )
	ROM_FILL( 0x868, 0x01, 0xd7 )
	ROM_FILL( 0x87d, 0x01, 0xdf )
	ROM_FILL( 0x88a, 0x01, 0xf7 )
	ROMX_FILL( 0x88b, 0x035, 0xbf, ROM_SKIP(12) )
	ROM_FILL( 0x89f, 0x01, 0x7d )
	ROM_FILL( 0x8ab, 0x01, 0x5f )
	ROM_FILL( 0x8be, 0x01, 0x7f )
	ROM_FILL( 0x904, 0x0a, 0x00 )
	ROM_FILL( 0x910, 0x07, 0x42 )

	ROM_REGION( 0x1c0000, "mod8", ROMREGION_ERASEFF ) // on the MOD 8/2 board
	ROM_LOAD32_BYTE( "mod_8-2_f1_27c512.ic37",   0x000000, 0x10000, CRC(c49f59a9) SHA1(429606db9867be58d81c0337ad7958631153f221) )
	ROM_LOAD32_BYTE( "mod_8-2_f2_27c512.ic30",   0x000001, 0x10000, CRC(16140816) SHA1(b5b63ec697a60c38adfd223845c0d1c373191c4b) )
	ROM_LOAD32_BYTE( "mod_8-2_f3_27c512.ic22",   0x000002, 0x10000, CRC(4ad6a8bd) SHA1(72338eb0be8c30b04f944583306a40583049bf5c) )
	ROM_LOAD32_BYTE( "mod_8-2_f4_27c512.ic15",   0x000003, 0x10000, CRC(ff39b705) SHA1(fc15258057ea4d37625eac6351628cd43220db96) )
	ROM_LOAD32_BYTE( "mod_8-2_fon1_27c512.ic35", 0x080000, 0x10000, CRC(8e81ea49) SHA1(c863362c5fd08a1886c401cc047e0d21517cf1ff) )
	ROM_LOAD32_BYTE( "mod_8-2_fon2_27c512.ic28", 0x080001, 0x10000, CRC(b5384fe1) SHA1(8b4a5a08edc11a4af078e09d2a7d70072a233f96) )
	ROM_LOAD32_BYTE( "mod_8-2_fon3_27c512.ic20", 0x080002, 0x10000, CRC(aae53541) SHA1(a1c71bbf4f70e72af0e354dd1c8e3e18cc2994b6) )
	ROM_LOAD32_BYTE( "mod_8-2_fon4_27c512.ic13", 0x080003, 0x10000, CRC(78ff1148) SHA1(a38a8bea2ada8edf3aa23944efc0c290480410e9) )
	ROM_LOAD32_BYTE( "mod_8-2_m1_27c512.ic33",   0x100000, 0x10000, CRC(7a4960c9) SHA1(f069c8bc7af7298dd4b76b9e4be8993a0149c3cc) )
	ROM_LOAD32_BYTE( "mod_8-2_m2_27c512.ic26",   0x100001, 0x10000, CRC(f4dc2281) SHA1(11c42cc3a0db4d61defe56f7381cd340cbe807c2) )
	ROM_LOAD32_BYTE( "mod_8-2_m3_27c512.ic18",   0x100002, 0x10000, CRC(232223c4) SHA1(3a0568ef407101bfe569c272828d1a0e0a786401) )
	ROM_LOAD32_BYTE( "mod_8-2_m4_27c512.ic11",   0x100003, 0x10000, CRC(d55d9325) SHA1(ce95b277344daf7c6431f251a40c560a914a2b1f) )

	ROM_REGION( 0x80000, "sprites", ROMREGION_INVERT ) // on the MOD 51/3 board
	ROM_LOAD32_BYTE( "mod_51-3_bola_543_27c010.ic40", 0x00000, 0x20000, CRC(fb2e2199) SHA1(b1f2ba4f6e717b57b6f86feadfc0ba09efb8178c) )
	ROM_LOAD32_BYTE( "mod_51-3_bola_542_27c010.ic41", 0x00001, 0x20000, CRC(d4539e9f) SHA1(723939ee30cccc3f232dfd2471bc645e39ae2fd4) )
	ROM_LOAD32_BYTE( "mod_51-3_bola_541_27c010.ic42", 0x00002, 0x20000, CRC(8302cded) SHA1(c910d07033a817d2c3fb1ea44c34bdebbaf13dbb) )
	ROM_LOAD32_BYTE( "mod_51-3_bola_540_27c010.ic43", 0x00003, 0x20000, CRC(e35d2903) SHA1(efbe14591088faee2f2da7d5593b634cac68d766) )

	ROM_REGION( 0x50000, "mod9", 0 ) // on the MOD 9/2 board, sound program and samples
	ROM_LOAD( "mod_9-2_system_2_bo_906_27c512.ic6",  0x00000, 0x10000, CRC(c4ec82ba) SHA1(9b4cf0825e04e506ce04b1e58e9221452c6afa56) )
	ROM_LOAD( "mod_9-2_system_2_bo_911_27c020.ic11", 0x10000, 0x40000, CRC(3b4df4c9) SHA1(a7546fc64db2652d523970ab5d0b3271ccc4db0e) ) // the board decodes 128 KB, the data is in the first 32 KB

	ROM_REGION( 0x157, "mod9:timing", 0 ) // on the MOD 9/2 board
	ROM_LOAD( "mod_9-2_system_2_9250_gal20v8.ic18", 0x000, 0x157, BAD_DUMP CRC(d123dec1) SHA1(e68b91467924d3f94aa0495feeeeeee273a8b443) ) // not dumped, assumed to be the same as Splash's 9250

	ROM_REGION( 0x117, "plds", 0 )
	ROM_LOAD( "mod_6_esp_16fl_gal16v8.bin",         0x000, 0x117, BAD_DUMP CRC(fe9294d1) SHA1(e64539a5e661acc21fe040a1a478a63ea9bf7ab8) ) // not dumped, assumed to be the same as World Rally's 16FL
	ROM_LOAD( "mod_51-3_503_gal16v8.ic46",          0x000, 0x117, BAD_DUMP CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) ) // not dumped, assumed to be the same as the other boards' 503
	ROM_LOAD( "mod_9-2_system_2_9150_gal16v8.ic42", 0x000, 0x117, NO_DUMP )
ROM_END

} // anonymous namespace


GAME( 199?, ironballm, 0, ironballm, ironballm, ironball_ms_state, empty_init, ROT0, "Gaelco", "Iron Balls (prototype on Modular System, version 1.1 beta)", MACHINE_SUPPORTS_SAVE )
