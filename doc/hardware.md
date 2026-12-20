# The hardware of the Color TV

This describes the Color TV of the MIT Logo Group as far as its programs used it, and what `ctv11`
makes of it. Nothing here has been tested with ITS yet.

## How to read the statements about the hardware

No hardware manual has turned up. What we know comes from programs that used the device, one design
note and the wire list of one board. Each statement carries one of these marks.

- **[E]** Evidence. A period source says it, or the code can't be read in another way.
- **[I]** Interpretation. It fits the sources, but it is our conclusion.
- **[?]** Open. The sources are silent or disagree.

Numbers are octal where they are addresses, register contents or masks, and decimal otherwise. The
names in square brackets are links to the sources, which are listed at the end.

## The device

Ron Lebel built the Color TV **[E]** ([AIM-361], section 9). It belonged to the PDP-11/45 of the
Logo Group **[E]** ([SPIRO 154] line 133, [SITS 119] line 11837). It was shown on an Advent
projection television **[E]** ([AIM-361], section 8).

It is not a variant of the Knight TV of the AI lab, which `tv11` emulates. The two hung on different
PDP-11s and have different registers and memory addresses **[E]** ([TVRTLE 542], [TVTTY 70],
[TV11]).

The Logo Group's design note plans black and white TV channels copied closely from Knight's system.
Color comes from a color map, whose address lines are driven by several black and white channels
**[E]** ([TVS 2]). So one color picture consists of several ordinary 1-bit pictures, here called
planes.

Programs on the PDP-10 drew on it without any program on the PDP-11 **[E]** ([TVRTLE 542],
[SPIRO 154], [FTV 35]). They mapped the PDP-11's memory into their own address space and wrote the
registers directly. This is why `ctv11` has no PDP-11 processor.

### Path from the PDP-10

The programs ask ITS for the memory with the system call `T11MP` and the argument `602330,,1777`
**[E]** ([TVRTLE 542] line 661, [SPIRO 154] line 1068). With the field layout of Open SIMH's 10-11
interface this is unibus 4, starting at address 660000, readable and writable **[I]** ([TEN11]).

One PDP-10 word holds two 16-bit PDP-11 words, and its lowest 4 bits are spare. The word at the
lower address is in the upper half. On writing, bit 10 blocks the upper half and bit 4 the lower
half **[E]** ([TVRTLE 542] line 623, [TEN11]).

### Address map

| Address | Contents |
|---|---|
| 660000 to 757777 | window to 16K words of picture memory **[E]** |
| 764100 | keyboards of the Logo consoles, unused by the color programs **[E]** |
| 764102 to 764106 | color map and video switch **[E]** |
| 764140 to 764162 | control of the picture memory **[E]** |

### Registers

The names are those of the sources.

| Address | Name | Use |
|---|---|---|
| 764102 | COLORD | intensity for the color map **[E]** |
| 764104 | VIDSW | video switch, output in the high byte and source in the low byte **[E]** |
| 764106 | COLORA | address in the color map. Writing it stores COLORD **[E]** |
| 764140 | TVINCR | address increment and mode bits **[E]** |
| 764142 | TVSEL | selected plane or color, and write mode **[E]** |
| 764144 | TVRADR | byte address for transfers through TVRWIN **[E]** |
| 764146 | TVWC | word count of a block write **[E]** |
| 764150 | TVDADR | address for disk transfers **[E]** |
| 764152 | TVSHR | shift count and position of the memory window **[E]** |
| 764154 | TVMSK | write mask. Bits that are 1 are not written **[E]** |
| 764156 | TVDWIN | data of disk transfers **[E]** |
| 764160 | TVRWIN | data. Reading or writing it accesses the word at TVRADR **[E]** |
| 764162 | TVCNSL | settings of the plane selected by TVSEL **[E]** |

Fields of the registers:

| Register | Bits | Use |
|---|---|---|
| COLORA | 77 | slot of the color map **[E]** |
| COLORA | 100, 200, 400 | red, green, blue. A bit that is 0 selects the color for writing **[E]** |
| TVINCR | 77 | increment in words, added to TVRADR after each word written **[E]** |
| TVINCR | 400 | color write mode **[E]** |
| TVINCR | 1000 | wraparound at the end of the picture memory **[E]** |
| TVINCR | 100000 | reset **[E]** |
| TVSEL | 77 | plane, or in color write mode the color **[E]** |
| TVSEL | 300 | write mode. 0 is move without shift, 100 inclusive or, 200 exclusive or, 300 move **[E]** |
| TVSEL | 37400, 140000 | the same two fields for disk transfers **[E]** |
| TVSHR | 17 | shift count **[E]** |
| TVSHR | 17400 | start of the memory window in blocks of 4K words **[E]** |
| TVSHR | 20000 | activates the memory window **[E]** |
| TVCNSL | 7777 | scroll position in 64-bit words **[E]** |
| TVCNSL | 10000 | inverts the picture of this plane **[E]** |
| TVCNSL | 160000 | color number of this plane **[E]** |

