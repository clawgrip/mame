// license:BSD-3-Clause
// copyright-holders:David Haywood, Tomás García-Merás Capote

/*
    Gaelco games on the Modular System with the MOD 7 tilemap board

    Their cages have the same boards:

    CPU board - MOD 6/1, with a 68000 and an address decoder GAL; Iron Balls and World Rally have
                development boards (MOD 6-ESP) instead.
    MOD 7     - Tilemap board (MOD 7/4, MOD 7/3 on World Rally), with its ROM board MOD 8/2.
    MOD 51    - Sprite board, with its EPROMs on a MOD 5/1 board on top or, on Iron Balls, on the
                board itself.
    MOD 9/2   - "SYSTEM 2" sound, I/O and video timing board.

    Splash adds a bitmap board (COMP MOD-C), World Rally a sound board (AUD-OKI) and a wheel board.

    Board layouts, component side. GAL labels start with the board's series and end with characters
    that change with the game (7148, 7150, 71FA), written 71xx below.

 MOD 6/1 (Big Karnak, Splash and Xor World), IC7 = address decoder GAL
 _____________________________________________
 |             _______________              __|_
 |             |              |             |   |
 |             | 84256A-10L   |             |   |
 |             |______________|   _______   |   |
 |  _______   ________________    74LS138N  |   |
 | 74LS367AB1 |               |             |   |
 |            | IC26          |             |   |
 |            |_______________|             |   |
 |            ________________    _______   |   |
 |  _______   |               |   74LS245B1 |   |
 | 74LS367AB1 | IC20          |             |   |
 |            |_______________|             |   |
 |            ________________              |   |
 |  _______   |               |   _______   |   |
 | 74LS138N   | IC17          |   74LS374N  |   |
 |            |_______________|             |   |
 |             _______________              |   |
 |             |              |   _______   |___|
 |  _______    | 84256A-10L   |   74LS245B1   |
 |  GAL16V8    |______________|               |
 |   IC13     ________________                |
 |  _______   |               |   _______     |
 | 74LS174N   | IC25          |   74LS374N    |
 |            |_______________|               |
 |  _______   ________________                |
 |  GAL16V8   |               |               |
 |    IC7     | IC11          |   _______     |
 |            |_______________|   74LS138N    |
 |            ________________                |
 |            |               |               |
 |            | IC8           |               |
 |            |_______________|   _______     |
 | ___________________________    74LS32N     |
 | |                          |               |
 | |        68000  IC4        |   _______     |
 | |__________________________|   74LS20N     |
 |                                            |
 |  _______   ______   _______    _______     |
 |  |74S74N    XTAL   74LS368AN   74LS132N    |
 |             XL1                            |
 |____________________________________________|

 MOD 7/4 (all but World Rally), GALs: IC7 71xx, IC9 74xx, IC44 76xx, IC54 72xx, IC55 73xx, IC59 75xx
 __________________________________________________________
 | _________  _________ __________  _________  _________ __|_
 | 74LS163AN| 74LS163AN||_GAL20V8_| |74F174N_| |74S189BN||   |
 |                         IC44                          |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS157N| MC74F283N  |74LS273P| 74LS290B1| |74S189BN||   |
 |                                                       |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS393N| MC74F283N 74HCTLS373N 74LS298B1| |74S189BN||   |
 |                                                       |   |
 | _________  __________  _____________  _________       |   |
 | |74LS157N| |_GAL16V8_| |84256A-10L  | |74F174N_|      |   |
 | _________  __IC59____  |____________| _________       |   |
 | |74LS283B1 |74LS245B1| _____________  |74F174N_|      |   |
 | _________  __________  |84256A-10L  | __________      |   |
 | |74LS08N_| |74LS245B1| |____________| |74LS245B1|     |   |
 | _________  __________    __________   _________       |   |
 | |74LS20N | |74LS374B1|   |74LS273N |  |74LS74AN|      |   |
 |                                                       |   |
 | _________  __________    __________   _________       |___|
 | |74LS04N_| |_GAL16V8_|   |74LS374N_|  |74LS157N|        |
 |               IC55                                      |
 | _________  __________    __________   _________         |
 | |74LS00N_| |_GAL20V8_|   |74LS273N_| 74HCTLS367AN     __|_
 |               IC54                                    |   |
 | _________  __________    __________   _________       |   |
 | |74LS08N_| |74LS273N |   |74LS374N_|  |GAL16V8_|      |   |
 |                                          IC9          |   |
 | _________  __________    __________   _________       |   |
 | |74LS74AN| |74LS273N_|   74LS367AN_|  |74LS373N|      |   |
 |                                                       |   |
 | _________  __________    __________   _________       |   |
 | |74LS32N_| |74LS374N_|   74LS367AN_|  |GAL20V8_|      |   |
 |                                          IC7          |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS139N  |_74F74N_| |74LS157N| |74LS20N_| 74HCT373N |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS32N_| |74LS157N|  74HCT597E 74HCT597E 74HCT597E  |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS74AN| |74LS86B1| 74HCT597N  74HCT597N 74HCT597N  |   |
 | _________  _________  _________  _________  _________ |   |
 | |74LS74AN| |74LS86B1| 74HCT597N  74HCT597N  74HCT597N |   |
 |            _________  _________  _________  _________ |   |
 |            |74LS377N| 74HCT597N  74HCT597N  74HCT597N |   |
 |            _________  _________  _________  _________ |___|
 |            |74LS273N| 74LS169BN  74LS169BN  74LS169BN   |
 |_________________________________________________________|

 MOD 8/2
 __________________________________________________________________________________
 |           :::::::: <- jumpers              ... <- SW1                           |
 | _______ ________________  ________________  ________________  ________________  |
 |74LS157N |               | |               | |               | |               | |
 |  IC1    | IC9           | | IC16          | | IC24          | | IC31          | |
 | _______ |_______________| |_______________| |_______________| |_______________| |
 |74LS157N ________________  ________________  ________________  ________________  |
 |  IC2    |               | |               | |               | |               | |
 |         | IC10          | | IC17          | | IC25          | | IC32          | |
 | _______ |_______________| |_______________| |_______________| |_______________| |
 |74LS157N ________________  ________________  ________________  ________________  |
 |  IC3    |               | |               | |               | |               | |
 | _______ | IC11          | | IC18          | | IC26          | | IC33          | |
 |74LS157N |_______________| |_______________| |_______________| |_______________| |
 |  IC4    ________________  ________________  ________________  ________________  |
 |         |               | |               | |               | |               | |
 | _______ | IC12          | | IC19          | | IC27          | | IC34          | |
 |74LS157N |_______________| |_______________| |_______________| |_______________| |
 |  IC5    ________________  ________________  ________________  ________________  |
 | _______ |               | |               | |               | |               | |
 |74LS157N | IC13          | | IC20          | | IC28          | | IC35          | |
 |  IC6    |_______________| |_______________| |_______________| |_______________| |
 |         ________________  ________________  ________________  ________________  |
 | _______ |               | |               | |               | |               | |
 |74LS157N | IC14          | | IC21          | | IC29          | | IC36          | |
 |  IC7    |_______________| |_______________| |_______________| |_______________| |
 | _______ ________________  ________________  ________________  ________________  |
 |74LS157N |               | |               | |               | |               | |
 |  IC8    | IC15          | | IC22          | | IC30          | | IC37          | |
 |         |_______________| |_______________| |_______________| |_______________| |
 |  _____________________________      _______  _________________________________  |
 |__|                            |____74LS138N_|                                |__|
    |____________________________|      IC23   |________________________________|

 MOD 51/1 (Big Karnak, World Rally and Xor World; Splash and Iron Balls have a MOD 51/3)
 _____________________________________________
 |                                            |
 | __________  ________ ________ ________     |
 | |  IC40   | 74LS299N 74LS169N AM2149-35DC  |
 | |_________| ________ ________ ________     |
 |             74LS169J 74LS169N AM2149-35DC  |
 |                                            |
 | __________  ________ ________ ________     |
 | |  IC41   | 74LS158N 74LS169B1 82S129N <- IC10
 | |_________| ________ ________ ________     |
 |             74LS299N 74LS169B1 74LS244N    |
 |                                            |
 | __________  ________ ________ ________     |
 | |  IC42   | 74LS299N 74LS169B1 74LS244N    |
 | |_________| ________ ________ ________     |
 |             |74LS20N AM2149-35DC 74LS298N  |
 |                                            |
 | __________  ________ ________ ________     |
 | |  IC43   | 74LS299N AM2149-35DC 74LS298N  |
 | |_________|                                |
 |   ________  ________ ________ ________  __ |
 |   74LS273N  74LS00B1 |74LS86N 74LS244N  | ||
 |                                         | ||
_|_  ________  ________ ________ ________  |T||
|  | 74LS08B1  74LS158N 74LS74B1 |74LS20B1 |O||
|  |                                       | ||
|  | ________  ________ ________ ________  |S||
IC46->PAL16R6A 74LS393N 74LS368A 74LS373B1 |U||
|  |                                       |B||
|  | ________  ________ ________ ________  | ||
|  | 74LS138PC 74LS283N |UM2148_||__EXP__| |5||
|  |                                       |1||
|  | ________  ________ ________ ________  | ||
|  | 74LS175B1 74LS283N |UM2148_| 74LS273P | ||
|  |                                       | ||
|  | ________  ________ ________ ________  |_||
|  | 74LS298N 74LS157B1 74LS157B1 74LS273P    |
|  |                                          |
|  | ________  ________ ________ ________     |
|  | 74LS158N 74LS169B1 74LS169B1 74LS245N    |
|__|                                          |
 |____________________________________________|

 MOD 5/1 (all but Iron Balls)
 ________________________________________________________________________________________
 |                                        ____________________________________           |
 |                                       |::::::::::::::: JP1 ::::::::::::::::|          |
 |                                                                                       |
 | ______ ______ ______ ______ ______ ______                                             |
 | |    | |    | |    | |    | |    | |    |                   52       51               |
 | |    | |    | |    | |    | |    | |    |       ________  _______  _______   __       |
 | |IC1 | |IC2 | |IC3 | |IC4 | |IC5 | |IC6 |       74LS138N  GAL16V8  GAL16V8  |::|      |
 | |    | |    | |    | |    | |    | |    |         IC7       IC8      IC9    |::|      |
 | |    | |    | |    | |    | |    | |    |                                   JP12      |
 | |____| |____| |____| |____| |____| |____|                                             |
 |                                                                                       |
 | ______ ______ ______ ______ ______ ______ ______ ______ ______ ______ ______ ______   |
 | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    |   |
 | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    |   |
 | |IC10| |IC11| |IC12| |IC13| |IC14| |IC15| |IC16| |IC17| |IC18| |IC19| |IC20| |IC21|   |
 | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    |   |
 | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    | |    |   |
 | |____| |____| |____| |____| |____| |____| |____| |____| |____| |____| |____| |____|   |
 |                                           ______ ______ ______ ______ ______ ______   |
 |  JP2  JP3  JP4  JP5  JP6  JP7  JP8  JP9   |    | |    | |    | |    | |    | |    |   |
 |   :    :    :    :    :    :    :    :    |    | |    | |    | |    | |    | |    |   |
 |   :    :    :    :    :    :    :    :    |IC22| |IC23| |IC24| |IC25| |IC26| |IC27|   |
 |                                           |    | |    | |    | |    | |    | |    |   |
 |           MODULAR SYSTEM 2                |    | |    | |    | |    | |    | |    |   |
 |                                           |____| |____| |____| |____| |____| |____|   |
 |_______________________________________________________________________________________|

 MOD 9/2, GALs: IC10 93xx, IC18 92xx (video timing), IC42 91xx
 ____________   _____________   _______________
 |           |_|_|_|_|_|_|_|_|_|             __|_
 |                PRE-JAMMA            XTAL  |   |
 | TDA2003                          28.00000 MHz |
 |           ________   ________   ________  |   |
 |           CNY 74-4   CNY 74-4   74LS368AN |   |
 |                                           |   |
 |           ________   ________   ________  |   |
 |           CNY 74-4   CNY 74-4  |74S112N|  |   |
 |                                           |   |
 |           ________   ________   ________  |   |
 |           74LS245N   74LS245B1  74LS298B1 |   |
 |                                           |   |
 | _______   ________   ________   ________  |   |
 | |LM324N   OKI M5205  |GAL16V8   74LS298B1 |   |
 |                        IC42               |   |
 |           ________   ________   ________  |   |
 |           74LS157N   74LS267AN  74LS298B1 |   |
 | _______                                   |___|
 | |LM324N   ________   ________   ________    |
 |           74LS273N   74LS138N  |74LS32N|    |
 | D  74                                       |
 | I  LS  ______        ________   ________    |
 | P  24  Y3014B        74LS174N   74LS174N    |
 | S  5N                                       |
 |                      ________   ________    |
 | D  74                74LS245N  CXK5814P-35L |
 | I  LS  __________                           |
 | P  24  |  YM3812 |   ________   ________    |
 | S  5N  |_________|   74LS374N   74LS367AN   |
 | _______   _________                         |
 | 74LS138N UM6116K-3L  ________   ________    |
 |         ____________ 74LS74AN  |GAL20V8|    |
 | _______ |   IC11   |             IC18       |
 | GAL16V8 |__________| _______ _______ ______ |
 |   IC10  ____________ 74LS32N 74LS393N 74LS163AN
 | _______ |   IC6    |                        |
 |74LS273N |__________| _______ _______ ______ |
 |         ____________74LS393N 74F74N 74LS163AN
 | _______ |   Z80    |                        |
 | 74LS08N |__________| _______ _______   ____ |
 |                     74LS74AN 74LS368AN XTAL |
 |________________________________________16.000 MHz
*/

