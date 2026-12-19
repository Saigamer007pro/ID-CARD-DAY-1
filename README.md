# Electronic ID Card

A black ID card you wear on a lanyard, with your photo on a real screen. It also has a pet called Blob, who hangs from a rope and swings when you walk.

![ID card render, photo page](docs/images/render-front.png)

![ID card render, Blob page](docs/images/render-blob.png)

![Exploded view](docs/images/render-exploded.png)

*These are 3D renders, and the screens are from the simulator. Real photos coming once the parts arrive.*

This is day 1 of a one-gadget-a-day challenge.

## What it does

The big screen has three pages:

| Your photo | Blob | QR code |
|---|---|---|
| ![photo page](docs/images/screen-photo.png) | ![Blob page](docs/images/screen-calm.png) | ![QR code page](docs/images/screen-qr.png) |
| The first thing people see | Swings when you walk | Opens a GitHub profile |

The small screen next to it shows the name, and a live line of how far Blob is swinging.

## Controls

| Button | Press | Hold |
|---|---|---|
| **NEXT** | Go to the next page: photo, Blob, QR code | Switch off. Press it again to switch on |
| **PUSH** | Give Blob a push so he swings | Change Blob's colours |

The small switch on the back disconnects the battery.

## Blob

![Blob swinging, getting dizzy and calming down](docs/images/swing.gif)

A tilt sensor feels how the card moves, and that moves Blob. Walk and he swings, tilt and he hangs to the side, shake and he gets dizzy. He falls asleep if the card lies still for 30 seconds, and the card switches itself off after 3 minutes.

| Walking | Shaken | Asleep |
|---|---|---|
| ![walking](docs/images/screen-whee.png) | ![dizzy](docs/images/screen-dizzy.png) | ![asleep](docs/images/screen-asleep.png) |
| **Lying flat on a table** | **Upside down** | |
| ![floating in space](docs/images/screen-floating.png) | ![upside down](docs/images/screen-upside-down.png) | |

There are 5 colour sets, and the card remembers the one you picked:

![Five colour sets](docs/images/colours.png)

## Try it without hardware

Download the repo and open `simulator/index.html` in a browser. Click **Try your photo** to see yourself on the card. The photo stays in your browser and isn't uploaded. You can also drag the card, shake it, lay it flat or turn it over.

The simulator isn't a copy. It runs the same C++ code as the card, compiled for the browser, so what you see is what the card does.

## How it works

1. The tilt sensor (an MPU6050) measures the pull on the card for every frame, in all three directions.
2. The opposite of that is the gravity Blob feels. Because it includes your own movement, walking makes him swing without any special code for walking.
3. Blob's body is a ring of 20 points joined by springs, and the rope is a chain of 7 points. Their physics runs 240 times a second. The rope can pull but not push, so it goes slack when he flies up.
4. Blob is drawn at 120 x 140 and then doubled to 240 x 280, which gives him the chunky pixel look. Your photo uses every pixel of the screen.
5. Sending a whole picture to the small screen would make Blob stutter, so it gets one of its 8 strips per frame.

What decides his mood:

| Mood | When |
|---|---|
| Whee | He is swinging fast |
| Dizzy | The card is shaken hard |
| Floating | The card lies flat, so there is no "down" on the screen |
| Wrong way up | The card is upside down |
| Asleep | Nothing has moved for 30 seconds |

## Put your photo on it

1. Run `pip install pillow`, then `python tools/gen_photo.py photo.jpg`.
2. Upload the code to the card again.

The photo is cropped to fit. The simulator shows it too. It's saved as `src/MyPhoto.h` and `simulator/my-photo.png`, which git ignores, so it stays on your computer and your card and doesn't end up on GitHub.

## Make it yours

Change these in `src/config.h`:

| Setting | What it is |
|---|---|
| `CARD_NAME`, `CARD_ROLE` | Your name and what you do |
| `CARD_LINK` | Where the QR code goes. Run `python tools/gen_qr.py` afterwards |
| `NAP_AFTER_S`, `OFF_AFTER_S` | How long until Blob sleeps and the card switches off |

Strangers can read this card, so don't put an address, phone number or school on it.

## Bill of materials

Prices are from AliExpress and Amazon.ae on December 19, 2026. The neck strap, case and shipping are **estimates**. Nothing has been ordered yet. Notes on which option to pick are in [BOM.csv](BOM.csv).

