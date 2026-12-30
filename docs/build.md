# Print and assemble

Get the bare board working over USB-C first. See the [README](../README.md#build-it).

![The five printed parts](../images/parts.jpg)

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
| `hood.stl` | 1 | 3 walls, 20% infill |
| `base.stl` | 1 | 3 walls, 20% infill |
| `bracket.stl` | 1 | 3 walls, 20% infill |
| `button-cap.stl` | 2 | 3 walls, 100% infill, 0.12 mm layers if you can |

- The STLs are in millimetres and already turned the right way up for printing. No supports.
- PETG or ABS copes better with heat. PLA works for a cool desk, but keep it out of the sun and hot cars.
- Bambu X1C owners can open `visits-ticker-case-bambu-x1c.3mf`, which has black PLA for the case and gray for the buttons. Match the filaments to your own and slice it again before printing.
- **Print the bracket and caps first** and try them against your board.

## First charge

The board charges the battery through its own USB-C port, at about 0.4 A by its circuit diagram. Expect roughly 10 to 12 hours from empty.

Do the first charge **before you assemble the case**, outside it, on a surface that won't burn, and stay nearby. Unplug it and stop using it if it gets hot, swells or smells.

## Assemble

Unplug USB-C and the battery first.

1. **Caps.** Lay the hood on its sloping face on a soft cloth. Drop each cap in with its rounded end down. Both should slide freely.
2. **Board.** Peel the film off the screen. With the screen down, lower the board between the ribs about 3 mm away from the USB-C opening, then slide it toward that wall until the socket sits in the opening.
3. **Bracket.** Lower it over the board about 1.5 mm away from the same wall, then slide it toward the wall so that its end goes under the small ledge. Fasten it with one M3 × 8 mm screw and stop as soon as it's snug.
4. **Test the buttons.** Press both caps from the front. Each should click and spring back. If one sticks, fix it now, because a held button drains the battery.
5. **Battery.** Put two strips of thin double-sided tape on the floor of the base, behind the fence. Press the battery down gently, with its lead toward the fence and the USB-C side. Never use one that's dented or swollen, and keep sharp tools away.
6. **Plug it in.** With USB-C **unplugged**, bring the plug through the large opening in the bracket. Push it into BAT by its plastic body, not its wires. If anything gets warm, unplug it at once.
7. **Base.** Lay the lead in the dip in the fence. Keep the base flat and slide it in from behind until its back is flush. If it stops early, take it out and move the lead. Don't push harder.
8. **Finish.** Fasten the base from below with the other M3 × 8 mm screw. A longer one could reach inside. Stick on the feet.

## Turn on the battery percentage

The normal software always says "USB". With a battery fitted, install the battery version, which shows a percentage and stops at empty. Hold one button for 3 seconds to keep the board awake, then:

```bash
esptool --chip esp32s3 --port YOUR_PORT write-flash 0x10000 ticker-battery-update.bin
```

This version hasn't been tested with a real battery yet.

## If it freezes

It should restart by itself within 15 seconds. If not, hold both buttons for 10 seconds. If that does nothing, unplug USB-C, unscrew the base and unplug the battery for a moment.
