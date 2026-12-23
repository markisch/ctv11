# Showing pictures with FTV

FTV is Ron Lebel's own program for the Color TV. It shows photographs in 16 shades of gray. With the
help of SPIRO, 16 other colors are possible too.

![A photo of a turtle on a rock, in shades of gray](../images/turtle-photo.png)
![The same photo in color](../images/turtle-photo-color.png)

## Converting a picture

[tools/ftv-picture.py](../../tools/ftv-picture.py) converts any common picture into the Stanford
format that FTV reads. It needs Python 3 and the library Pillow.

```
python3 tools/ftv-picture.py --preview preview.png photo.jpg logop/plama.1
```

It makes the picture as large as FTV allows. The buffer of FTV is small, so a wide picture can't be
high.

| Width | Largest height |
|---|---|
| 256 | 405 |
| 384 | 276 |
| 544 | 196 |

| Option | Meaning |
|---|---|
| `-c`, `--color` | Use 16 colors, and print the commands for SPIRO that load them |
| `-p`, `--preview` | Also save a picture of what the TV will show |
| `-k`, `--keep-contrast` | Do not stretch the contrast to the full range |
| `-s`, `--saturation` | Make the colors stronger, for example 1.5 |

## Getting it to run

Two files have to be brought to ITS, for example on a tape written with
[itstar](https://github.com/PDP-10/itstar).

| File on ITS | Source |
|---|---|
| `LOGOP; FTV 35` | [ftv.35](https://github.com/larsbrinkhoff/mit-logo-and-sits-raw-files/blob/46f84b2368a14b6ac59b14bbb751028ba4468808/files/3100055/rjl/ftv.35) |
| `LOGOP; PLAMA 1` | your picture, already in the format of itstar |

FTV only knows the names `PLAMA`, `PLAMA2`, `PLAMA3`, `PLAMA4`, `BILL` and `CANDY`, and shows them
in this order. If you bring more than one picture, use these names.

With `ctv11` running, type these lines on an ordinary terminal. `$` stands for the escape key, and
there is no return after `$g`.

```
:midas logop;ftv bin_logop;ftv
:job ftv
:load logop;ftv bin
aitv/-1
beg$g
sfpix$g
```

`aitv` selects the Color TV. `beg$g` sets the TV up and clears it. FTV then looks for another kind
of picture and stops with `.VAL 0`, because there is none. Wait for this before you type `sfpix$g`,
which draws your picture. A few stray points below it are an error of FTV.

The picture stays for ten seconds. Then FTV clears the screen and stops again. To keep the picture,
stop FTV with `^Z` when it is complete. For the next picture, type `beg$g` and `sfpix$g` again.

## In color

FTV always loads 16 grays into the color map. SPIRO can replace them.

1. Convert the picture with `--color`, and keep the commands that are printed.
2. Show it with FTV as above, and stop FTV with `^Z` in time. The colors are wrong at this point.
3. Start SPIRO as described in [doc/spiro](../spiro/README.md), but do not clear the TV with `Z`.
4. Type the commands. Each one ends with a space.

This only works if starting SPIRO keeps the picture. `ctv11` does so, but whether the real TV did is
not known.