| # | Part | Needed | AED | USD | Link |
|---|------|--------|-----|-----|------|
| 1 | Seeed Studio XIAO ESP32-S3 (not the Sense version) | 1 | 31.03 | $8.45 | [AliExpress](https://www.aliexpress.com/item/1005006987905528.html) |
| 2 | 1.69" colour screen, ST7789, 240x280, SPI, 8 pins | 1 | 12.22 | $3.33 | [AliExpress](https://www.aliexpress.com/item/1005003762571358.html) |
| 3 | 0.96" OLED, SSD1315 (works like SSD1306), 128x64, I2C, 4 pins | 1 | 11.61 | $3.16 | [AliExpress](https://www.aliexpress.com/item/1005005970901119.html) |
| 4 | GY-521 MPU6050 tilt sensor | 1 | 4.35 | $1.18 | [AliExpress](https://www.aliexpress.com/item/1005007169577953.html) |
| 5 | LiPo battery 403030, 3.7 V, 400 mAh, 2 wires | 1 | 66.49 | $18.10 | [search](https://www.amazon.ae/s?k=Liter+energy+battery+403030+400mAh) |
| 6 | Perfboard 5 x 7 cm, double sided | 1 | 4.77 | $1.30 | [AliExpress](https://www.aliexpress.com/item/32888856392.html) |
| 7 | Push button 6 x 6 x 9 mm | 2 (pack of 50) | 7.53 | $2.05 | [AliExpress](https://www.aliexpress.com/item/1005002487399422.html) |
| 8 | Slide switch SS12D00G3, 3 mm handle | 1 (pack of 20) | 10.43 | $2.84 | [search](https://www.aliexpress.com/w/wholesale-SS12D00G3.html) |
| 9 | Thin insulated wire, 30 AWG | 1 (10 x 3 m) | 10.40 | $2.83 | [AliExpress](https://www.aliexpress.com/item/32985143672.html) |
| 10 | M2 x 12 mm round head self-tapping screws | 4 (pack of 100) | 7.68 | $2.09 | [AliExpress](https://www.aliexpress.com/item/1005002306042593.html) |
| 11 | Male header pins, 2.54 mm, 1 x 40 | 14 pins (10 strips) | 6.81 | $1.85 | [AliExpress](https://www.aliexpress.com/item/32973181162.html) |
| 12 | Swivel hooks | 1 (3 sets) | 7.02 | $1.91 | [search](https://www.aliexpress.com/w/wholesale-swivel-snap-hook-black.html) |
| 13 | USB-A to USB-C data cable, 1 m | 1 | 16.80 | $4.57 | [AliExpress](https://www.aliexpress.com/item/1005006167565080.html) |
| 14 | Mini breadboard, 170 points | 1 | 5.95 | $1.62 | [AliExpress](https://www.aliexpress.com/item/1005008325506901.html) |
| 15 | Jumper wires, male to female, 20 cm | 1 (40 wires) | 7.30 | $1.99 | [AliExpress](https://www.aliexpress.com/item/1005008997513936.html) |
| 16 | Neck strap | 1 | 3.67 | $1.00 | [search](https://www.aliexpress.com/w/wholesale-black-neck-lanyard.html) |
| 17 | 3D-printed case (2 parts) | 1 | 3.67 | $1.00 | [case files](https://github.com/Saigamer007pro/ID-CARD-DAY-1/tree/main/hardware/stl) |
| 18 | Clear plastic sheet 24 x 21 mm, 0.5 mm thick | 1 | 0.00 | $0.00 | [search](https://www.aliexpress.com/w/wholesale-0.5mm-clear-pet-sheet.html) |
| 19 | Shipping | 1 | 73.45 | $20.00 | |
| | **Total** | | **291.18** | **$79.27** | |

Only buy the battery if its page says it has a protection board (PCM).

You also need a soldering iron, solder, a multimeter and thin double-sided tape (0.5 mm or less) for the battery and the clear window.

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
| NEXT button | one side / other side | D9 / GND | 8 |
| PUSH button | one side / other side | D7 / GND | 44 |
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
3. Solder the two screens, the buttons and the XIAO to the front, and the tilt sensor and the switch to the back. Follow the soldering map.
4. Cut every pin short on both sides. They need to be under 1.5 mm where another part sits on top.
5. Join the pins with thin wire, following the wiring table.
6. Check with a multimeter that 3V3 and GND aren't connected to each other, and neither are BAT+ and BAT-.
7. Cover the area under the battery with tape, then stick the battery on with thin double-sided tape, 0.5 mm or less. Thick foam tape would squash the battery when you close the case. Nothing sharp may touch it.
8. With the switch off, connect the battery: black to BAT-, red to the switch.
9. Put the board in the front of the case, close the back and put in the four screws. They go through the board and hold everything.
10. Cut the clear plastic to 24 x 21 mm and stick it over the XIAO opening with thin clear double-sided tape or clear craft glue. Keep the glue on the edges, and don't let the plastic stick out past the end of the USB port, or the cable won't go in. Super glue can turn clear plastic cloudy.

### Battery safety

- Use a battery with a protection board, and check red and black with a multimeter. Some sellers swap them.
- The card only charges while the switch on the back is **on**. An empty 400 mAh battery takes roughly 4 to 5 hours.
- Don't leave it charging unattended, and stop using a battery that is swollen, bent or damaged.
- It should run for roughly 3 to 4 hours with the screens on. That's a calculation, not a measurement.

## Case

| Back | Inside |
|---|---|
| ![back](docs/images/render-back.png) | ![inside](docs/images/render-inside.png) |

The card is 74 x 54 x 16.6 mm, plus the loop for the lanyard and 0.5 mm for the clear cover. It prints in two parts and shouldn't need supports:

| File | What it has |
|---|---|
| `hardware/stl/case_front.stl` | Windows for both screens and the XIAO, button holes, USB opening, lanyard loop. Print it face down |
| `hardware/stl/case_back.stl` | Four posts that press on the board, a slot for the switch. Print it flat side down |

The opening for the XIAO gets a thin clear plastic cover, so you can see the board but can't touch it. It isn't printed. It can't be thicker than 0.5 mm, because the USB port sits only 0.6 mm behind the front. The gap for the USB cable stays open, so the card isn't waterproof.

Print the case in black. The words NEXT and PUSH are cut into the front: a white paint pen makes them easy to read.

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
| Blob falls the wrong way | Hold PUSH while switching on, to teach it which way is up again |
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
| [`JOURNAL.md`](JOURNAL.md) | How day 1 went |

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
