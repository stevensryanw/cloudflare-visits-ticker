# Print and assemble

Get the bare board working over USB-C first. See the [README](../README.md#build-it).

![The five printed parts](../images/case-parts.jpg)

> [!NOTE]
> The case has not been test-printed yet. Its size comes from LilyGO's CAD files and photos, so some heights at the back of the board are estimates.

## Check the battery first

Do this **before printing**, in case you have to exchange the battery for another size. A battery wired the wrong way round can wreck the board, and touching its two contacts together can start a fire.

1. Set a multimeter to DC volts, 20 V range.
2. Touch one probe to each metal contact in the battery's plug. Don't let the tips touch each other.
3. If the reading has no minus sign, the red probe is on **+**. Expect 3.5 to 4.2 V.
4. Hold the plug beside the board's **BAT** socket without pushing it in. Its + must line up with the **+** printed there.
5. Measure the battery. The case fits one up to **68 × 42 × 13.1 mm**.
6. Measure the BAT socket. The case fits one up to about **4.6 mm** tall.

**If + and − are swapped or the plug is a different shape, stop.** Don't force it, cut it or rewire it. Exchange it for one that matches. The seller says its wiring suits *most* LilyGO boards, which is not the same as yours. Its page didn't mention safety certification, so ask.

## Print

| File | Print | Settings |
|---|---|---|
| `hood.stl` **or** `hood-threaded-inserts.stl` | 1 | 3 walls, 20% infill |
| `base.stl` | 1 | 3 walls, 20% infill |
| `bracket.stl` | 1 | 3 walls, 20% infill |
| `button-cap.stl` | 2 | 3 walls, 100% infill, 0.12 mm layers if you can |

- The STLs are in millimetres and already turned the right way up for printing. No supports.
- PETG or ABS copes better with heat. PLA works for a cool desk, but keep it out of the sun and hot cars.
- Only the hood differs between the two versions. The other parts fit both.
- Bambu X1C owners can open `visits-ticker-case-bambu-x1c.3mf` for the version without inserts. It has black PLA for the case and gray for the buttons. Match the filaments to your own and slice it again before printing.
- **Print the bracket and caps first** and try them against your board.

## First charge

The board charges the battery through its own USB-C port, at about 0.4 A by its circuit diagram. Expect roughly 10 to 12 hours from empty.

Do the first charge **before you assemble the case**, outside it, on a surface that won't burn, and stay nearby. Unplug it and stop using it if it gets hot, swells or smells.

## Screws, inserts and feet

![Where the screws and feet go](../images/fasteners.jpg)

Both versions use the same **two M3 × 8 mm screws**. Pick a hood:

| Print | How the screws hold | Choose it if |
|---|---|---|
| `hood.stl` | Each screw cuts its own thread in a 2.6 mm hole | You want the fewest parts, and won't open it often |
| `hood-threaded-inserts.stl` | Each screw goes into a brass insert | You expect to open it often, and have a soldering iron |

| | Where it goes | What it does |
|---|---|---|
| **Screw 1** | Inside the hood, through the end of the bracket into a round post | Holds the bracket, which holds the board |
| **Screw 2** | Underneath, through the front corner of the base into a block inside the hood | Holds the case shut |
| **Feet** | In the four round hollows underneath | Stop it sliding when you press a button |

- **Head:** button head or pan head, no more than 6 mm wide and 1.8 mm high. A tall socket cap head would stick out underneath.
- **Length:** exactly 8 mm. A longer one could reach the battery.
- **Driving them in:** go slowly and straight, and stop as soon as each is snug.
- **Without inserts:** too tight will strip the plastic. When you put one back, turn it backwards until it drops into its old thread, then tighten. That way, it won't cut a second one.

### Fitting the inserts

Only for `hood-threaded-inserts.stl`. Do this first, with nothing else in the hood.

![Where the two threaded inserts go](../images/inserts.jpg)

You need two **M3 heat-set inserts, 4 mm long, made for a 4 mm hole** (about 4.6 mm across the outside). Longer ones won't sit flush.

1. Set a soldering iron to about 220 °C for PLA, or 245 °C for PETG. An insert tip helps.
2. Rest an insert on the hole and let the iron's weight sink it slowly. Keep it straight.
3. Stop when it's level with the plastic. Press it flat with something metal for a few seconds.
4. Let it cool, then check that a screw turns in by hand.

The iron and fresh plastic are hot, so work somewhere airy. Printers vary, so try an insert in a scrap print with a 4 mm hole first.

## Assemble

Unplug USB-C and the battery first.

1. **Caps.** Lay the hood on its sloping face on a soft cloth. Drop each cap in with its rounded end down. Both should slide freely.
2. **Board.** Peel the film off the screen. With the screen down, lower the board between the ribs about 3 mm away from the USB-C opening, then slide it toward that wall until the socket sits in the opening.
3. **Bracket.** Lower it over the board about 1.5 mm away from the same wall, then slide it toward the wall so that its end goes under the small ledge. Fasten it with **screw 1** and stop as soon as it's snug.
4. **Test the buttons.** Press both caps from the front. Each should click and spring back. If one sticks, fix it now, because a held button drains the battery.
5. **Battery.** Put two strips of thin double-sided tape on the floor of the base, behind the fence. Press the battery down gently, with its lead toward the fence and the USB-C side. Never use one that's dented or swollen, and keep sharp tools away.
6. **Plug it in.** With USB-C **unplugged**, bring the plug through the large opening in the bracket. Push it into BAT by its plastic body, not its wires. If anything gets warm, unplug it at once.
7. **Base.** Lay the lead in the dip in the fence. Keep the base flat and slide it in from behind until its back is flush. If it stops early, take it out and move the lead. Don't push harder.
8. **Finish.** Fasten the base from below with **screw 2**, and stop as soon as it's snug. Stick a foot in each of the four round hollows.

## Turn on the battery percentage

The normal software always says "USB". With a battery fitted, install the battery version, which shows a percentage and stops at empty. Hold one button for 3 seconds to keep the board awake, then:

```bash
esptool --chip esp32s3 --port YOUR_PORT write-flash 0x10000 ticker-battery-update.bin
```

This version hasn't been tested with a real battery yet.

## If it freezes

It should restart by itself within 15 seconds. If not, hold both buttons for 10 seconds. If that does nothing, unplug USB-C, unscrew the base and unplug the battery for a moment.
