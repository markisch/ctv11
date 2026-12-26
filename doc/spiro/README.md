# Drawing with SPIRO

SPIRO by Ken Harrenstien draws curves like the Spirograph toy, where a circle rolls around another
one. These figures are made of up to 12 curves each.

![Four figures of nested curves in many colors](../images/spiro.png)

## Getting it to run

SPIRO is currently not on the disks of ITS, and it needs a small change before it can be assembled. The output
library of ITS has a bug that also needs a fix. Get
[SPIRO 154](https://github.com/PDP-10/its-vault/blob/84a5e5b36c3e91ed8861615c2cd98e2a8819e544/files/klh/spiro.154)
from the its-vault GitHub repository and
[OUT 252](https://github.com/PDP-10/its/blob/a65a038146db7161a195f404e6640c3a7e41a386/src/klh/out.252)
from the ITS repository. Then apply [nuuos.patch](nuuos.patch) and [out.patch](out.patch).

```
patch -o spiro.155 spiro.154 nuuos.patch
patch -o out.253 out.252 out.patch
```

Bring the new files to ITS as `KLH; SPIRO 155` and `KLH; OUT 253`, for example on a tape written with
[itstar](https://github.com/PDP-10/itstar). The other files of the library are part of ITS.

With `ctv11` running, type these lines on an ordinary terminal. `$` stands for the escape key, and
there is no return after `$g`.

```
:midas klh;cspiro bin_klh;spiro
YES
:job spiro
:load klh;cspiro bin
logotv/-1
go$g
```

MIDAS asks "Color hacking?", and `YES` selects the Color TV. `logotv` turns off a check, because
SPIRO only accepts two terminals that once stood near the TV.

## Changes to SPIRO

SPIRO 154 inserts the library `.MAIL.; UUOS`, which is lost. Harrenstien's later library
`KLH; NUUOS 205` still has the old operations if the switch `$$OUUO` is set. It inserts
`KLH; MACROS 84` and `KLH; OUT`. A first attempt in this way was made by Lars Brinkhoff in
[the *SPIRO* issue of the ITS project](https://github.com/PDP-10/its/issues/1417).

| Lines in SPIRO 154 | Change | Reason |
|---|---|---|
| 94 | Set `$$OUUO` and insert `KLH; NUUOS` | The old library is lost |
| 110, 1406 | `OUTOPN` gets the type `$UCXCT` instead of `1` | NUUOS expects the type of a channel in other bits of the word. It takes the `1` for type 0, which is output to an area in memory |
| 263 | Skip points in a script | `OUN10` in NUUOS prints a point after decimal numbers, and SPIRO rang the bell for each of them |
| 263 | End the script at `^C` | A copied script can have up to four `^C` after its last character, and SPIRO rang the bell for each of them |

ITS fills the last word of a text file with `^C`. It also notes how many characters the file has, and
SPIRO never sees the `^C` in a script it has written itself. `:copy` in DDT loses this note, and so SPIRO
reads the `^C` too.

Decimal numbers have a point on the screen and in the scripts. The original program probably printed
it too. Harrenstien's [MSTAT 55](https://github.com/PDP-10/its-vault/blob/master/files/ksc/mstat.55)
from July 1976 uses `OUN10` for numbers with a point and `OUN9` for numbers without one. That is eight
months after SPIRO 154, and no output of the original program is known.

## Change to the library

`OUT 252` prints the lowest negative number, `400000,,0`, wrongly. SPIRO uses it as the mark for a pen
without a color, and in octal it came out as `-,00000000000`. SPIRO rang the bell for each comma when
it read its script. In decimal and hexadecimal, the output was not readable at all.

`OUT` makes a negative number positive before it prints the digits, but the lowest one has no
positive counterpart and stays negative. Its digits are then negative too. The patch adds one
instruction at `OXNTY1` that makes each digit positive, and the number is printed as `-400000000000`.
Other numbers are printed as before.

SPIRO also draws the right pictures without this fix, but it rings the bell when it reads a script.

## Tests

This was tested on ITS with `ctv11`. The four figures below are the same, point by point, as those of
the unchanged SPIRO 154 with a small replacement for the lost library. Scripts written with `O` and
read with `I` drew the same pictures again, without ringing the bell.

If the answer to "Color hacking?" is `NO`, SPIRO draws on the console TV, the black and white
terminal of the AI Lab. This version was tested with `tv11` from
[aap/pdp11](https://github.com/aap/pdp11). It draws the same figure as the unchanged SPIRO
with the replacement, and its scripts work too.

## Commands

| Command | Meaning |
|---|---|
| `Z` | Clear the Color TV |
| `P` | Number of the pen, 0 to 14 |
| `C` | Color of this pen, three octal digits each for red, green and blue |
| `0` | Points for each turn around the fixed circle |
| `1` | Radius of the fixed circle |
| `2` | Radius of the rolling circle. If it is negative, the circle rolls on the inside |
| `3` | Distance of the pen from the center of the rolling circle, 0 for its rim |
| `S` | Radius of the whole figure, up to 225 |
| return | Draw |
| `O` | Write all commands since the last `Z` to the file `SPROUT >` |
| `I` | Read commands from the file `SPRIN >` |
| `?` | Help |

Type a space after each number, also after the last one in a line. The return key then draws the
curve. For example, `0120` sets the points to 120.

## The four figures

Clear the TV with `Z` before each figure.

### Rainbow, top left

```
P0 C777000000 0120 1105 2-30 360 S220
P1 C777354000 0120 1105 2-30 355 S213
P2 C777730000 0120 1105 2-30 350 S207
P3 C472777000 0120 1105 2-30 345 S200
P4 C117777000 0120 1105 2-30 340 S193
P5 C000777235 0120 1105 2-30 335 S187
P6 C000777611 0120 1105 2-30 330 S180
P7 C000611777 0120 1105 2-30 325 S173
P8 C000235777 0120 1105 2-30 320 S167
P9 C117000777 0120 1105 2-30 315 S160
P10 C472000777 0120 1105 2-30 310 S153
P11 C777000730 0120 1105 2-30 35 S147
```

### Fire, top right

```
P0 C777714000 0150 196 2-20 345 S220
P1 C777541000 0150 196 2-20 345 S204
P2 C777365000 0150 196 2-20 345 S188
P3 C777212000 0150 196 2-20 345 S172
P4 C777037000 0150 196 2-20 345 S156
P5 C777000115 0150 196 2-20 345 S140
P6 C777000270 0150 196 2-20 345 S124
P7 C777000443 0150 196 2-20 345 S108
P8 C777000617 0150 196 2-20 345 S92
P9 C777000772 0150 196 2-20 345 S76
P10 C631000777 0150 196 2-20 345 S60
P11 C455000777 0150 196 2-20 345 S44
```

### Flower, bottom left

```
P0 C051000777 0180 180 2-35 360 S222
P1 C032112777 0180 180 2-35 360 S209
P2 C063264777 0180 180 2-35 360 S196
P3 C115424777 0180 180 2-35 360 S183
P4 C146554777 0180 180 2-35 360 S170
P5 C200672777 0180 180 2-35 360 S157
P6 C231777777 0180 180 2-35 360 S144
P7 C263777703 0180 180 2-35 360 S131
P8 C777617000 0100 150 2-20 322 S70
P9 C777463000 0100 150 2-20 322 S60
P10 C777327000 0100 150 2-20 322 S50
P11 C777173000 0100 150 2-20 322 S40
```

### Shell, bottom right

```
P0 C146777777 0160 150 210 35 S128
P1 C146621777 0160 150 210 311 S139
P2 C146442777 0160 150 210 317 S151
P3 C146264777 0160 150 210 323 S163
P4 C207146777 0160 150 210 329 S175
P5 C365146777 0160 150 210 335 S187
P6 C544146777 0160 150 210 341 S198
P7 C722146777 0160 150 210 347 S210
P8 C777146676 0160 150 210 353 S222
```
