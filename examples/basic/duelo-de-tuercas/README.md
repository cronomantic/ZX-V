**English** · [Español](README.es.md)

# Duelo de Tuercas

An artillery game (*nut duel*) in ZX-V BASIC, by **Tranqui69 (MindStorm
Games)**, 2026: two robots, each on top of a skyscraper, throw nuts at each
other over the city. Its author publishes it with its listing at
[casioriginal.com/zxv](https://casioriginal.com/zxv/), under the MIT licence
([LICENSE](LICENSE)), and let us bring it to ZX-V as it is. A way to see mode
1 (512 x 384), sprites made with `GRAB` from the listing itself, `PIXEL` to
find where the nut hits, `KEY` and `JOY` to aim, and BASIC's trigonometry. Its texts are in
Spanish.

| File | Contents |
|---|---|
| `duelo-de-tuercas.bas` | The program, as text with line numbers |
| `LICENSE` | The MIT licence, with the author's copyright notice |

## Trying it

`duelo-de-tuercas.bas` is a text listing: there is no need to convert it.
Copy it to the card and type:

```
LOAD "duelo-de-tuercas"
RUN
```

It is also on the machine's ROM disk: `LOAD "ROM:duelo-de-tuercas"` and
`RUN`.

| Key | Joystick | What it does |
|---|---|---|
| 1, 2, 3 | | On the menu: against the machine, two players or back to BASIC |
| Up and down arrows | Up and down | On the menu, move the marker; when aiming, raise and lower the angle (0 to 90 degrees) |
| Left and right arrows | Left and right | When aiming, lower and raise the strength (1 to 100) |
| Enter or Space | Button 1 | On the menu, choose the marked option; when aiming, throw the nut |
| Esc | | Stops the program (BREAK) |

Holding a direction changes the number faster and faster. Each robot starts
aiming with what it used on its previous throw. Either joystick works. The
joystick, the selector and the menu marker were added when it was brought to
ZX-V; before, the angle and the strength were typed in.

## How to play

Every round starts with a new city: buildings of random heights and widths,
with their windows lit or dark, and a wind that may blow either way. At the
top, the score line shows which way it blows and how hard.

On your turn you choose the angle and the strength. The nut flies in a
parabola: if it goes too high it leaves the screen, but it comes down in the
end. Every hit on a building opens a crater, and later throws can go
through the gap. If the nut lands near a robot, it destroys it, even if it
is your own. The first to score three hits wins.

Against the machine, the green robot corrects its aim from where its last
throw landed.
