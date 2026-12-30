# Board notes: LilyGO T-Display S3 AMOLED V1.0 (H619)

Checked with `hwtest` on 2026-12-29, except where the result is empty.

| Check | Expected | Result |
|---|---|---|
| Text is upright with USB-C on the left | Yes | Upside down with rotation 0, so `SCREEN_ROTATION` is 2 |
| Which button is Pin 0 / Pin 21, with USB-C on the left | One upper, one lower | Pin 0 is upper, Pin 21 is lower |
| Screen stays readable with pin 38 off | Yes | Yes, so it is a V1.0 board and the pin is kept off |
| Each button wakes it, 10 times out of 10 | Yes | |
| "USB yes" on a computer / on a charger | Yes / no | |
| Battery reading compared with a multimeter | Within 50 mV | needs the battery |
| Current awake / asleep | About 100 mA / 0.3 mA or less | needs a meter |