The color programs write 35400 to TVSHR. Its window field is then 33, and 33 blocks of 4K words
start at 660000. This agrees with the address above and confirms the meaning of the field **[I]**.

### Picture memory

- A plane has 16K words of 16 bits, 1 bit per point **[E]** ([TVTTY 70] line 538).
- A line has 576 points in 36 words, or 72 bytes **[E]** ([TVRTLE 542] line 8 onwards).
- The highest bit of a word is the leftmost point **[E]** ([TVRTLE 542], `ELEVEN-POINT-MASK`).
- The sources disagree on the number of lines. SITS lets addresses wrap at 77660, which is 454 lines
  **[E]** ([TVTTY 70] line 272). AIM-361 also says approximately 454. The comment at the top of
  TVRTLE, which describes the black and white TV, says 455. `ctv11` shows 454 **[I]**.
- The color picture uses planes 0 to 3. Plane 0 is the lowest bit of the color **[E]** ([TVRTLE 542]
  line 3126).
- The memory holds the color bits inverted. Color 0 has a 1 in all planes **[E]** ([TVRTLE 542] line
  4669). A comment in TVRTLE gives the reason, "because Ron decided to save a few inverters"
  ([TVRTLE 542] line 3178).
- We conclude that the color map is addressed with the inverted memory bits, and with the memory
  bits themselves if bit 10000 of TVCNSL is set **[I]**. FTV supports this. It stores gray values
  without inverting them, sets bit 10000 for all planes, and loads a map whose brightness grows with
  the slot number ([FTV 35] lines 80 to 98 and 286).

The video switch connects four planes to outputs 30 to 33 **[E]** ([TVRTLE 542] line 584). These
must be the inputs of the color map **[I]**.

### Colors

- A point has 4 bits, so 16 colors can be on the screen at once **[E]** ([AIM-361], section 9).
- The color map board has 6 address bits and 6 video inputs, so 64 slots **[E]** ([CLRMAP WLS]). The
  programs use slots 0 to 15 **[E]**. We take the two unused inputs as 0 **[I]**.
- Each of red, green and blue has 9 bits, from 0 to 511 **[E]** ([CLRMAP WLS], [TVRTLE 542] line
  966, [SPIRO 154] line 1286). The design note planned only 8 bits ([TVS 2]).
- How intensity became brightness on the screen is not known **[?]**. `ctv11` scales linearly to 8
  bits.

Writing a color to slot 3 therefore takes six register writes.

| Register | Contents |
|---|---|
| COLORD | red intensity |
| COLORA | 303 |
| COLORD | green intensity |
| COLORA | 503 |
| COLORD | blue intensity |
| COLORA | 603 |

FTV writes COLORA with all three color bits 0 and so sets a gray with a single pair of writes.

### Writing points

In the normal mode, a write to TVRWIN changes the plane selected by TVSEL. LLOGO reads points this
way, one plane at a time **[E]** ([TVRTLE 542] line 891).

In color write mode, one write changes all four planes. TVSEL holds the color, and points with a 1
in the data get this color, unless the mask protects them **[E]** ([TVRTLE 542] lines 768 and 1989).

TVCNSL tells each plane which bit of the color it takes. TVRTLE and SPIRO give planes 0 to 3 the
color numbers 1 to 4 **[E]** ([TVRTLE 542] line 726). We conclude that color number *n* stands for
bit *n* - 1 of the color and that 0 takes a plane out of color writes **[I]**.

The memory window works like TVRWIN, with the address taken from the window. LLOGO clears the screen
by storing ones through it in color write mode **[E]** ([TVRTLE 542] line 1745). SITS clears the
mask before it gives the window to a program, so the mask applies there too **[I]** ([SITS 119] line
2936).

Writing TVRWIN writes one word. Writing minus *n* to TVWC then writes the same data *n* more times
**[E]** ([TVTTY 70] lines 434 and 459, [TVRTLE 542] line 831). Writing 0 fills all 16K words **[E]**
([TVTTY 70] line 538). TVWC reads as 0 when the block is done **[E]**. Open SIMH's emulation of the
Logo TVs does nothing when 0 is written ([SIMH-TV]). `ctv11` takes the lowest 14 bits as the count,
which gives both rules **[I]**, and does the whole block at once.

After each word, TVRADR moves on by the increment. SITS computes its own addresses with a wraparound
at 77660 and clears text lines that cross this point in one block, with bit 1000 of TVINCR set
**[E]** ([TVTTY 70] lines 272 and 425). So this bit must make TVRADR wrap at the same place **[I]**.

