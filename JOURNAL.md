---
title: "Electronic ID Card"
author: "Saikrish"
description: "A black ID card on a lanyard with my photo on a screen, and a pet that swings when I walk"
created_at: "2026-12-19"
---

# December 19: Day 1, the electronic ID card

## Brainstorming

I'm starting a challenge: one gadget a day, about 3 hours each. This one took 4. Every gadget has to be its own finished thing with its own hardware, and it can't be too easy.

Today was about designing it: the code, the simulator, the 3D model, the wiring plan and the parts list. I haven't ordered or built it yet. I made it with the help of AI.

### Choosing the idea

I looked at a few ideas first, like a desk dice, a macro pad and a flight radar. Then I remembered a TikTok by Shahbazov (@ayxanium) of an electronic ID card you can carry anywhere. It has a colour screen that shows the person, a small screen with their name, and the little computer showing on the front.

I wanted to add my own thing, so mine has a swing. Blob, the pet from my Desk Buddy, hangs from a rope and swings when I walk.

### Sketching the pages

I drew the card three times in my planner, once for each thing the big screen can show:

- Blob: hanging from his rope.
- Photo: a picture of me, so people know whose card it is.
- Scan: a QR code that people can scan with their phone.

The rest stays the same in all three. The small screen says who I am, the N and P buttons (NEXT and PUSH) are in the middle, and the XIAO shows in the bottom right corner. The lines at the top are the lanyard.

![My three sketches: Blob, the photo and the QR code](docs/images/journal/brainstorm.jpg)

**Time spent brainstorming: 1 hour**

## Hardware decisions

- Board: a Seeed XIAO ESP32-S3. It's tiny, and it can charge a battery by itself.
- Big screen: 1.69 inch, 240 x 280, in colour. It shows my photo, Blob and a QR code.
- Small screen: 0.96 inch OLED for my name.
- Tilt sensor: an MPU6050, so the card can feel how it's moving.
- Controls: two push buttons on the front, and a switch on the back that disconnects the battery.
- Battery: a flat LiPo of about 400 mAh, with a protection board.

Everything goes on a normal 5 x 7 cm perfboard instead of a custom circuit board, because a custom one would take much longer than a day.

| Part | XIAO pins |
|---|---|
| Big screen | D8, D10, D0, D1, D2, D3 |
| Small screen and tilt sensor | D4, D5 |
| NEXT button | D9 |
| PUSH button | D7 |

The small screen and the tilt sensor share the same two wires. That works because each one has its own address.

![Wiring diagram](docs/images/wiring.svg)

## Making Blob swing

- The rope is 7 points joined together, and Blob's body is a ring of 20 points that squashes like jelly.
- The code works out the movement 240 times a second, so he doesn't glitch when the card is shaken hard.
- The tilt sensor decides which way "down" is. If I tilt the card, Blob hangs to the side.
- Blob is drawn at 120 x 140 and then doubled, which makes the chunky pixels.

Blob reacts to what's happening:

- Walking: he swings and the small screen says WHEEEEE!
- Shaking: he gets dizzy.
- Lying flat on a table: he floats in space.
- Upside down: he notices that too.
- Still for 30 seconds: he falls asleep. After 3 minutes the card switches itself off to save the battery.

![Blob swinging, getting dizzy and calming down](docs/images/swing.gif)

There are 5 colour sets to pick from.

![Five colour sets](docs/images/colours.png)

## The first version

The first version worked in the simulator, but I didn't like it:

- It didn't show my photo, and that's the whole point of an ID card.
- It looked boring and not much like the TikTok one.
- The colours were wrong. I wanted it black.
- The buttons said PAGE and POKE, and I couldn't tell what they did.

## The second version

So I had it redesigned:

- My photo is the first thing you see, in full colour. Blob and the QR code come after it.
- Everything is black. Only the QR code page is white, so phones can scan it.
- The layout follows the TikTok one: photo on the left, name at the top right, and the XIAO showing on the front.
- It's smaller: 74 x 54 x 16.6 mm instead of 84 x 64 x 18.1 mm.
- The buttons are called NEXT and PUSH now. NEXT changes the page and PUSH gives Blob a push. Holding NEXT switches the card off, and holding PUSH changes the colours.

![The card from the front](docs/images/render-front.png)

![The card showing Blob](docs/images/render-blob.png)

My real photo isn't on GitHub, because anyone can see the repo. It only goes onto my own card, so the pictures here say "your photo goes here".

## The 3D model

The case is made in Python with a library called CadQuery. It prints in two parts and needs about 20 g of filament.

- Front: windows for both screens with sloped edges, holes for the buttons, an opening for the XIAO, a gap for the USB cable and a loop for the lanyard.
- Back: four posts that press on the board, and a slot for the switch. Four screws hold everything together.
- Inside: the screens, the buttons and the XIAO are on the front of the board. The battery, tilt sensor and switch are on the back.

![Inside the card](docs/images/render-inside.png)

I didn't want anything touching the XIAO while I carry the card around, so I picked a clear plastic cover. You can still see the board through it.

![All the parts pulled apart](docs/images/render-exploded.png)

## Problems

- The board's square corners hit the round corners inside the case, so the inside corners had to be made sharper.
- A thick window didn't fit, because the USB port sits only 0.6 mm behind the front. The cover is a 0.5 mm sheet stuck on the outside instead.
- The battery wires go under the XIAO, so they have to be soldered before it goes on the board. I need to remember that when I build it.
- The tilt sensor can be soldered on different ways round. The first time the card switches on, it asks me to hold it upright so it can learn which way is up.
- The battery was hard to find. The first one on Amazon was 6 mm thick and the case has 5.9 mm of space, so it wouldn't fit. The one I picked is 4 mm thick.

## Testing

None of this has run on real parts yet. These are the checks so far:

- The code compiles with no errors, with my photo in it.
- All 20 automatic checks pass. One of them shakes Blob at random for an hour of card time.
- The QR code was read by a computer, and it opens my GitHub.
- A check found no overlapping parts in the 3D model.
- The simulator runs the same code as the card, so I could try it in a browser.

## Cost

All the parts come to about $59, plus about $20 for shipping. That's $79 in total (AED 291). The battery is the most expensive part, at about $18.

## What's next

- Order the parts.
- Try everything on a breadboard before soldering.
- Print the case and see if it fits.
- Measure how long the battery really lasts. My guess is 3 to 4 hours.

**Time spent on everything else: 3 hours**

**Total time spent: 4 hours**
