# ctv11

`ctv11` emulates the Color TV of the MIT Logo Group, built by Ron Lebel in the 1970s. Also known
as the [Logo TV](https://gunkies.org/wiki/Bit-mapped_display), it was a raster display with 576 
by 454 pixels in 16 colors. It was attached to a PDP-11/45, and programs on the AI Lab's PDP-10
could draw on it. With `ctv11`, they can do so again: it connects to the PDP-10 emulator of
[Open SIMH](https://github.com/open-simh/simh), which runs the ITS operating system, and 
displays its graphical output in a window.

![A garden at night with a tree, three flowers and a golden moon](doc/images/garden.png)

This picture was drawn by LLOGO on ITS, a Logo of the 1970s written in Lisp with a color turtle. The
program is in [doc/garden.logo](doc/garden.logo).

![Four figures of nested curves in many colors](doc/images/spiro.png)

These four figures were drawn by SPIRO, a program by Ken Harrenstien that works like the Spirograph
toy. Each figure has up to 12 colors. [doc/spiro](doc/spiro/README.md) has the commands for them.

![A photo of a turtle on a rock, in shades of gray](doc/images/turtle-photo.png)
![The same photo in color](doc/images/turtle-photo-color.png)

These photos of another turtle are shown by FTV, Ron Lebel's own program for the Color TV. FTV itself
only knows 16 shades of gray. For the second photo, SPIRO then loaded 16 other colors into the color
map. [doc/ftv](doc/ftv/README.md) tells how to convert and show other pictures.

## Building

You need a C compiler, CMake, SDL2 and libpng.

| System | Install with |
|---|---|
| Debian, Ubuntu | `apt install gcc make cmake libsdl2-dev libpng-dev` |
| Fedora, AlmaLinux | `dnf install gcc make cmake SDL2-devel libpng-devel` |
| Windows with [MSYS2](https://www.msys2.org) | `pacman -S mingw-w64-clang-x86_64-{clang,cmake,ninja,sdl2-compat,libpng}` |

Then type this in the folder of this README. On Windows, use the CLANG64 shell of MSYS2.

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The last command runs the tests. The program is `build/ctv11`. It has been tested on Windows and on
AlmaLinux 9.

## Setting up the PDP-10

You need Open SIMH's `pdp10-ka` and a disk image of ITS. The project
[PDP-10/its](https://github.com/PDP-10/its) tells how to get both.

The Color TV belongs to the PDP-11 with the number 4. Add these lines to the start file of
`pdp10-ka`, before the line that boots. The first one may be there already.

```
set ten11 enabled
at -u ten11 line=4,10014
```

Start `pdp10-ka` and `ctv11` in any order. `ctv11` waits for the PDP-10 and connects again if the
connection is lost. You can close it at any time without disturbing ITS.

## A first drawing

LLOGO is on the disks, but with the turtle for black and white TVs. The color turtle comes from the
same source file and has to be compiled once. Log in to ITS on an ordinary terminal, not on a TV,
and type these lines. `^G` and `^Z` are control characters, and the others end with the return key.

```
:cwd llogo
:complr
^G
(setq color t)
(load 'ioc)
(load 'define)
(maklap)
llogo;ctvrtl fasl_llogo;tvrtle 542
^Z
:kill
```

Wait for the next `_` before `^Z`. The compiler is done then. Now start LLOGO, answer `NO` to its
questions, and load the color turtle.

```
:llogo
LISP
(FASLOAD CTVRTL FASL DSK LLOGO)
(LOGO)
```

LLOGO complains about symbol space while loading. You can ignore this. These commands draw a
star and a striped circle.

```
STARTDISPLAY
PENCOLOR "RED"
REPEAT 5 FD 300 RT 144
PENCOLOR "CYAN"
PENUP
SETXY 0 (-250)
PENDOWN
CIRCLE 100
SHADE "HORIZLINES"
```

![A red star, and a circle with cyan stripes and the turtle in it](doc/images/star-and-circle.png)

For the garden at the top of this page, type in the procedures of [doc/garden.logo](doc/garden.logo)
and then `GARDEN`. The tree and the flowers take a while to grow.

## Options and keys

```
ctv11 [-d] [-h] [-i port] [-n] [-p port] [-s scale] [host]
```

| Option | Meaning |
|---|---|
| `-d` | Print every access of the PDP-10 to the Color TV, for finding errors in programs |
| `-h` | Show the options |
| `-i port` | Send the current picture in PPM format to every program that connects to this port from the same computer |
| `-n` | Open no window |
| `-p port` | Port of line 4 in the start file of `pdp10-ka`, default 10014 |
| `-s scale` | Size of the window, 1 to 4, default 1 |
| `host` | Computer that runs `pdp10-ka`, default 127.0.0.1 |

| Key | Meaning |
|---|---|
| `S` | Save the picture as a PNG file in the current directory |
| `F11` | Switch between window and full screen |

The Color TV had no keyboard of its own for these programs. Type your commands on the terminal.

## If something goes wrong

- **The title says "waiting for the PDP-10".** Check that `pdp10-ka` runs, that its start file has
  the two lines above, and that the port is the same on both sides.
- **The window stays black.** This is normal until a program draws. In LLOGO, type `STARTDISPLAY`.
- **LLOGO draws nowhere.** You may have the turtle for another display. Answer `NO` to its questions
  and load the color turtle as shown above.
- **`ctv11` can't use the port for the picture.** Another program has it. Choose another number for
  `-i`.
- **The program doesn't start on Windows.** It needs the libraries of MSYS2. Start it from the
  CLANG64 shell.

## How accurate is it?

No manual of the Color TV is known. [doc/hardware.md](doc/hardware.md) describes the hardware as far
as the programs of the time show it, and tells what is known and what is assumed. If you know more,
or have another program that used this TV, please get in touch.

## Credits

- Ron Lebel built the Color TV.
- Henry Lieberman wrote the color turtle of LLOGO.
- Ken Harrenstien wrote SPIRO.
- Lars Brinkhoff found and published many of the sources, wrote the 10-11 interface in Open SIMH and
  its emulation of the black and white TVs of the Logo Group.
- Angelo Papenhoff's [tv11](https://github.com/aap/pdp11), an emulator of the AI lab's Knight TV,
  was the model for the connection to the PDP-10.
- The turtle photo was taken by Fred Ward in July 1972. It is in the public domain and comes from the
  [US National Archives](https://commons.wikimedia.org/wiki/File:SOFT_SHELL_TURTLE_-_NARA_-_544487.jpg).

[doc/ai-disclaimer.md](doc/ai-disclaimer.md) tells how AI was used for this program.

## License

MIT, see [LICENSE](LICENSE).