### Open questions about the hardware

1. **Points with a 0 in the data, in color write mode [?].** `ctv11` leaves them unchanged. LLOGO
   shades with patterns, and within one shaded line it passes the pattern once as data and once as
   mask, which gives the same picture only under this assumption ([TVRTLE 542] lines 1989 and 4890).
   Against it, LLOGO mostly sets the mask even where the data would do. If the planes simply
   combined data and color bit, a 0 would write the inverse color.
2. **Inclusive and exclusive or in color write mode [?].** A comment in TVRTLE says that they can't
   be used there, but not what happens ([TVRTLE 542] line 852). `ctv11` applies them to each plane.
3. **Reset [?].** TVRTLE sets the reset bit and later changes other bits of TVINCR by reading the
   register, changing the field and writing it back. So the bit must read as 0 after a reset, or
   every change would reset the device again **[I]**. FTV sets the reset bit together with color
   write mode and then writes single planes ([FTV 35] line 80), so the reset seems to win over the
   other bits **[I]**. Which registers a reset clears is not known. `ctv11` clears all except the
   picture memory and the color map.
4. **Direction of the shift [?].** The color programs leave the shift count at 0. Open SIMH rotates
   left, and `ctv11` does the same.
5. **Reading the memory window in color write mode [?].** LLOGO switches this mode off before
   reading.

## References

Files from ITS are given with their directory, name and version number. Links point to fixed
versions, so line numbers stay valid.

- [AIM-361] Henry Lieberman, *The TV Turtle: A Logo Graphics System for Raster Displays*, AI Memo
  361, 1976.
- [TVRTLE 542] `LLOGO; TVRTLE 542`, Henry Lieberman's TV turtle of LLOGO. The color part starts at
  line 461.
- [SPIRO 154] `KLH; SPIRO 154`, a drawing program for the black and white TVs or the Color TV. The
  color part starts at line 1035.
- [FTV 35] `RJL; FTV 35`, Ron Lebel's program for photographs.
- [TVTTY 70] `SITS; TVTTY 70`, the TV terminals in SITS, the timesharing system of the PDP-11/45. It
  has the most complete list of registers.
- [SITS 119] `SITS; SITS 119`, SITS itself.
- [TVS 2] `RJL; TVS 2`, a design note on the TV system, on a tape of December 1974.
- [CLRMAP WLS] `CLRMAP WLS`, the signal list of the color map board, from the archive `RJL; ARC 2`.
- [TEN11] Open SIMH's 10-11 interface, by Lars Brinkhoff.
- [SIMH-TV] Open SIMH's emulation of the Logo TVs for its PDP-11, in black and white, by Lars
  Brinkhoff. A modern reading of the same sources, not evidence about the hardware.
- [TV11] Knight TV emulator by Angelo Papenhoff (aap).

[AIM-361]: https://hdl.handle.net/1721.1/5773
[TVRTLE 542]: https://github.com/PDP-10/its/blob/f036013539366d98db22723a50315aff58d1a166/src/llogo/tvrtle.542
[SPIRO 154]: https://github.com/PDP-10/its-vault/blob/84a5e5b36c3e91ed8861615c2cd98e2a8819e544/files/klh/spiro.154
[FTV 35]: https://github.com/larsbrinkhoff/mit-logo-and-sits-raw-files/blob/46f84b2368a14b6ac59b14bbb751028ba4468808/files/3100055/rjl/ftv.35
[TVTTY 70]: https://github.com/PDP-10/its/blob/f036013539366d98db22723a50315aff58d1a166/src/sits/tvtty.70
[SITS 119]: https://github.com/PDP-10/its/blob/f036013539366d98db22723a50315aff58d1a166/src/sits/sits.119
[TVS 2]: https://github.com/larsbrinkhoff/mit-logo-and-sits-raw-files/blob/46f84b2368a14b6ac59b14bbb751028ba4468808/files/19741205_2of3_AI_KA_Arch_1113-1116_1117p/rjl/tvs.2
[CLRMAP WLS]: https://github.com/larsbrinkhoff/mit-logo-and-sits-raw-files/blob/46f84b2368a14b6ac59b14bbb751028ba4468808/files/3100055/rjl/arc.2-files/clrmap.wls
[TEN11]: https://github.com/open-simh/simh/blob/87eb7d5e96f9ce0ee6ac183e20160e5c486b0712/PDP10/ka10_ten11.c
[SIMH-TV]: https://github.com/open-simh/simh/blob/87eb7d5e96f9ce0ee6ac183e20160e5c486b0712/PDP11/pdp11_tv.c
[TV11]: https://github.com/aap/pdp11/blob/5b5b734f9b574cc3257670595eee6be084f2c8aa/tv11.c