/*
    Xor World (Modular System).

    This is neither a clone nor a bootleg, but the original Xor World, that was originally developed
    using the Modular System.

    For this game the Modular System cage contains 6 boards.

    MOD 5/1: (sprites) 4 x EPROM, 2 x GAL16V8
    MOD 51/1: 1 x PROM, 1 x PAL16R6, logic.
    MOD 7/4: 2 x MS62256L-10PC RAM, 3 x GAL16V8, 2 x GAL20V8
    MOD 8/2: (gfx) 12 x EPROM.
    MOD 6/1: (CPU) MC68000P10, 20 MHz xtal, 2 x EPROM, 1 x GAL16V8, 1 x PAL16V8.
    SYSTEM 2: (sound) 1 x EPROM, Z8400BB1, 28 MHz xtal, 16 MHz xtal, 1 x OKI5205, 384 kHz osc,
              1 x GAL16V8, 1 x GAL20V8, 1 x YM3812.

    quite similar to Splash but without the extra bitmap layer and CPU driving it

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
*/

/*
    Big Karnak (Modular System) (checksum 1BD1EFB)

    this appears to be a different revision than the gaelco.cpp version, so could be original code, or
    based off one that is otherwise undumped.

    as with most of the 'Modular System' setups, the hardware is heavily modified from the original
    and consists of a multi-board stack in a cage, hence different driver.

    For this game the Modular System cage contains 6 boards.

    MOD 5/1: (sprites) 12 x AM27C010 EPROM, 2 x GAL16V8 (5148, 5248).
    MOD 51/1: 4 x AM2149-35DC RAM, 2 x UM2148 RAM, 82S129N PROM P0502, PAL16R6A P0503.
    MOD 7/4: 2 x 84256A-10L RAM, 3 x GAL16V8 (7348, 7448, 75FLV), 3 x GAL20V8 (7148, 7248, 7648).
    MOD 8/2: (gfx) 8 x EPROM (KA 814, 815, 821, 822, 829, 830, 836, 837).
    MOD 6/1: (CPU) TS68000CP12, 24 MHz xtal, 4 x 27C010 EPROM, 2 x 84256A-10L RAM,
             2 x GAL16V8 (606, 648).
    SYSTEM 2: (sound) Z0840006PSC, 28 MHz xtal, 16 MHz xtal, 27C512 and 27C101 EPROMs, YM3812,
              OKI M5205, CXK5814P-35L and UM6116K-3L RAMs, 2 x GAL16V8 (9148, 9348), 1 x GAL20V8 (9248).
*/

/*
    Splash (Modular System)

    Gaelco's Modular System version of Splash. The cage has these boards:

    MOD 6/1    - CPU board: TS68000CP12, 20 MHz XTAL, EPROMs SP 608A (IC8) and SP 617A (IC17), two
                 MS62256L-10 RAMs, four empty EPROM sockets, GALs 6FL (IC7) and 605 (IC13).
    COMP MOD-C - Background board: Z0840006PSC, 12 MHz XTAL, EPROMs SP (27C040) and C3 to C7 (M27C4001),
                 a M5M51008BP-70L RAM for the 512 x 256 bitmap and GAL C50 (IC10). Its Z80 draws the bitmap
                 from the commands the 68000 leaves at 0x400004.
    MOD 7/4    - Tilemap board: two 84256A-10L RAMs, GALs 7150, 7250, 7350, 7450, 7550 and 7650.
    MOD 8/2    - ROM board of the MOD 7/4 board: EPROMs SP 815, 822, 830 and 837 for the 8x8 front layer and
                 SP 811, 818, 826 and 833 for the 16x16 middle one; the sockets of the background layer are
                 empty.
    MOD 51/3   - Sprite board: PROM 502 (IC10) and GAL 503 (IC46). Its EPROM sockets are empty: a MOD 5/1
                 ("MODULAR SYSTEM 2") board on top holds EPROMs SP 503 to SP 525 and GALs 5150 and 5250.
    MOD 9/2    - "SYSTEM 2" sound, I/O and video timing board: Z80B, YM3812, Y3014B, M5205 with a 384 kHz
                 resonator, 28 MHz and 16 MHz XTALs, the sound EPROM at IC6 (IC11 is empty), GALs 9150, 9250
                 and 9350, two banks of 8 DIP switches.

    The operator card gives the DIP switches with switch n on bit n - 1 of each bank, as the program reads
    them, except that it swaps 2 and 3 lives. The game takes two buttons for each player, PULS 1 and 3 for
    player 1 and PULS 4 and 6 for player 2 on the connector.
*/

/*
    World Rally (Modular System).

    This is neither a clone nor a bootleg, but the original prototype for Gaelco World Rally, that
    was originally developed using the Modular System.

    This Modular System seems like a development unit, labeled PDS (Programmers Development System).

    For this game the Modular System cage contains 7 main boards and 1 small sub-board.

    MOD 5/1: (sprites) 8 x EPROM, 2 x GAL16V8
    MOD 51/1: 1 x PROM, 1 x PAL16R6, logic.
    MOD 7/3: 2 x CXK58256PM-10 RAM, 3 x GAL16V8, 2 x GAL20V8
    MOD 8/2: (gfx) 20 x EPROM.
    MOD 6-ESP/2: (CPU) MC68000P10, 20 MHz xtal, 10 x EPROM, 2 x GAL16V8.
    AUD-OKI: (aux sound, clearly a development PCB) OKI M6295, 1 MHz xtal, 1 x GAL16V8.
    SYSTEM 2: (sound) 1 x EPROM, NEC D780C-2, 28 MHz xtal, 16 MHz xtal, 1 x OKI5205, 384 kHz osc,
              1 x GAL16V8, 1xGAL20V8, 1 x 5A12 (common rebadge for Yamaha YM3014/YM3812) on a
              socket intended for a YB2151/AY2203 (and another empty YB2151/AY2203 socket).
    VOLANTE MODULAR: (small sub-board) Logic for the driving wheel.
*/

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
#include "cpu/z80/z80.h"
#include "sound/okim6295.h"

#include "screen.h"
#include "speaker.h"


namespace {

// the MOD 7 tilemap board with its MOD 8/2 ROM board, the MOD 51 sprite board and the MOD 9/2 board
class gaelco_ms_state : public driver_device
{
protected:
	gaelco_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_screen(*this, "screen"),
		m_gfxdecode(*this, "gfxdecode"),
		m_mod51(*this, "mod51"),
		m_mod7(*this, "mod7"),
		m_mod9(*this, "mod9"),
		m_spriteram(*this, "spriteram", 0x800, ENDIANNESS_BIG),
		m_mod8(*this, "mod8")
	{ }

	required_device<cpu_device> m_maincpu;
	required_device<screen_device> m_screen;
	required_device<gfxdecode_device> m_gfxdecode;
	required_device<gaelco_ms_mod51_device> m_mod51;
	required_device<gaelco_ms_mod7_device> m_mod7;
	required_device<gaelco_ms_mod9_device> m_mod9;
	memory_share_creator<u16> m_spriteram;

	void cage(machine_config &config) ATTR_COLD;

private:
	required_device<gaelco_ms_mod8_device> m_mod8;

	u8 sprite_byte(offs_t offset) const { return m_spriteram[offset >> 1] >> (BIT(offset, 0) ? 0 : 8); }
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	// the sprite board pulls IC9 pin 15 low for a sprite pixel and gives colour bit 3 as its priority line on pin 18,
	// assumed on Splash and Xor World from World Rally (same MOD 5/1 GALs)
	u32 ic9_cage(bool sprite, u8 color, u32) { return sprite ? ((1U << 15) | (BIT(color, 3) ? 0 : (1U << 18))) : 0; }
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
};


// a CPU board with an address decoder GAL: MOD 6/1, or Iron Balls' MOD 6-ESP
class gaelco_ms_mod6_state : public gaelco_ms_state
{
public:
	gaelco_ms_mod6_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco_ms_state(mconfig, type, tag),
		m_mod6(*this, "mod6")
	{ }

	void bigkarnkm(machine_config &config) ATTR_COLD;
	void xorworldm(machine_config &config) ATTR_COLD;

protected:
	required_device<gaelco_ms_mod61_decoder_device> m_mod6;

