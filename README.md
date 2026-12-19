# Blob ID Card

An electronic ID card you wear on a lanyard. A jelly pet called Blob hangs from a rope on the screen, and he really swings when you walk.

![Blob ID card render](docs/images/render-front.png)

![Blob swinging, getting dizzy and calming down](docs/images/swing.gif)

![Exploded view](docs/images/render-exploded.png)

*The screens are from the simulator and the card is a 3D render. Real photos coming once the parts arrive.*

This is day 1 of a one-gadget-a-day challenge.

## What it does

- A tilt sensor feels how the card moves, and that moves Blob. Walk and he swings, tilt and he hangs to the side, shake and he gets dizzy.
- A second small screen shows the name, what Blob thinks about it all, and a live line of how far he is swinging.
- The page button switches between Blob, an ID page and a QR code that opens a GitHub profile.
- The poke button gives Blob a shove. Hold it to change the colours.
- He falls asleep if the card lies still for 30 seconds, and the card switches itself off after 3 minutes.

| Hanging around | Walking | Shaken |
|---|---|---|
| ![calm](docs/images/screen-calm.png) | ![walking](docs/images/screen-whee.png) | ![dizzy](docs/images/screen-dizzy.png) |
| **Lying flat on a table** | **Upside down** | **Asleep** |
| ![floating in space](docs/images/screen-floating.png) | ![upside down](docs/images/screen-upside-down.png) | ![asleep](docs/images/screen-asleep.png) |
| **ID page** | **QR code** | |
| ![ID page](docs/images/screen-id.png) | ![QR code](docs/images/screen-qr.png) | |

There are 5 colour sets, and the card remembers the one you picked:

![Five colour sets](docs/images/colours.png)

## Controls

| Control | Short press | Hold |
|---|---|---|
| PAGE | Next page: Blob, ID, QR code | Switch off. Press it again to switch on |
| POKE | Shove Blob | Change the colours |
| Switch on the back | Disconnects the battery | |

## Try it without hardware

Download the repo and open `simulator/index.html` in a browser. Drag the card around, shake it, lay it flat or turn it over.

The simulator isn't a copy. It runs the same C++ code as the card, compiled for the browser, so what you see is what the card does.

## How it works

1. The tilt sensor (an MPU6050) measures the pull on the card for every frame, in all three directions.
2. The opposite of that is the gravity Blob feels. Because it includes your own movement, walking makes him swing without any special code for walking.
3. Blob's body is a ring of 20 points joined by springs, and the rope is a chain of 7 points. Their physics runs 240 times a second. The rope can pull but not push, so it goes slack when he flies up.
4. The big screen is drawn at 120 x 140 and then doubled to 240 x 280, which gives it the chunky pixel look.
5. Sending a whole picture to the small screen would make Blob stutter, so it gets one of its 8 strips per frame.

What decides his mood:

| Mood | When |
|---|---|
| Whee | He is swinging fast |
| Dizzy | The card is shaken hard |
| Floating | The card lies flat, so there is no "down" on the screen |
| Wrong way up | The card is upside down |
| Asleep | Nothing has moved for 30 seconds |

## Make it yours

Change these in `src/config.h`:

| Setting | What it is |
|---|---|
| `CARD_NAME`, `CARD_ROLE` | Your name and what you do |
| `CARD_TITLE`, `CARD_NUMBER`, `CARD_ISSUED` | The text on the ID page |
| `CARD_LINK` | Where the QR code goes. Run `python tools/gen_qr.py` afterwards |
| `NAP_AFTER_S`, `OFF_AFTER_S` | How long until Blob sleeps and the card switches off |

To put your own photo on the ID page instead of Blob, run `python tools/gen_portrait.py photo.jpg`. It turns the photo into 48 x 48 pixel art.

The name cut into the case is `NAME` in `hardware/card.py`. Strangers can read this card, so don't put an address, phone number or school on it.

## Bill of materials

Also in [BOM.csv](BOM.csv) with notes. Nothing has been ordered yet, so **all prices are estimates**. Links marked "search" open a list of sellers.

