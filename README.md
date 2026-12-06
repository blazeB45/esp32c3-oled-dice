# Two animated dice on a 0.91" OLED with an ESP32-C3 SuperMini

Two dice are thrown on a 128x32 SSD1306 OLED, over and over: they slide in with an ease-out, tumble through random faces, bounce and land, and the sum is shown between them. Two versions share the same hardware:

| Version | Sketch | Look |
|---|---|---|
| Flat | `oled_dice_flat/oled_dice_flat.ino` | Two 26 px dice with rounded corners |
| 3D | `oled_dice_3d/oled_dice_3d.ino` | Isometric cubes with a top face and a stippled side face, flying in on an arc |

![Flat dice, animation rendered from the sketch's drawing code](docs/dice-flat-simulated.gif)
![3D dice, animation rendered from the sketch's drawing code](docs/dice-3d-simulated.gif)

The animations above are rendered by running the sketches' drawing code against the Adafruit GFX library on a PC with a mock display, not photographed.

## Wiring

| OLED | ESP32-C3 SuperMini |
|---|---|
| VCC | 3.3 V |
| GND | GND |
| SDA | GPIO8 |
| SCL | GPIO9 |

The OLED is a 0.91" SSD1306, 128x32, I2C address `0x3C`.

## Build

Arduino IDE with the ESP32 board package (`ESP32C3 Dev Module`) and the libraries **Adafruit SSD1306** and **Adafruit GFX Library** (Adafruit BusIO installs with them). Open one of the two sketches and upload. A new throw starts automatically; if the display is not found, the sketch stops without a message, so check the wiring and the I2C address.

## How a throw works

1. The result is chosen first with `random(1, 7)`, seeded from the hardware random number generator. The faces shown during the animation are only decoration.
2. Slide-in with a quadratic ease-out (`1 - (1 - t)^2`), so the dice start fast and slow down.
3. Tumble: random faces flicker, slowing down (flat) or cycling at a falling rate (3D).
4. Bounce, then the final faces and the sum.

A new throw starts about every 7 seconds (flat) or 6 seconds (3D).

## License

Choose a license (for example MIT) before publishing.