	void cpu_board(machine_config &config, const XTAL &clock) ATTR_COLD;

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;

private:
	// Big Karnak's sprite board keeps the priority line on pin 18 high: the bushes and rocks cover every sprite, as in
	// the original game
	u32 bigkarnkm_ic9_cage(bool sprite, u8, u32) { return sprite ? (1U << 15) : 0; }
};


// the Z80 of the COMP MOD-C board draws a bitmap that takes the place of tile layer 2
class splash_ms_state : public gaelco_ms_mod6_state
{
public:
	splash_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco_ms_mod6_state(mconfig, type, tag),
		m_subcpu(*this, "subcpu"),
		m_bitmapram(*this, "bitmapram", 0x20000, ENDIANNESS_LITTLE),
		m_bgdata(*this, "subcpu"),
		m_subram(*this, "subram"),
		m_subrom(*this, "subrom")
	{ }

	void splashm(machine_config &config) ATTR_COLD;

protected:
	virtual void machine_start() override ATTR_COLD;
	virtual void machine_reset() override ATTR_COLD;
	virtual void video_start() override ATTR_COLD;

private:
	required_device<cpu_device> m_subcpu;
	memory_share_creator<u8> m_bitmapram;
	required_region_ptr<u8> m_bgdata;
	required_memory_bank m_subram;
	required_memory_bank m_subrom;

	bitmap_ind16 m_background;
	u8 m_subcmd = 0;

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;
	void sub_map(address_map &map) ATTR_COLD;
	void sub_portmap(address_map &map) ATTR_COLD;

	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	u8 frommain_command_r();
	void to_subcpu_0x400004_w(offs_t offset, u16 data, u16 mem_mask = ~0);
	void sub_rambankselect_w(u8 data);
	void sub_rombankselect_w(u8 data);
};


// a development CPU board, the AUD-OKI sound board and the VOLANTE MODULAR wheel board
class wrally_ms_state : public gaelco_ms_state
{
public:
	wrally_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco_ms_state(mconfig, type, tag),
		m_prgbank(*this, "prgbank"),
		m_okibank(*this, "okibank"),
		m_oki(*this, "oki"),
		m_wheel(*this, "WHEEL")
	{ }

	void wrallym(machine_config &config) ATTR_COLD;

protected:
	virtual void machine_start() override ATTR_COLD;

private:
	required_memory_bank m_prgbank;
	required_memory_bank m_okibank;
	required_device<okim6295_device> m_oki;
	required_ioport m_wheel;

	void wrallym_map(address_map &map) ATTR_COLD;
	void oki_map(address_map &map) ATTR_COLD;

	void okim6295_bankswitch_w(u8 data);
};


// a development CPU board with program RAM; the sprite list has A9 and A10 swapped and other attribute bits
class ironball_ms_state : public gaelco_ms_mod6_state
{
public:
	ironball_ms_state(const machine_config &mconfig, device_type type, const char *tag) :
		gaelco_ms_mod6_state(mconfig, type, tag),
		m_program_ram(*this, "program_ram", 0x20000, ENDIANNESS_BIG)
	{ }

	void ironballm(machine_config &config) ATTR_COLD;

private:
	memory_share_creator<u16> m_program_ram;

	void mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines) ATTR_COLD;

	u8 sprite_byte(offs_t offset) const;
	void sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8);
	// the sprite board pulls IC9 pin 15 low for a sprite pixel; its priority line on pin 18 is kept low
	u32 ic9_cage(bool sprite, u8, u32) { return sprite ? ((1U << 15) | (1U << 18)) : 0; }
};


void gaelco_ms_state::sprite_cb(u8 attr, u8 color, u32 &code, u32 &palette, bool &flipx, bool &flipy, bool &x8)
{
	// code bits 8-13 in attribute bits 0-5, flip X in bit 6, flip Y in bit 7 and X bit 8 in colour byte bit 7
	code |= (attr & 0x3f) << 8;
	flipx = BIT(attr, 6);
	flipy = BIT(attr, 7);
	x8 = BIT(color, 7);
}

u32 gaelco_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	m_mod51->draw(m_mod7->sprite_bitmap(cliprect), cliprect, *m_gfxdecode->gfx(0));
	m_mod7->mix(bitmap, cliprect, m_gfxdecode->gfx(0)->colorbase());

	return 0;
}

void gaelco_ms_mod6_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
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

	// MOD 7 RAM areas 0-2, pin 12 is A12; pages that no board uses get area 1 with pin 12 high, which the paint dripping
	// of Splash's demo writes at 0x8f000
	case 0xb:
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


void splash_ms_state::machine_start()
{
	m_subram->configure_entries(0, 8, &m_bitmapram[0], 0x4000);
	m_subrom->configure_entries(0, 0x80, &m_bgdata[0], 0x8000);

	save_item(NAME(m_subcmd));
}

void splash_ms_state::machine_reset()
{
	m_subcmd = 0;
	m_subram->set_entry(0);
	m_subrom->set_entry(0);
}

void splash_ms_state::video_start()
{
	m_screen->register_screen_bitmap(m_background);
}

u32 splash_ms_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	// the pixels of the background board take the place of layer 2
	for (int y = cliprect.top(); y <= cliprect.bottom(); y++)
	{
		u16 *const dst = &m_background.pix(y);

		for (int x = cliprect.left(); x <= cliprect.right(); x++)
			dst[x] = m_bitmapram[(y * 512) + x] + 0x100;
	}

	m_mod51->draw(m_mod7->sprite_bitmap(cliprect), cliprect, *m_gfxdecode->gfx(0));
	m_mod7->mix(bitmap, cliprect, m_gfxdecode->gfx(0)->colorbase(), &m_background);

	return 0;
}

void splash_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	gaelco_ms_mod6_state::mod6_install(space, start, end, select, lines);

	// the command latch of the COMP MOD-C board, at A1-A3 = 2 of the MOD 9/2 area
	if (select == 0xf)
		space.install_write_handler(start + 0x004, start + 0x005, 0, 0xff0, 0, write16s_delegate(*this, FUNC(splash_ms_state::to_subcpu_0x400004_w)));
}

u8 splash_ms_state::frommain_command_r()
{
	return m_subcmd;
}

void splash_ms_state::to_subcpu_0x400004_w(offs_t offset, u16 data, u16 mem_mask)
{
	// no IRQ, subcpu just polls this
	m_subcmd = data;
}

void splash_ms_state::sub_rambankselect_w(u8 data)
{
	m_subram->set_entry(data & 0x7);
}

void splash_ms_state::sub_rombankselect_w(u8 data)
{
	m_subrom->set_entry(data & 0x7f);
}

void splash_ms_state::sub_map(address_map &map)
{
	map(0x0000, 0x0fff).rom();
	map(0x4000, 0x7fff).bankrw(m_subram);
	map(0x8000, 0xffff).bankr(m_subrom);
}

void splash_ms_state::sub_portmap(address_map &map)
{
	map.global_mask(0xff);
	map(0x01, 0x01).w(FUNC(splash_ms_state::sub_rambankselect_w)); // banking for 0x4000-0x7fff RAM
	map(0x02, 0x02).w(FUNC(splash_ms_state::sub_rombankselect_w)); // banking for 0x8000-0xffff ROM

	map(0x03, 0x03).r(FUNC(splash_ms_state::frommain_command_r));
}


void wrally_ms_state::machine_start()
{
	m_prgbank->configure_entry(0, memregion("maincpu")->base());
	m_prgbank->configure_entry(1, memregion("maincpu")->base() + 0x100000);
	m_prgbank->set_entry(0);
	//m_prgbank->set_entry(1); // the PDS ROMs instead: another build, which doesn't run with z1-z3

	m_okibank->configure_entries(0, 16, memregion("oki")->base(), 0x10000);
}

void wrally_ms_state::okim6295_bankswitch_w(u8 data)
{
	m_okibank->set_entry(data & 0x0f);
}

void wrally_ms_state::wrallym_map(address_map &map)
{
	map(0x000000, 0x01ffff).bankr(m_prgbank);
	map(0x020000, 0x0fffff).rom().region("maincpu", 0x20000).nopw(); // the sprite hiding loop at 0x3e84 can run past the start of the sprite list

	map(0x100000, 0x1007ff).ram().share(m_spriteram);

	map(0x200000, 0x200fff).rw(m_mod9, FUNC(gaelco_ms_mod9_device_base::palette_r), FUNC(gaelco_ms_mod9_device_base::palette_w));

	map(0x300000, 0x301fff).rw(m_mod7, FUNC(gaelco_ms_mod7_device::ram_r<0>), FUNC(gaelco_ms_mod7_device::ram_w<0>));
	map(0x340000, 0x341fff).rw(m_mod7, FUNC(gaelco_ms_mod7_device::ram_r<1>), FUNC(gaelco_ms_mod7_device::ram_w<1>));
	map(0x380000, 0x381fff).rw(m_mod7, FUNC(gaelco_ms_mod7_device::ram_r<2>), FUNC(gaelco_ms_mod7_device::ram_w<2>));
	// the tile block copy at 0xd252 doesn't clip: a block from column 61 of the last row puts a tile at 0x382000

	// registers 4 and 5 only get their boot values, 0x8000 and 0
	map(0x3c0000, 0x3c000f).rw(m_mod7, FUNC(gaelco_ms_mod7_device::regs_r), FUNC(gaelco_ms_mod7_device::regs_w));

	map(0x400000, 0x40000f).rw(m_mod9, FUNC(gaelco_ms_mod9_device_base::io16_r), FUNC(gaelco_ms_mod9_device_base::io16_w));
	// the 8-bit position counter of the wheel on the VOLANTE MODULAR board, at a select the MOD 9/2 leaves free
	map(0x400004, 0x400005).lr16(NAME([this] () -> u16 { return m_wheel->read() * 0x0101; }));

	map(0x600081, 0x600081).mirror(0x100).rw(m_oki, FUNC(okim6295_device::read), FUNC(okim6295_device::write));
	map(0x600101, 0x600101).w(FUNC(wrally_ms_state::okim6295_bankswitch_w));
	map(0xff0000, 0xffffff).ram();
}

void wrally_ms_state::oki_map(address_map &map)
{
	map(0x00000, 0x2ffff).rom();
	map(0x30000, 0x3ffff).bankr(m_okibank);
}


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

void ironball_ms_state::mod6_install(address_space_installer &space, offs_t start, offs_t end, u8 select, u8 lines)
{
	gaelco_ms_mod6_state::mod6_install(space, start, end, select, lines);

	// program RAM sockets, A16 and A17 from the decoder; their size is unknown, 128 KB holds the copy
	if (select == 0x6)
		space.install_ram(start, end, &m_program_ram[((BIT(lines, 0) << 16) | (start & 0xffff)) >> 1]);
}


static INPUT_PORTS_START( xorworldm )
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