| # | Part | Qty | Price | Link |
|---|------|-----|-------|------|
| 1 | Seeed XIAO ESP32-S3 (not the Sense version) | 1 | $8.00 | [Seeed](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html) |
| 2 | 1.69" colour screen, ST7789, 240x280, 8 pins | 1 | $3.00 | [AliExpress](https://www.aliexpress.com/item/1005003762571358.html) |
| 3 | 0.96" OLED, SSD1306, I2C, 4 pins | 1 | $2.00 | [search](https://www.aliexpress.com/w/wholesale-0.96-oled-ssd1306-i2c-4pin.html) |
| 4 | MPU6050 tilt sensor (GY-521) | 1 | $2.00 | [search](https://www.aliexpress.com/w/wholesale-gy-521-mpu6050.html) |
| 5 | LiPo battery 503040, 600 mAh, **with protection** | 1 | $4.00 | [search](https://www.aliexpress.com/w/wholesale-503040-600mah-3.7v-protection.html) |
| 6 | Perfboard, 6 x 8 cm, double sided | 1 | $1.00 | [search](https://www.aliexpress.com/w/wholesale-6x8cm-perfboard-double-sided.html) |
| 7 | Push button, 6 x 6 x 9 mm | 2 | $0.20 | [search](https://www.aliexpress.com/w/wholesale-6x6x9mm-tactile-switch.html) |
| 8 | Slide switch SS12D00, 4 mm lever | 1 | $0.20 | [search](https://www.aliexpress.com/w/wholesale-ss12d00g4-slide-switch.html) |
| 9 | Thin insulated wire, 30 AWG | 1 | $2.00 | [search](https://www.aliexpress.com/w/wholesale-30awg-wrapping-wire.html) |
| 10 | M2 x 14 mm self-tapping screws | 4 | $0.40 | [search](https://www.aliexpress.com/w/wholesale-m2-14mm-self-tapping-screw.html) |
| 11 | Double-sided foam tape | 1 | $0.50 | |
| 12 | Lanyard | 1 | $1.00 | [search](https://www.aliexpress.com/w/wholesale-lanyard-id-card.html) |
| 13 | 3D-printed case, under 30 g | 1 | $1.00 | printed from `hardware/stl/` |
| 14 | Shipping | 1 | $10.00 | |
| | **Total including shipping** | | **$35.30** | |

You also need a USB-C cable, a soldering iron and solder.

## Wiring

![Wiring diagram](docs/images/wiring.svg)

| Part | Pin | XIAO | GPIO |
|---|---|---|---|
| Big screen | VCC / GND | 3V3 / GND | |
| | SCL | D8 | 7 |
| | SDA | D10 | 9 |
| | RES | D2 | 3 |
| | DC | D1 | 2 |
| | CS | D0 | 1 |
| | BLK | D3 | 4 |
| Small screen and tilt sensor | VCC / GND | 3V3 / GND | |
| | SDA | D4 | 5 |
| | SCL | D5 | 6 |
| Page button | one side / other side | D9 / GND | 8 |
| Poke button | one side / other side | D7 / GND | 44 |
| Battery | red, through the switch | BAT+ | |
| | black | BAT- | |

The small screen and the tilt sensor share two wires. That works because each has its own address. On the big screen, SCL and SDA are just the names printed on the board: it uses SPI, so it gets its own pins.

To use different pins, change them in `src/config.h`.

### Where everything goes on the board

There is no custom circuit board. Everything sits on a normal perfboard and is joined with thin wires on the back.

![Soldering map, front and back](docs/images/board-map.svg)

## Putting it together

1. **Test first.** Connect the parts on a breadboard, upload the code and make sure it works before you solder.
2. Solder the battery wires to the BAT+ and BAT- pads under the XIAO **before** you mount it, because you can't reach them afterwards. Don't connect the battery yet.
3. Solder the two screens and the buttons to the front, and the XIAO, the tilt sensor and the switch to the back. Follow the soldering map.
4. Cut every pin short on both sides. They need to be under 1.5 mm where another part sits on top.
5. Join the pins with thin wire, following the wiring table.
6. Check with a multimeter that 3V3 and GND aren't connected to each other, and neither are BAT+ and BAT-.
7. Cover the area under the battery with tape, then stick the battery on with foam tape. Nothing sharp may touch it.
8. With the switch off, connect the battery: black to BAT-, red to the switch.
9. Put the board in the front of the case, close the back and put in the four screws. They go through the board and hold everything.

### Battery safety

- Use a battery with a protection board, and check red and black with a multimeter. Some sellers swap them.
- The card only charges while the switch on the back is **on**. An empty 600 mAh battery takes roughly 6 to 7 hours.
- Don't leave it charging unattended, and stop using a battery that is swollen, bent or damaged.
- It should run for roughly 5 hours with the screens on. That's a calculation, not a measurement.

## Case

| Back | Inside |
|---|---|
| ![back](docs/images/render-back.png) | ![inside](docs/images/render-inside.png) |

The card is 84 x 64 x 18 mm, plus the loop for the lanyard. It prints in two parts and shouldn't need supports:

| File | What it has |
|---|---|
| `hardware/stl/case_front.stl` | Windows for both screens, button holes, USB opening, lanyard loop. Print it face down |
| `hardware/stl/case_back.stl` | Four posts that press on the board, a slot for the switch. Print it flat side down |

Sizes differ a little between sellers, so measure your screens first. All sizes are at the top of `hardware/card.py`. It hasn't been test-printed yet.

## 3D model

| File | What it is |
|---|---|
| [`hardware/step/id_card_assembly.step`](hardware/step/id_card_assembly.step) | The full card with all the electronics. Opens in Fusion, FreeCAD, Onshape and others |
| `hardware/step/case_front.step`, `case_back.step` | Just the case parts |
| [`hardware/card.py`](hardware/card.py) | The source. The model is made with CadQuery, so it's a Python script and not a Fusion or FreeCAD file |

The script also checks that no two parts overlap. The electronics are simplified models at typical sizes.

## How to set it up

1. Install VS Code with the PlatformIO extension and open this folder.
2. Plug in the XIAO and press Upload.
3. The first time, the card asks you to hold it upright and keep still. That's how it learns which way round the tilt sensor is soldered.

## If something goes wrong

| Problem | Try this |
|---|---|
| The upload can't find the board | It's probably switched off. Hold the B (boot) button on the XIAO while you plug it in |
| The big screen is blank | Check RES, DC, CS and BLK |
| The picture is shifted, with a strip of noise | Change `TFT_OFFSET_Y` in `src/config.h` to 0 |
| The small screen is blank | Some use address `0x3D`. Change `OLED_ADDR` |
| "No tilt sensor" | Check SDA and SCL, and that it gets 3V3 |
| Blob falls the wrong way | Hold POKE while switching on, to teach it which way is up again |
| It doesn't charge | Put the switch on the back to on |

## Tests

`python tools/build_sim.py --test` runs 20 checks on the code without any hardware. They cover tilting, walking, shaking, sleeping, both buttons and an hour of random shaking.

## What's in this repo

| Folder | What's inside |
|---|---|
| `src/` | The code. `main.cpp` talks to the hardware, `Card.cpp` does the pages and moods, `Blob.cpp` is the physics |
| `simulator/` | The browser version |
| `hardware/` | The 3D model, its source and the files to print |
| `test/` | The checks |
| `tools/` | Scripts that make the font, QR code, photo, simulator, pictures and diagrams |
| `docs/images/` | Pictures and diagrams |

## What's next

The code compiles and the checks pass, but it hasn't run on real hardware yet.

- Order the parts and build it
- Measure the real battery life
- Show how full the battery is (the XIAO can't measure that without two extra resistors)
- Make a thinner version with a custom circuit board

## Credits

- Inspired by the electronic ID card by Shahbazov ([@ayxanium on TikTok](https://www.tiktok.com/@ayxanium)). The code, the case and Blob are made from scratch.
- Graphics: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
- 3D model: [CadQuery](https://github.com/CadQuery/cadquery)