static INPUT_PORTS_START( bigkarnkm )
	PORT_INCLUDE( gaelco_ms_mod9 )

	// on the MOD 9/2 board
	PORT_START("DSW1")
	PORT_DIPNAME( 0x000f, 0x000f, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:1,2,3,4")
	PORT_DIPSETTING(      0x0007, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(      0x0008, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(      0x0009, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(      0x000f, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(      0x0006, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(      0x000e, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(      0x000d, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(      0x000c, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(      0x000b, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(      0x000a, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(      0x0000, "Free Play (if Coin B too)" )
	PORT_DIPNAME( 0x00f0, 0x00f0, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:5,6,7,8")
	PORT_DIPSETTING(      0x0070, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(      0x0090, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(      0x00f0, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(      0x0060, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(      0x00e0, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(      0x00d0, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(      0x00c0, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(      0x00b0, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(      0x00a0, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(      0x0000, "Free Play (if Coin A too)" )

	PORT_START("DSW2")
	PORT_DIPNAME( 0x0007, 0x0006, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:1,2,3")
	PORT_DIPSETTING(      0x0007, "0" )
	PORT_DIPSETTING(      0x0006, "1" )
	PORT_DIPSETTING(      0x0005, "2" )
	PORT_DIPSETTING(      0x0004, "3" )
	PORT_DIPSETTING(      0x0003, "4" )
	PORT_DIPSETTING(      0x0002, "5" )
	PORT_DIPSETTING(      0x0001, "6" )
	PORT_DIPSETTING(      0x0000, "7" )
	PORT_DIPNAME( 0x0018, 0x0008, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW2:4,5")
	PORT_DIPSETTING(      0x0018, "1" )
	PORT_DIPSETTING(      0x0010, "2" )
	PORT_DIPSETTING(      0x0008, "3" )
	PORT_DIPSETTING(      0x0000, "4" )
	PORT_DIPNAME( 0x0020, 0x0000, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:6")
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, "Impact" ) PORT_DIPLOCATION("SW2:7")
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( On ) )
	PORT_SERVICE_DIPLOC(  0x0080, IP_ACTIVE_LOW, "SW2:8" )
INPUT_PORTS_END

static INPUT_PORTS_START( splashm )
	PORT_INCLUDE( gaelco_ms_mod9 )

	// on the MOD 9/2 board
	PORT_START("DSW1")
	PORT_DIPUNUSED_DIPLOC( 0x01, 0x01, "SW1:1" )
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x02, "SW1:2" )
	PORT_DIPNAME( 0x1c, 0x1c, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:3,4,5")
	PORT_DIPSETTING(    0x00, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x1c, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x14, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x18, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 1C_6C ) )
	PORT_DIPNAME( 0xe0, 0xe0, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:6,7,8")
	PORT_DIPSETTING(    0x00, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x80, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0xe0, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x60, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0xa0, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0xc0, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x40, DEF_STR( 1C_6C ) )

	PORT_START("DSW2")
	PORT_DIPNAME( 0x01, 0x01, DEF_STR( Demo_Sounds ) ) PORT_DIPLOCATION("SW2:1")
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x01, DEF_STR( On ) )
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x02, "SW2:2" )
	PORT_SERVICE_DIPLOC( 0x04, IP_ACTIVE_LOW, "SW2:3" )
	PORT_DIPUNUSED_DIPLOC( 0x08, 0x08, "SW2:4" )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:5,6")
	PORT_DIPSETTING(    0x10, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x30, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Hardest ) )
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Lives ) ) PORT_DIPLOCATION("SW2:7,8")
	PORT_DIPSETTING(    0x40, "1" )
	PORT_DIPSETTING(    0x80, "2" )
	PORT_DIPSETTING(    0xc0, "3" )
	PORT_DIPSETTING(    0x00, DEF_STR( Free_Play ) )
INPUT_PORTS_END

static INPUT_PORTS_START( wrallym )
	PORT_INCLUDE( gaelco_ms_mod9 )

	// on the MOD 9/2 board
	PORT_START("DSW1")
	PORT_DIPUNUSED_DIPLOC( 0x01, 0x01, "SW1:1" )
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x02, "SW1:2" )
	PORT_DIPNAME( 0x1c, 0x1c, DEF_STR( Coin_B ) ) PORT_DIPLOCATION("SW1:3,4,5")
	PORT_DIPSETTING(    0x08, DEF_STR( 6C_1C ) )
	PORT_DIPSETTING(    0x18, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x14, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 3C_2C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_3C ) )
	PORT_DIPSETTING(    0x1c, DEF_STR( 1C_1C ) )
	PORT_DIPNAME( 0xe0, 0xe0, DEF_STR( Coin_A ) ) PORT_DIPLOCATION("SW1:6,7,8")
	PORT_DIPSETTING(    0xe0, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 3C_4C ) )
	PORT_DIPSETTING(    0x80, DEF_STR( 2C_3C ) )
	PORT_DIPSETTING(    0x60, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0xa0, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0xc0, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x40, DEF_STR( 1C_6C ) )

	PORT_START("DSW2")
	PORT_SERVICE_DIPLOC( 0x01, IP_ACTIVE_LOW, "SW2:1" )
	PORT_DIPUNUSED_DIPLOC( 0x02, 0x02, "SW2:2" )
	PORT_DIPUNUSED_DIPLOC( 0x04, 0x04, "SW2:3" )
	PORT_DIPUNUSED_DIPLOC( 0x08, 0x08, "SW2:4" )
	PORT_DIPUNUSED_DIPLOC( 0x10, 0x10, "SW2:5" )
	PORT_DIPNAME( 0x20, 0x00, "Control Type" ) PORT_DIPLOCATION("SW2:6")
	PORT_DIPSETTING(    0x20, "Wheel" )
	PORT_DIPSETTING(    0x00, "Joystick" )
	// the level the difficulty starts from, which the game raises as it goes on; the same four levels as the original game
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Difficulty ) ) PORT_DIPLOCATION("SW2:7,8")
	PORT_DIPSETTING(    0x00, DEF_STR( Easy ) )
	PORT_DIPSETTING(    0x40, DEF_STR( Normal ) )
	PORT_DIPSETTING(    0x80, DEF_STR( Hard ) )
	PORT_DIPSETTING(    0xc0, DEF_STR( Hardest ) )

	// on the VOLANTE MODULAR board; the program takes the counter going down for a right turn
	PORT_START("WHEEL")
	PORT_BIT( 0xff, 0x00, IPT_DIAL ) PORT_SENSITIVITY(70) PORT_KEYDELTA(10) PORT_REVERSE PORT_CONDITION("DSW2", 0x20, EQUALS, 0x20)
INPUT_PORTS_END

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

static GFXDECODE_START( gfx_gaelco_ms )
	GFXDECODE_ENTRY( "sprites", 0, tiles16x16x4_layout, 0x200, 16 )
GFXDECODE_END

static GFXDECODE_START( gfx_bigkarnkm )
	GFXDECODE_ENTRY( "sprites", 0, tiles16x16x4_layout, 0x200, 32 )
GFXDECODE_END


void gaelco_ms_state::cage(machine_config &config)
{
	// video hardware
	SCREEN(config, m_screen);
	m_screen->set_raw(28_MHz_XTAL / 4, 464, 0, 384, 264, 0, 240); // the timing of the 9250 GAL on the MOD 9/2 board
	m_screen->set_screen_update(FUNC(gaelco_ms_state::screen_update));
	m_screen->set_palette(m_mod9);

	GFXDECODE(config, m_gfxdecode, m_mod9, gfx_gaelco_ms);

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
	m_mod7->set_ic9_cage(FUNC(gaelco_ms_state::ic9_cage));

	GAELCO_MS_MOD8(config, m_mod8).set_palette(m_mod9);

	GAELCO_MS_MOD51(config, m_mod51);
	m_mod51->set_timing(m_mod9);
	m_mod51->set_list(256, 0x400, true);
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(gaelco_ms_state::sprite_cb));
}

void gaelco_ms_mod6_state::cpu_board(machine_config &config, const XTAL &clock)
{
	M68000(config, m_maincpu, clock);

	GAELCO_MS_MOD61_DECODER(config, m_mod6);
	m_mod6->set_space(m_maincpu, AS_PROGRAM);
	m_mod6->set_rom("maincpu");
	m_mod6->set_install_callback(FUNC(gaelco_ms_mod6_state::mod6_install));
}

void gaelco_ms_mod6_state::xorworldm(machine_config &config)
{
	cpu_board(config, 20_MHz_XTAL / 2);
	m_mod6->set_eproms(5, 0x00000, 0x20000);

	cage(config);
	m_screen->set_raw(28_MHz_XTAL / 4, 448, 0, 320, 264, 0, 240); // the timing of Big Karnak's 9248 GAL
}

void gaelco_ms_mod6_state::bigkarnkm(machine_config &config)
{
	cpu_board(config, 12_MHz_XTAL);
	m_mod6->set_eproms(5, 0x00000, 0x40000);
	m_mod6->set_eproms(6, 0x40000, 0x40000);

	cage(config);
	m_mod9->irq_callback().set_inputline(m_maincpu, 6);
	m_screen->set_raw(28_MHz_XTAL / 4, 448, 0, 320, 264, 0, 240); // the timing of the 9248 GAL
	m_gfxdecode->set_info(gfx_bigkarnkm);
	m_mod7->set_ic9_cage(FUNC(gaelco_ms_mod6_state::bigkarnkm_ic9_cage));
}

void splash_ms_state::splashm(machine_config &config)
{
	cpu_board(config, 20_MHz_XTAL / 2); // divider not verified
	m_mod6->set_eproms(5, 0x00000, 0x40000);
	m_mod6->set_install_callback(FUNC(splash_ms_state::mod6_install));

	Z80(config, m_subcpu, 12_MHz_XTAL / 2); // divider not verified
	m_subcpu->set_addrmap(AS_PROGRAM, &splash_ms_state::sub_map);
	m_subcpu->set_addrmap(AS_IO, &splash_ms_state::sub_portmap);

	cage(config);
	m_screen->set_screen_update(FUNC(splash_ms_state::screen_update));
	m_mod51->set_list(128, 0x200, true);
}

void wrally_ms_state::wrallym(machine_config &config)
{
	M68000(config, m_maincpu, 20_MHz_XTAL / 2);
	m_maincpu->set_addrmap(AS_PROGRAM, &wrally_ms_state::wrallym_map);

	// the MOD 9/2 board runs Splash's sound program, and the game sends it no commands: the sounds come from the AUD-OKI
	// board
	cage(config);

	// the original game's samples and banking, except banks 9 and 11 and four phrases
	OKIM6295(config, m_oki, 1_MHz_XTAL, okim6295_device::PIN7_HIGH); // PIN 7 seems like it's not connected to anything at all
	m_oki->set_addrmap(0, &wrally_ms_state::oki_map);
	m_oki->add_route(ALL_OUTPUTS, "mono", 0.7);
}

void ironball_ms_state::ironballm(machine_config &config)
{
	cpu_board(config, 24_MHz_XTAL / 2); // divider not verified
	m_mod6->set_eproms(5, 0x00000, 0x20000);
	m_mod6->set_install_callback(FUNC(ironball_ms_state::mod6_install));

	cage(config);
	m_mod7->set_ic9_cage(FUNC(ironball_ms_state::ic9_cage));
	m_mod51->list_r().set([this] (offs_t offset) -> u8 { return sprite_byte(offset); });
	m_mod51->set_sprite_callback(FUNC(ironball_ms_state::sprite_cb));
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

ROM_START( bigkarnkm )
	ROM_REGION( 0x080000, "maincpu", 0 )    // 68000 code
	ROM_LOAD16_BYTE( "cpu_ka_6.ic8",  0x000001, 0x020000, CRC(ab71c1d3) SHA1(3174f1c68e4aa5b6053b118da1fed1f4001193b0) )
	ROM_LOAD16_BYTE( "cpu_ka_6.ic17", 0x000000, 0x020000, CRC(9f5c0dac) SHA1(a8089f58e34d7ba581303f7cf819297d21867a6a) )
	ROM_LOAD16_BYTE( "cpu_ka_6.ic11", 0x040001, 0x020000, CRC(30674ef3) SHA1(d1b29337068ed7323c104a48de593c9ac4668e66) )
	ROM_LOAD16_BYTE( "cpu_ka_6.ic20", 0x040000, 0x020000, CRC(332d6dea) SHA1(cd7e402642f57c12cb7405c49b75bfaa0d104421) )

	ROM_REGION( 0x117, "mod6", 0 ) // on MOD 6/1 board, address decoder
	ROM_LOAD( "cpu_648_gal16v8-25ln.ic7", 0x000, 0x117, CRC(4b415042) SHA1(4804558a5f5459d5f880fd1979c7fce8d5486beb) )

	ROM_REGION( 0x30000, "mod9", 0 ) // on MOD 9/2 board, sound program and samples
	ROM_LOAD( "snd_ka.ic6",           0x000000, 0x010000, CRC(48a66be8) SHA1(0ca8e4ef5b5e257d56afda6946c5f2a0712917a3) )
	ROM_LOAD( "snd_ka.ic11",          0x010000, 0x020000, CRC(8e53a6b8) SHA1(5082bbcb042216a6d58c654a52c98d75df700ac8) )

	ROM_REGION( 0x200000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT ) // on the MOD 5/1 board, code bits 12-13 select the sockets: bank 0 (IC3, IC12, IC18, IC24) is empty
	ROM_LOAD32_BYTE( "5_ka.ic4",      0x080003, 0x020000, CRC(2bee07ea) SHA1(afd8769955314768db894e4e98f65422fc0dbb4f) )
	ROM_LOAD32_BYTE( "5_ka.ic13",     0x080002, 0x020000, CRC(d55e3024) SHA1(71c84a76b08f8983f65ac4b99430eeb30dc3f8ea) )
	ROM_LOAD32_BYTE( "5_ka.ic19",     0x080001, 0x020000, CRC(fc682c21) SHA1(c3fa9907fbe276bc4b74b79dda52713e702e441c) )
	ROM_LOAD32_BYTE( "5_ka.ic25",     0x080000, 0x020000, CRC(1157b739) SHA1(fdea10f808f258409e19e41dedfb3d4699e7daa2) )

	ROM_LOAD32_BYTE( "5_ka.ic5",      0x100003, 0x020000, CRC(507056f7) SHA1(e754c803f85862a37d2a48be6554ff5bc4128b4d) )
	ROM_LOAD32_BYTE( "5_ka.ic14",     0x100002, 0x020000, CRC(ef936e76) SHA1(ed93b04a45c38c0fa7333f182beba33fafe17f38) )
	ROM_LOAD32_BYTE( "5_ka.ic20",     0x100001, 0x020000, CRC(38854cd6) SHA1(b32efc1c621a9d8559c294f7431c219a05a37db6) )
	ROM_LOAD32_BYTE( "5_ka.ic26",     0x100000, 0x020000, CRC(3f63c4ed) SHA1(e0dd3ec27e7aa0b7db1587e83d20d1b9333ca405) )

	ROM_LOAD32_BYTE( "5_ka.ic6",      0x180003, 0x020000, CRC(2fdbc484) SHA1(6e8ac1a8bde8189b7ebf32c59185425c512ab911) )
	ROM_LOAD32_BYTE( "5_ka.ic15",     0x180002, 0x020000, CRC(802128e4) SHA1(20cfdf28aa7ada404ceca236c6eb554dcaa8e633) )
	ROM_LOAD32_BYTE( "5_ka.ic21",     0x180001, 0x020000, CRC(5ccc0f99) SHA1(ae2b2d4b2aa77a099ad2711032e6a05ab52789b9) )
	ROM_LOAD32_BYTE( "5_ka.ic27",     0x180000, 0x020000, CRC(55509d96) SHA1(ddd064695ca7e8c2377f13484e385bf7ea7df610) )

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on MOD 7/4 board
	ROM_LOAD( "7_7148_gal20v8-25lp.ic7",    0x000, 0x157, CRC(74d831ce) SHA1(ad27b516f188a20241791d4c40db8d2f7688469c) )
	ROM_LOAD( "7_7448_gal16v8-25hb1.ic9",   0x200, 0x117, CRC(e3733d5e) SHA1(a19613fc4ccefb0fe8ce0d403b55e48295bfef9c) )
	ROM_LOAD( "7_7648_gal20v8-25lp.ic44",   0x400, 0x157, CRC(e4f67764) SHA1(93e28584a0acac4c9cb5e6844e6caa316407c91b) )
	ROM_LOAD( "7_7248_gal20v8-25lp.ic54",   0x600, 0x157, CRC(77d7ba3b) SHA1(3653b5405b42f16c9250bc371a313f0a0bfacf68) )
	ROM_LOAD( "7_7348_gal16v8-25hb1.ic55",  0x800, 0x117, CRC(64b5ff93) SHA1(99c54950c1f4dbe541205cd32a494f4c4f630767) )
	ROM_LOAD( "7_75flv_gal16v8-25hb1.ic59", 0xa00, 0x117, CRC(b3e2f5c5) SHA1(d03fbcb28818c8a29ed42369ce4a6734f2a87b4f) )

	ROM_REGION( 0x380000, "mod8", ROMREGION_ERASEFF ) // on MOD 8/2 board
	ROM_LOAD32_BYTE( "8_ka_837.ic37", 0x000000, 0x020000, CRC(f475eaa7) SHA1(8e5c7f0231d7f84bc377b756b99d055a4791e3bf) )
	ROM_LOAD32_BYTE( "8_ka_830.ic30", 0x000001, 0x020000, CRC(9904ae87) SHA1(5df3b35185c53a64c0647d297a19b9c013a3b3c2) )
	ROM_LOAD32_BYTE( "8_ka_822.ic22", 0x000002, 0x020000, CRC(12fc89c0) SHA1(883144d0c453cd8f829b2209d9a8028b7f87d0d5) )
	ROM_LOAD32_BYTE( "8_ka_815.ic15", 0x000003, 0x020000, CRC(59d79b33) SHA1(70b9c60a72e517ac70f807c918f0ad4dd6c98f98) )
	ROM_LOAD32_BYTE( "8_ka_836.ic36", 0x080000, 0x020000, CRC(43de75db) SHA1(419e7702d17c52365addb8bfda582e916762ead5) )
	ROM_LOAD32_BYTE( "8_ka_829.ic29", 0x080001, 0x020000, CRC(8c5df0ec) SHA1(15a5b847d6d035f27300435a03bd254dd9b3f99c) )
	ROM_LOAD32_BYTE( "8_ka_821.ic21", 0x080002, 0x020000, CRC(90c1d93e) SHA1(581a1e2f30e8b467c8d8f5c8e528c78c0c3904f2) )
	ROM_LOAD32_BYTE( "8_ka_814.ic14", 0x080003, 0x020000, CRC(50e6cab6) SHA1(5af8b27f35a59611484ea35a2883b1e59d5c7517) )

	ROM_REGION( 0x157, "mod9:timing", 0 ) // on MOD 9/2 board
	ROM_LOAD( "snd_9248_gal20v8-25lp.ic18", 0x000, 0x157, CRC(13123ce6) SHA1(85b012d706021963899ad3bc6d29fbe50d8433ab) )

	ROM_REGION( 0x117, "plds", 0 )
	ROM_LOAD( "51_p0503_pal16r6acn.ic46",     0x000, 0x104, CRC(07eb86d2) SHA1(482eb325df5bc60353bac85412cf45429cd03c6d) ) // matches one of the Euro League Modular System PALs
	ROM_LOAD( "5_5148_gal16v8-25lnc.ic9",     0x000, 0x117, CRC(86f8b803) SHA1(8dc5117344c95a81ec6f856e5063f521dc428f19) )
	ROM_LOAD( "5_5248_gal16v8-25lnc.ic8",     0x000, 0x117, CRC(fff0d91b) SHA1(e8e60087af4f4c1c53a63956c5ff8af917b1a293) )
	ROM_LOAD( "cpu_606_gal16v8-25hb1.ic13",   0x000, 0x117, CRC(6fc7e412) SHA1(b9512d597bb9cec765b8caf26a51e7e4ed5d07b3) )
	ROM_LOAD( "snd_9148_gal16v8-25hb1.ic42",  0x000, 0x117, CRC(65e89f3d) SHA1(58f392598094547896ed7871626282136f00a120) )
ROM_END

ROM_START( splashm )
	ROM_REGION( 0x40000, "maincpu", 0 ) // on the MOD 6/1 board
	ROM_LOAD16_BYTE( "cpu1_6-1_sp_608a.ic8",  0x00001, 0x20000, CRC(befdbaf0) SHA1(94efdeec1e1311317ffd0fe3d5fdbb02e151b985) )
	ROM_LOAD16_BYTE( "cpu1_6-1_sp_617a.ic17", 0x00000, 0x20000, CRC(080edb2b) SHA1(6104345bc72cd20051d66c04b97c9a365a88ec3f) )

	ROM_REGION( 0x117, "mod6", 0 ) // on the MOD 6/1 board, address decoder
	ROM_LOAD( "cpu1_6-1_6fl_gal16v8as.ic7", 0x000, 0x117, CRC(b80b8485) SHA1(ea7f6312877cef31c93a8e02270565bd511f4aaa) )

	ROM_REGION( 0x400000, "subcpu", ROMREGION_ERASE00 ) // on the COMP MOD-C board
	ROM_LOAD( "cpu2_c_sp_c2.ic2", 0x000000, 0x080000, CRC(3a0be09f) SHA1(83abc10ff2c810c8451f583700f140f569e5b6ee) )
	ROM_LOAD( "cpu2_c_sp_c3.ic3", 0x080000, 0x080000, CRC(c3dc5e9d) SHA1(ce5fb65935cfe225132242e058cd63fa33f9da63) )
	ROM_LOAD( "cpu2_c_sp_c4.ic4", 0x100000, 0x080000, CRC(4d7b643d) SHA1(40bdcf7eedddc3244cb41530d10009b23b7ac473) )
	ROM_LOAD( "cpu2_c_sp_c5.ic5", 0x180000, 0x080000, CRC(7ba31717) SHA1(000cf6ec261ac90efc3e4f2dbf6720a54fb3bbdb) )
	ROM_LOAD( "cpu2_c_sp_c6.ic6", 0x200000, 0x080000, CRC(994e8e16) SHA1(cbe7d9e192d0390b123f1b585a0463634f33b485) )
	ROM_LOAD( "cpu2_c_sp_c7.ic7", 0x280000, 0x080000, CRC(6ea0be42) SHA1(5cc45ef1f3c8f46e1e7b3ad3313d221a65fb0025) )

	ROM_REGION( 0x10000, "mod9", 0 ) // on MOD 9/2 board, sound program and samples
	ROM_LOAD( "snd_9-2_sp_916.ic6", 0x00000, 0x10000, CRC(5567fa22) SHA1(3993c733a0222ca292b60f409c78b45280a5fec6) )

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on the MOD 7/4 board
	ROM_LOAD( "7-4_7150_gal20v8as.ic7",  0x000, 0x157, CRC(b0644601) SHA1(8b0410006bdffe552ee27d027bdb5b3c642fe49c) )
	ROM_LOAD( "7-4_7450_gal16v8as.ic9",  0x200, 0x117, CRC(2634cce1) SHA1(e7ac65e24bae2973eb1ac914797e3b3140c267eb) )
	ROM_LOAD( "7-4_7650_gal20v8as.ic44", 0x400, 0x157, CRC(91030d03) SHA1(c30662f1b70ef0e92629824ac240d878cac64b5e) )
	ROM_LOAD( "7-4_7250_gal20v8as.ic54", 0x600, 0x157, CRC(e9ec1e9e) SHA1(90d74aa6e15a3bba93c8264baffc72545be1474f) )
	ROM_LOAD( "7-4_7350_gal16v8as.ic55", 0x800, 0x117, CRC(e112efd9) SHA1(8005da091200f2482c0ff5bf8f9c0fd2ab767fac) )
	ROM_LOAD( "7-4_7550_gal16v8as.ic59", 0xa00, 0x117, CRC(b3e2f5c5) SHA1(d03fbcb28818c8a29ed42369ce4a6734f2a87b4f) )

	ROM_REGION( 0x380000, "mod8", ROMREGION_ERASEFF ) // on the MOD 8/2 board
	ROM_LOAD32_BYTE( "8_sp_837.ic37", 0x000000, 0x10000, CRC(3b544131) SHA1(e7fd97cb24b84739f2481efb1d232f86df4a3d8d) ) // 1xxxxxxxxxxxxxxx = 0xFF
	ROM_RELOAD(                       0x040000, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_830.ic30", 0x000001, 0x10000, CRC(09bb675b) SHA1(49c41ccfce1b0077c430c6bb38bc858aeaf87fb8) ) // has some garbage in the blank space of the paired ROMs
	ROM_RELOAD(                       0x040001, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_822.ic22", 0x000002, 0x10000, CRC(621fcf26) SHA1(a7ff6b12fbbea1bba7c4a397a82ac2fb5c09558a) ) // 1xxxxxxxxxxxxxxx = 0xFF
	ROM_RELOAD(                       0x040002, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_815.ic15", 0x000003, 0x10000, CRC(5641b621) SHA1(e71df1ab5c9b2254495d99657477b52e8843d128) ) // 1xxxxxxxxxxxxxxx = 0xFF
	ROM_RELOAD(                       0x040003, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_833.ic33", 0x200000, 0x20000, CRC(8ac7cd1f) SHA1(aad88db9a82f417774f1d5eef830cc97c0d4b0de) ) // 111xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "8_sp_826.ic26", 0x200001, 0x20000, CRC(b7ec71d8) SHA1(3d4b62559c0ba688b94e605594f3e8e9f2cbefa2) ) // 111xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "8_sp_818.ic18", 0x200002, 0x20000, CRC(ae62a832) SHA1(f825a186e25a1c292aa6f880055341ec14373c0b) ) // 111xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "8_sp_811.ic11", 0x200003, 0x20000, CRC(02e474b4) SHA1(11446655cb73ec4961339fa4ee41200f8b2b81d3) ) // 111xxxxxxxxxxxxxx = 0xFF

	ROM_REGION( 0x080000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT ) // on the MOD 5/1 board
	ROM_LOAD32_BYTE( "5-1_sp_524.ic24", 0x00000, 0x10000, CRC(841c24c1) SHA1(70cb26033999f8184c51849e00bfcb2270f646e8) )
	ROM_LOAD32_BYTE( "5-1_sp_518.ic18", 0x00001, 0x10000, CRC(499cb813) SHA1(4d22e58530ff8a85b7ffc8ae1ab5986215986b49) )
	ROM_LOAD32_BYTE( "5-1_sp_512.ic12", 0x00002, 0x10000, CRC(8cb0b132) SHA1(894f84b6a8171ed8c22298ebf1303da020f747ee) )
	ROM_LOAD32_BYTE( "5-1_sp_503.ic3",  0x00003, 0x10000, CRC(ace09666) SHA1(d223718118b9912643d320832414df942e411e70) )
	ROM_LOAD32_BYTE( "5-1_sp_525.ic25", 0x40000, 0x10000, CRC(46bde779) SHA1(b4e1dd1952276c2d2a8f3c150d1ba2a1c2b738b7) ) // 11xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "5-1_sp_519.ic19", 0x40001, 0x10000, CRC(69cc9e06) SHA1(85e1495d01e6986f9cd88d6cdbef194c623be111) ) // 11xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "5-1_sp_513.ic13", 0x40002, 0x10000, CRC(2f7eeb33) SHA1(27b5eb0ce299931f9fb1831bb218a27b2b6c66d7) )
	ROM_LOAD32_BYTE( "5-1_sp_504.ic4",  0x40003, 0x10000, CRC(b6806390) SHA1(d95247bcd90bd7b7be355c267f023c19a9d60f66) ) // 11xxxxxxxxxxxxxx = 0xFF

	ROM_REGION( 0x157, "mod9:timing", 0 ) // on MOD 9/2 board
	ROM_LOAD( "snd_9-2_9250_gal20v8as.ic18", 0x000, 0x157, CRC(d123dec1) SHA1(e68b91467924d3f94aa0495feeeeeee273a8b443) )

	// the decoder GAL of the MOD 9/2 board (IC10, 9350) isn't dumped, assumed to be the same as on the other boards

	ROM_REGION( 0x117, "plds", 0 )
	ROM_LOAD( "5-1_5150_gal16v8as.ic9",      0x000, 0x117, CRC(0070e8b9) SHA1(8a3ef9445599dc88c001a919e01f47844eec81eb) )
	ROM_LOAD( "5-1_5250_gal16v8as.ic8",      0x000, 0x117, CRC(f3d686c9) SHA1(6bc1bd40f49663e776c0d40b2f146338a2057097) )
	ROM_LOAD( "51-3_503_gal16v8.ic46",       0x000, 0x117, CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) )
	ROM_LOAD( "cpu1_6-1_605_gal16v8as.ic13", 0x000, 0x117, CRC(45b8e164) SHA1(2e227ac5171ebf14e1d1f7214626ef4df0d5ae99) )
	ROM_LOAD( "cpu2_c_c50_gal16v8as.ic10",   0x000, 0x117, CRC(0ebc7cd7) SHA1(95f0cba1f588920634b5f09b85197474201d9aed) )
	ROM_LOAD( "snd_9-2_9150_gal16v8as.ic42", 0x000, 0x117, NO_DUMP )
ROM_END

ROM_START( splashma )
	ROM_REGION( 0x40000, "maincpu", 0 ) // on the MOD 6/1 board
	ROM_LOAD16_BYTE( "sp_608_27c010.bin", 0x00001, 0x20000, CRC(5367f36f) SHA1(fa42b4571bb14ce2f2adc681f1141fcffc9de757) )
	ROM_LOAD16_BYTE( "sp_617_27c010.bin", 0x00000, 0x20000, CRC(754c2d1a) SHA1(7f9417ad3009e7d2c4e9df618b24fd87a4233cbd) )

	ROM_REGION( 0x117, "mod6", 0 ) // on the MOD 6/1 board, address decoder
	ROM_LOAD( "cpu1_6-1_6fl_gal16v8as.ic7", 0x000, 0x117, CRC(b80b8485) SHA1(ea7f6312877cef31c93a8e02270565bd511f4aaa) )

	ROM_REGION( 0x400000, "subcpu", ROMREGION_ERASE00 ) // on the COMP MOD-C board
	ROM_LOAD( "sp_c2_20f4_27c4001.bin", 0x000000, 0x080000, CRC(3a0be09f) SHA1(83abc10ff2c810c8451f583700f140f569e5b6ee) )
	ROM_LOAD( "sp_c3_8edb_27c4001.bin", 0x080000, 0x080000, CRC(c3dc5e9d) SHA1(ce5fb65935cfe225132242e058cd63fa33f9da63) )
	ROM_LOAD( "sp_c4_9b95_27c4001.bin", 0x100000, 0x080000, CRC(4d7b643d) SHA1(40bdcf7eedddc3244cb41530d10009b23b7ac473) )
	ROM_LOAD( "sp_c5_5188_27c4001.bin", 0x180000, 0x080000, CRC(7ba31717) SHA1(000cf6ec261ac90efc3e4f2dbf6720a54fb3bbdb) )
	ROM_LOAD( "sp_c6_1a0f_27c4001.bin", 0x200000, 0x080000, CRC(994e8e16) SHA1(cbe7d9e192d0390b123f1b585a0463634f33b485) )
	ROM_LOAD( "sp_c7_08d7_27c4001.bin", 0x280000, 0x080000, CRC(b5a729a5) SHA1(7e8c887264678d018477e64e2e8f531ef450c742) )

	ROM_REGION( 0x010000, "mod9", 0 ) // on MOD 9/2 board, sound program and samples
	ROM_LOAD( "snd_9-2_sp_916.ic6", 0x000000, 0x010000, CRC(5567fa22) SHA1(3993c733a0222ca292b60f409c78b45280a5fec6) )

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on the MOD 7/4 board
	ROM_LOAD( "7-4_7150_gal20v8as.ic7",  0x000, 0x157, CRC(b0644601) SHA1(8b0410006bdffe552ee27d027bdb5b3c642fe49c) )
	ROM_LOAD( "7-4_7450_gal16v8as.ic9",  0x200, 0x117, CRC(2634cce1) SHA1(e7ac65e24bae2973eb1ac914797e3b3140c267eb) )
	ROM_LOAD( "7-4_7650_gal20v8as.ic44", 0x400, 0x157, CRC(91030d03) SHA1(c30662f1b70ef0e92629824ac240d878cac64b5e) )
	ROM_LOAD( "7-4_7250_gal20v8as.ic54", 0x600, 0x157, CRC(e9ec1e9e) SHA1(90d74aa6e15a3bba93c8264baffc72545be1474f) )
	ROM_LOAD( "7-4_7350_gal16v8as.ic55", 0x800, 0x117, CRC(e112efd9) SHA1(8005da091200f2482c0ff5bf8f9c0fd2ab767fac) )
	ROM_LOAD( "7-4_7550_gal16v8as.ic59", 0xa00, 0x117, CRC(b3e2f5c5) SHA1(d03fbcb28818c8a29ed42369ce4a6734f2a87b4f) )

	ROM_REGION( 0x380000, "mod8", ROMREGION_ERASEFF ) // on the MOD 8/2 board
	ROM_LOAD32_BYTE( "8_sp_837.ic37", 0x000000, 0x10000, CRC(3b544131) SHA1(e7fd97cb24b84739f2481efb1d232f86df4a3d8d) ) // 1xxxxxxxxxxxxxxx = 0xFF
	ROM_RELOAD(                       0x040000, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_830.ic30", 0x000001, 0x10000, CRC(09bb675b) SHA1(49c41ccfce1b0077c430c6bb38bc858aeaf87fb8) ) // has some garbage in the blank space of the paired ROMs
	ROM_RELOAD(                       0x040001, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_822.ic22", 0x000002, 0x10000, CRC(621fcf26) SHA1(a7ff6b12fbbea1bba7c4a397a82ac2fb5c09558a) ) // 1xxxxxxxxxxxxxxx = 0xFF
	ROM_RELOAD(                       0x040002, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_815.ic15", 0x000003, 0x10000, CRC(5641b621) SHA1(e71df1ab5c9b2254495d99657477b52e8843d128) ) // 1xxxxxxxxxxxxxxx = 0xFF
	ROM_RELOAD(                       0x040003, 0x10000 )
	ROM_LOAD32_BYTE( "8_sp_833.ic33", 0x200000, 0x20000, CRC(8ac7cd1f) SHA1(aad88db9a82f417774f1d5eef830cc97c0d4b0de) ) // 111xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "8_sp_826.ic26", 0x200001, 0x20000, CRC(b7ec71d8) SHA1(3d4b62559c0ba688b94e605594f3e8e9f2cbefa2) ) // 111xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "8_sp_818.ic18", 0x200002, 0x20000, CRC(ae62a832) SHA1(f825a186e25a1c292aa6f880055341ec14373c0b) ) // 111xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "8_sp_811.ic11", 0x200003, 0x20000, CRC(02e474b4) SHA1(11446655cb73ec4961339fa4ee41200f8b2b81d3) ) // 111xxxxxxxxxxxxxx = 0xFF

	ROM_REGION( 0x80000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT ) // on the MOD 5/1 board
	ROM_LOAD32_BYTE( "5-1_sp_524.ic24", 0x00000, 0x10000, CRC(841c24c1) SHA1(70cb26033999f8184c51849e00bfcb2270f646e8) )
	ROM_LOAD32_BYTE( "5-1_sp_518.ic18", 0x00001, 0x10000, CRC(499cb813) SHA1(4d22e58530ff8a85b7ffc8ae1ab5986215986b49) )
	ROM_LOAD32_BYTE( "5-1_sp_512.ic12", 0x00002, 0x10000, CRC(8cb0b132) SHA1(894f84b6a8171ed8c22298ebf1303da020f747ee) )
	ROM_LOAD32_BYTE( "5-1_sp_503.ic3",  0x00003, 0x10000, CRC(ace09666) SHA1(d223718118b9912643d320832414df942e411e70) )
	ROM_LOAD32_BYTE( "5-1_sp_525.ic25", 0x40000, 0x10000, CRC(46bde779) SHA1(b4e1dd1952276c2d2a8f3c150d1ba2a1c2b738b7) ) // 11xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "5-1_sp_519.ic19", 0x40001, 0x10000, CRC(69cc9e06) SHA1(85e1495d01e6986f9cd88d6cdbef194c623be111) ) // 11xxxxxxxxxxxxxx = 0xFF
	ROM_LOAD32_BYTE( "5-1_sp_513.ic13", 0x40002, 0x10000, CRC(2f7eeb33) SHA1(27b5eb0ce299931f9fb1831bb218a27b2b6c66d7) )
	ROM_LOAD32_BYTE( "5-1_sp_504.ic4",  0x40003, 0x10000, CRC(b6806390) SHA1(d95247bcd90bd7b7be355c267f023c19a9d60f66) ) // 11xxxxxxxxxxxxxx = 0xFF

	ROM_REGION( 0x157, "mod9:timing", 0 ) // on MOD 9/2 board
	ROM_LOAD( "snd_9-2_9250_gal20v8as.ic18", 0x000, 0x157, CRC(d123dec1) SHA1(e68b91467924d3f94aa0495feeeeeee273a8b443) )

	// the decoder GAL of the MOD 9/2 board (IC10, 9350) isn't dumped, assumed to be the same as on the other boards

	ROM_REGION( 0x117, "plds", 0 )
	ROM_LOAD( "5-1_5150_gal16v8as.ic9",      0x000, 0x117, CRC(0070e8b9) SHA1(8a3ef9445599dc88c001a919e01f47844eec81eb) )
	ROM_LOAD( "5-1_5250_gal16v8as.ic8",      0x000, 0x117, CRC(f3d686c9) SHA1(6bc1bd40f49663e776c0d40b2f146338a2057097) )
	ROM_LOAD( "51-3_503_gal16v8.ic46",       0x000, 0x117, CRC(11470ea1) SHA1(cfcafbcc7e55be717348f895df61e144fdd0cc9b) )
	ROM_LOAD( "cpu1_6-1_605_gal16v8as.ic13", 0x000, 0x117, CRC(45b8e164) SHA1(2e227ac5171ebf14e1d1f7214626ef4df0d5ae99) )
	ROM_LOAD( "cpu2_c_c50_gal16v8as.ic10",   0x000, 0x117, CRC(0ebc7cd7) SHA1(95f0cba1f588920634b5f09b85197474201d9aed) )
	ROM_LOAD( "snd_9-2_9150_gal16v8as.ic42", 0x000, 0x117, NO_DUMP )
ROM_END

ROM_START( wrallym )
	ROM_REGION( 0x120000, "maincpu", 0 )
	// These were a row of 8 ROMs next to the M68000, they appear to form the start of the code, but the initial boot vector is wrong
	ROM_LOAD16_BYTE( "mod_6-esp-2_z0_e_25-11_27c1001.u8", 0x000000, 0x020000, CRC(a0d200eb) SHA1(fbca9b84d8b010aa0bfb546ddf366ec9812f0bb5) )
	ROM_LOAD16_BYTE( "mod_6-esp-2_z0_o_25-11_27c1001.u7", 0x000001, 0x020000, CRC(4113a030) SHA1(e6cac2b0e97ec7f15610aa72198a575631b937f6) )
	ROM_FILL( 0x06, 1, 0x24 ) // the reset vector (0xb200) points inside an instruction; the program starts at 0x2400

	// FIXED BITS (0xxxxxxx) on z1_e - but intentional? 15-bit data tables?
	ROM_LOAD16_BYTE( "mod_6-esp-2_z1_e_25-11_27c1001.u36", 0x040000, 0x020000, CRC(4346b650) SHA1(a0feca5d9d93af2548b59c11032384703d432a30) )
	ROM_LOAD16_BYTE( "mod_6-esp-2_z1_o_25-11_27c1001.u33", 0x040001, 0x020000, CRC(9139cbcb) SHA1(93a3d4a2cc08f56517ca74aa6ed5bbb08821ec17) )

	// FIXED BITS (0xxxxxxx) on z2_e - but intentional? 15-bit data tables?
	ROM_LOAD16_BYTE( "mod_6-esp-2_z2_e_25-11_27c1001.u37", 0x080000, 0x020000, CRC(a4e3fa03) SHA1(065429304d1449b9fb8db2708c86b7371e7c3362) )
	ROM_LOAD16_BYTE( "mod_6-esp-2_z2_o_25-11_27c1001.u34", 0x080001, 0x020000, CRC(fdfd11e9) SHA1(43ca655caef745ec2c64dd85a0ebab73b51cb654) )

	ROM_LOAD16_BYTE( "mod_6-esp-2_z3_e_25-11_27c1001.u38", 0x0c0000, 0x020000, CRC(b274f9b1) SHA1(bf47c903e8f535d2cbcbbeb8592c5d68ca2d7e40) )
	ROM_LOAD16_BYTE( "mod_6-esp-2_z3_o_25-11_27c1001.u35", 0x0c0001, 0x020000, CRC(8ea3bad5) SHA1(7470ff853ba0c419adf1164416c9e62ef78a50b2) )

	// Found on the PCB just above the 8 loaded previously: the same development system code up to 0x23ff ("PDS ON", RAM
	// test, exception reports) with a valid reset vector, then the first 128 KB of another build of the game, whose RAM
	// variables and data addresses differ, so it doesn't run with the ROMs above. The glass prototype has a similar
	// program (probably to communicate with the development hardware), with RAM instead of program ROM for the rest.
	ROM_LOAD16_BYTE( "mod_6-esp-2_pds_0_coche_27c512.u6", 0x100000, 0x010000, CRC(362c8f1e) SHA1(013499bf78fc9806f988354ca17e99e9cc2f7f71) )
	ROM_LOAD16_BYTE( "mod_6-esp-2_pds_1_coche_27c512.u5", 0x100001, 0x010000, CRC(f87e0e9b) SHA1(55eec7612baede958e0abffe426945d85726ffdc) )

	ROM_REGION( 0xc00, "mod7", ROMREGION_ERASEFF ) // on MOD 7/3 board
	ROM_LOAD( "mod_7-3_71_espe_gal20v8as.ic7", 0x000, 0x157, CRC(b0644601) SHA1(8b0410006bdffe552ee27d027bdb5b3c642fe49c) )
	ROM_LOAD( "mod_7-3_74fl_gal16v8as.ic9",    0x200, 0x117, CRC(2634cce1) SHA1(e7ac65e24bae2973eb1ac914797e3b3140c267eb) )
	ROM_LOAD( "mod_7-3_76fl_gal20v8as.ic44",   0x400, 0x157, CRC(c1dba1d1) SHA1(cc12fe58b3d597e8c5aa3b3d8c5b41ba1ea3ad32) )
	ROM_LOAD( "mod_7-3_72fl_gal20v8as.ic54",   0x600, 0x157, CRC(e9ec1e9e) SHA1(90d74aa6e15a3bba93c8264baffc72545be1474f) )
	ROM_LOAD( "mod_7-3_73fl_gal16v8as.ic55",   0x800, 0x117, CRC(e112efd9) SHA1(8005da091200f2482c0ff5bf8f9c0fd2ab767fac) )
	ROM_LOAD( "mod_7-3_75fl_gal16v8as.ic59",   0xa00, 0x117, CRC(b3e2f5c5) SHA1(d03fbcb28818c8a29ed42369ce4a6734f2a87b4f) )

	ROM_REGION( 0x380000, "mod8", ROMREGION_ERASEFF ) // on MOD 8/2 board
	// 11xxxxxxxxxxxxxx = 0x00 (last 3/4 0x00)
	ROM_LOAD32_BYTE( "mod_8-2_fijas_d_23-11_27c512.ic37", 0x000000, 0x10000, CRC(96644b11) SHA1(4f6a972610ad043d13df6157975739be141ff1e7) )
	ROM_RELOAD(                                           0x040000, 0x10000 )
	ROM_LOAD32_BYTE( "mod_8-2_fijas_c_23-11_27c512.ic30", 0x000001, 0x10000, CRC(b9e94ba5) SHA1(50c9ba5455a7383f07f13a851d50444477e83ff4) )
	ROM_RELOAD(                                           0x040001, 0x10000 )
	ROM_LOAD32_BYTE( "mod_8-2_fijas_b_23-11_27c512.ic22", 0x000002, 0x10000, CRC(44a2fc73) SHA1(90353c54ec0bd26f3e290b3b03cbfc120b85cfe2) )
	ROM_RELOAD(                                           0x040002, 0x10000 )
	ROM_LOAD32_BYTE( "mod_8-2_fijas_a_23-11_27c512.ic15", 0x000003, 0x10000, CRC(0241312b) SHA1(3a912731cd85bfdf4789d994580729f407eaace2) )
	ROM_RELOAD(                                           0x040003, 0x10000 )
	ROM_LOAD32_BYTE( "mod_8-2_ld-l_27c010.ic35",          0x100000, 0x20000, CRC(4feb7aab) SHA1(86f222cb95bd7366ec921b2da438847c3679ab46) )
	ROM_LOAD32_BYTE( "mod_8-2_lc_k_27c010.ic28",          0x100001, 0x20000, CRC(f09f8067) SHA1(bbfe21cefce2307f87a3416af1767fa4b30da446) )
	ROM_LOAD32_BYTE( "mod_8-2_lb-j_27c010.ic20",          0x100002, 0x20000, CRC(f0dbd657) SHA1(2fb269d3e90d1211f1c4ecf4ef4c785fed0f1111) )
	ROM_LOAD32_BYTE( "mod_8-2_la-i_27c010.ic13",          0x100003, 0x20000, CRC(c1b2f2e6) SHA1(4555f0024289d395484c172cff58544b73e92ddb) )
	// 1xxxxxxxxxxxxxxxx = 0xFF (2nd half 0xff)
	ROM_LOAD32_BYTE( "mod_8-2_fon_hh_27c1001.ic34",       0x180000, 0x20000, CRC(2e73266c) SHA1(1a7a668483e30bf664aa037f86d4a73033dab83b) )
	ROM_LOAD32_BYTE( "mod_8-2_fon_hg_27c1001.ic27",       0x180001, 0x20000, CRC(f186dcca) SHA1(6dbf2438862592bb0e8647b6aaca4747ad8e2755) )
	ROM_LOAD32_BYTE( "mod_8-2_fon_hf_27c1001.ic19",       0x180002, 0x20000, CRC(221c3249) SHA1(2a8f3d93dddc38ed38ee330687fc970507316b02) )
	ROM_LOAD32_BYTE( "mod_8-2_fon_he_27c1001.ic12",       0x180003, 0x20000, CRC(0279bb03) SHA1(fde2613164651c738469bbfe1a5918c89c0f3cb2) )
	// 1xxxxxxxxxxxxxxxx = 0x00 (2nd half 0x00)
	ROM_LOAD32_BYTE( "mod_8-2_ned_ld_27c1001.ic33",       0x200000, 0x20000, CRC(79e991af) SHA1(45163d8692926512e47ddfea8c32848a74910e9d) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_lc_27c1001.ic26",       0x200001, 0x20000, CRC(f346ad2c) SHA1(2e335dab1d6a7cc7087e7be17013e1bd63f22f51) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_lb_27c1001.ic18",       0x200002, 0x20000, CRC(f00783aa) SHA1(3f2025dba2dfa863b754aaaadf0e0de4a2546c0c) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_la_27c1001.ic11",       0x200003, 0x20000, CRC(6b8b4d0d) SHA1(165a6e54004fd2249a8a26554a45a6940ca3873f) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_hh_27c1001.ic32",       0x280000, 0x20000, CRC(4a3e115c) SHA1(130094a6a4bb62f61a42e9e9cef12ae7215724f7) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_hg_27c1001.ic25",       0x280001, 0x20000, CRC(d362172d) SHA1(f9b1e26a8b4b55e48e5b94ba9270e2e3bf82fec2) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_hf_27c1001.ic17",       0x280002, 0x20000, CRC(b3ae8c46) SHA1(f37bbd8ac5a3e0b3a3419ef9cf7bea5fe9600c77) )
	ROM_LOAD32_BYTE( "mod_8-2_ned_he_27c1001.ic10",       0x280003, 0x20000, CRC(9f90fa11) SHA1(f5ebebb8e9cab802193ebd61449ca922ed9db380) )

	ROM_REGION( 0x80000, "sprites", ROMREGION_ERASEFF | ROMREGION_INVERT )
	ROM_LOAD32_BYTE( "mod_5-1_mov_la_23-11_27c512.ic3",  0x000003, 0x010000, CRC(8a5f3713) SHA1(73a8ccebfe55daf17ab91cc57cdca866477ba09f) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_lb_23-11_27c512.ic12", 0x000002, 0x010000, CRC(a410e537) SHA1(f15a8f9f3951a428decd7ebf64881e8dcd959060) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_lc_23-11_27c512.ic18", 0x000001, 0x010000, CRC(94551ca4) SHA1(bc72f092be9646b89f2c7d304a7e8b87d91b9f31) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_ld_23-11_27c512.ic24", 0x000000, 0x010000, CRC(7db6e321) SHA1(19a81c122c48926f377a844f3eb2d17613e8be03) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_ha_23-11_27c512.ic4",  0x040003, 0x010000, CRC(db0e9342) SHA1(c80fdf1653cb9218d8db25daf14983d8b73f5225) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_hb_23-11_27c512.ic13", 0x040002, 0x010000, CRC(8df327ec) SHA1(f66014dd593464230cff94440abb4c63051121e1) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_hc_23-11_27c512.ic19", 0x040001, 0x010000, CRC(32733ee6) SHA1(abcc60b4cb6a672f5e68c16fa634da839d4dc38a) )
	ROM_LOAD32_BYTE( "mod_5-1_mov_hd_23-11_27c512.ic25", 0x040000, 0x010000, CRC(fc7ddb14) SHA1(80b00269498d704775fd85518fc451f00acadc0a) )

	ROM_REGION( 0x010000, "mod9", 0 ) // on MOD 9/2 board, sound program and samples
	ROM_LOAD( "mod_9-2_sp_906_27c512.u6", 0x000000, 0x010000, CRC(5567fa22) SHA1(3993c733a0222ca292b60f409c78b45280a5fec6) ) // same as Splash (Modular System)

	ROM_REGION( 0x100000, "oki", 0 )
	ROM_LOAD( "aud-oki_sorally_1_27c040.bin", 0x000000, 0x080000, CRC(449aae4a) SHA1(3915e7b85fde0521c89c206c0022db6477f2797e) )
	ROM_LOAD( "aud-oki_sorally_2_27c040.bin", 0x080000, 0x080000, CRC(09967f05) SHA1(56306414bcc73e0880d3f069666f3c696d687009) )

	ROM_REGION( 0x157, "mod9:timing", 0 ) // on MOD 9/2 board
	ROM_LOAD( "mod_9-2_92fl_gal20v8as.ic18", 0x000, 0x157, BAD_DUMP CRC(d123dec1) SHA1(e68b91467924d3f94aa0495feeeeeee273a8b443) ) // not dumped, assumed to be the same as Splash's 9250

	ROM_REGION( 0x117, "plds", ROMREGION_ERASE00 )
	ROM_LOAD( "mod_51-1_p0503_pal16r6a.ic46",   0x0000, 0x104, CRC(07eb86d2) SHA1(482eb325df5bc60353bac85412cf45429cd03c6d) )
	ROM_LOAD( "mod_5-1_52fx_gal16v8.ic8",       0x0000, 0x117, CRC(f3d686c9) SHA1(6bc1bd40f49663e776c0d40b2f146338a2057097) )
	ROM_LOAD( "mod_5-1_51fx_gal16v8.ic9",       0x0000, 0x117, CRC(0070e8b9) SHA1(8a3ef9445599dc88c001a919e01f47844eec81eb) )
	ROM_LOAD( "mod_6-esp-2_16fl_gal16v8as.u20", 0x0000, 0x117, CRC(fe9294d1) SHA1(e64539a5e661acc21fe040a1a478a63ea9bf7ab8) )
	ROM_LOAD( "mod_9-2_91fl_gal16v8as.u42",     0x0000, 0x117, CRC(ac8a5e11) SHA1(cbe68b38e0bce978722753a3feeafad9dcf05d25) )
	ROM_LOAD( "aud_oki_gal16v8as.bin",          0x0000, 0x117, NO_DUMP )
ROM_END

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


// Xor World was originally developed using the Modular System, so this isn't a bootleg
// however the ROMs here contain the title logos from the 'xorworld' sets but don't
// make use of them, instead opting for their own, so which really came first?

// due to this being almost an entirely different piece of code on entirely different hardware it isn't set as a clone of xorworld
GAME( 1990, xorworldm,  0,         xorworldm, xorworldm, gaelco_ms_mod6_state, empty_init, ROT0, "Gaelco",                "Xor World (Modular System, prototype, set 1)", MACHINE_IMPERFECT_GRAPHICS | MACHINE_SUPPORTS_SAVE )
GAME( 1990, xorworldma, xorworldm, xorworldm, xorworldm, gaelco_ms_mod6_state, empty_init, ROT0, "Gaelco",                "Xor World (Modular System, prototype, set 2)", MACHINE_IMPERFECT_GRAPHICS | MACHINE_SUPPORTS_SAVE )

GAME( 1991, bigkarnkm,  bigkarnk,  bigkarnkm, bigkarnkm, gaelco_ms_mod6_state, empty_init, ROT0, "Gaelco",                "Big Karnak (Modular System)", MACHINE_SUPPORTS_SAVE )

GAME( 1992, splashm,    splash,    splashm,   splashm,   splash_ms_state,      empty_init, ROT0, "Gaelco / OMK Software", "Splash (Modular System, ver. 1.0, checksum 16EDD8FB, non North America, censored)",   MACHINE_SUPPORTS_SAVE )
GAME( 1992, splashma,   splash,    splashm,   splashm,   splash_ms_state,      empty_init, ROT0, "Gaelco / OMK Software", "Splash (Modular System, ver. 1.0, checksum A6C431A4, non North America, uncensored)", MACHINE_SUPPORTS_SAVE )

// World Rally was originally developed using the Modular System, so this isn't a bootleg, it's the original development version
GAME( 1992, wrallym,    wrally,    wrallym,   wrallym,   wrally_ms_state,      empty_init, ROT0, "Gaelco",                "World Rallye Championship (prototype on Modular System, 23 Nov 1992)", MACHINE_SUPPORTS_SAVE ) // 23/11/1992

GAME( 199?, ironballm,  0,         ironballm, ironballm, ironball_ms_state,    empty_init, ROT0, "Gaelco",                "Iron Balls (prototype on Modular System, version 1.1 beta)", MACHINE_SUPPORTS_SAVE )
